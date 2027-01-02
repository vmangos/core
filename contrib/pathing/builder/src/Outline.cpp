/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "Outline.h"
#include "Limits.h"

using namespace Pathing;

// Triangles smaller than half of this have no say in the normal of a polygon.
static float const NEGLIGIBLE = 0.001f;

Vec3 Pathing::AreaVector(Outline const& polygon)
{
    Vec3 sum;
    for (size_t i = 2; i < polygon.size(); ++i)
        sum += Cross(polygon[0], polygon[i - 1], polygon[i]);
    return sum;
}

float Pathing::Area(Outline const& polygon)
{
    return Length<Z>(AreaVector(polygon)) * 0.5f;
}

float Pathing::Steepness(Outline const& polygon)
{
    Vec3 const area = AreaVector(polygon);
    float const length = Length<Z>(area);
    return length > 0.0f ? area.z / length : 0.0f;
}

// Calls use(index, cross product) for the triangles that the last corner makes with each edge
template <class Use>
static void ForFan(Outline const& polygon, Use use)
{
    for (size_t i = 0; i + 2 < polygon.size(); ++i)
        use(i, Cross(polygon[i], polygon[i + 1], polygon.back()));
}

template <Axis Offset>
nonstd::optional<Plane> Pathing::PlaneOf(Outline const& polygon, bool isWorked)
{
    if (!isWorked)
    {
        Vec3 const cross = Cross(polygon[0], polygon[1], polygon[2]);
        if (!(Dot<Z>(cross, cross) > 0.0f))
            return nonstd::nullopt;
        Plane plane = Plane::Through(polygon[0], polygon[1], polygon[2]);
        plane.offset = -Dot<Offset>(plane.normal, polygon[0]);
        return plane;
    }

    float total = 0.0f;
    ForFan(polygon, [&](size_t, Vec3 const& cross)
    {
        float const size = Length<X>(cross);
        if (size >= NEGLIGIBLE)
            total += size;
    });
    if (!(total > 0.0f))
        return nonstd::nullopt;

    float const share = 1.0f / total;
    Vec3 mean;
    ForFan(polygon, [&](size_t, Vec3 const& cross)
    {
        float const size = Length<X>(cross);
        if (size >= NEGLIGIBLE)
            mean += cross * (1.0f / size) * (size * share);
    });
    float const length = Length<Y>(mean);
    if (!(length > 0.0f))
        return nonstd::nullopt;

    Plane plane;
    plane.normal = mean * (1.0f / length);
    plane.offset = -Dot<Y>(plane.normal, polygon[0]);
    return plane;
}

template nonstd::optional<Plane> Pathing::PlaneOf<Y>(Outline const&, bool);
template nonstd::optional<Plane> Pathing::PlaneOf<Z>(Outline const&, bool);

nonstd::optional<Vec3> Pathing::MiddleOf(Outline const& polygon, bool isWorked)
{
    if (!isWorked)
        return (polygon[0] + polygon[1] + polygon[2]) * 0.33333f;       // not 1/3

    float total = 0.0f;
    ForFan(polygon, [&](size_t, Vec3 const& cross) { total += Length<Y>(cross); });
    if (!(total > 0.0f))
        return nonstd::nullopt;

    float const third = 1.0f / 3.0f;
    float const share = 1.0f / total;
    Vec3 middle;
    ForFan(polygon, [&](size_t i, Vec3 const& cross)
    {
        middle += (polygon[i] + polygon[i + 1] + polygon.back()) * third * (Length<Y>(cross) * share);
    });
    return middle;
}

// The upright plane through two points, nothing if one is over the other. It is laid through a third point, HEADROOM over
// one of them.
static Plane UprightThrough(Vec3 const& from, Vec3 const& to, bool isSecondRaised)
{
    Vec3 const way(to.x - from.x, to.y - from.y, 0.0f);
    if (Dot<Z>(way, way) <= 1e-12f)
        return Plane();

    float const foot = isSecondRaised ? to.z : from.z;
    float const head = foot + Limits::HEADROOM - from.z;
    Vec3 const scaled = way * head - way * (foot - from.z);
    Vec3 const across(-scaled.y, scaled.x, 0.0f);
    Plane plane;
    plane.normal = across * (1.0f / Length<Z>(across));
    plane.offset = -Dot<Z>(plane.normal, from);
    return plane;
}

void Pathing::WallsAround(Outline const& polygon, std::vector<Plane>& planes, bool isSecondRaised)
{
    planes.clear();
    for (size_t i = 0; i < polygon.size(); ++i)
        planes.push_back(UprightThrough(polygon[i], After(polygon, i), isSecondRaised));
    // All look inward, whichever way the corners go around
    if (!(AreaVector(polygon).z > 0.0f))
        for (Plane& plane : planes)
            plane = plane.Reversed();
}

bool Slicer::Part(float side, Outline& part) const
{
    Collect(side, part, Crossing);
    return part.size() >= 3 && Area(part) > 1e-9f;
}

template <class Distance>
static bool KeepWhatIsInFront(Outline& polygon, Distance distanceTo, float thickness, bool isFlatKept)
{
    Slicer slicer;
    slicer.Measure(polygon, distanceTo, thickness);
    if (!slicer.HasBack())
        return isFlatKept || slicer.HasFront();
    if (!slicer.HasFront())
        return false;
    Outline part;
    if (!slicer.Front(part))
        return false;
    polygon.swap(part);
    return true;
}

bool Pathing::KeepFront(Outline& polygon, Plane const& plane, float thickness, bool isFlatKept)
{
    return KeepWhatIsInFront(polygon, [&](Vec3 const& p) { return plane.DistanceTo(p); }, thickness, isFlatKept);
}

// The sides are planes with a single 1 in the normal, so that one subtraction is the whole distance.
template <float Vec3::*Along>
static bool KeepAbove(Outline& polygon, float end)
{
    return std::fabs(end) == FLT_MAX
        || KeepWhatIsInFront(polygon, [=](Vec3 const& p) { return p.*Along - end; }, Limits::CLIP_THICKNESS, true);
}

template <float Vec3::*Along>
static bool KeepBelow(Outline& polygon, float end)
{
    return std::fabs(end) == FLT_MAX
        || KeepWhatIsInFront(polygon, [=](Vec3 const& p) { return end - p.*Along; }, Limits::CLIP_THICKNESS, true);
}

bool Pathing::KeepInside(Outline& polygon, Box const& box)
{
    return KeepAbove<&Vec3::y>(polygon, box.low.y) && KeepAbove<&Vec3::x>(polygon, box.low.x)
        && KeepBelow<&Vec3::y>(polygon, box.high.y) && KeepBelow<&Vec3::x>(polygon, box.high.x)
        && KeepAbove<&Vec3::z>(polygon, box.low.z) && KeepBelow<&Vec3::z>(polygon, box.high.z);
}

bool Pathing::ClipOpening(Outline& opening, Plane const& plane)
{
    Slicer slicer;
    slicer.Lay(opening, plane, Limits::CLIP_THICKNESS);
    if (!slicer.HasBack())
        return true;
    if (!slicer.HasFront())
        return false;
    Outline part;
    // Measured from the far end of each edge
    slicer.Collect(1.0f, part, [](Vec3 const& a, float atA, Vec3 const& b, float atB) { return Crossing(b, atB, a, atA); });
    if (slicer.IsLastEdgeCut())
        std::rotate(part.begin(), part.end() - 1, part.end());
    opening.swap(part);
    return true;
}

bool Pathing::IsCrowded(Vec3 const& a, Vec3 const& b)
{
    return Distance(a, b) < Limits::SHORTEST_EDGE;
}

Outline Pathing::WithoutCrowding(Outline const& polygon)
{
    Outline spaced;
    for (Vec3 const& p : polygon)
        if (spaced.empty() || !IsCrowded(spaced.back(), p))
            spaced.push_back(p);
    return spaced;
}

bool Pathing::Tidy(Outline& polygon, bool isScrap)
{
    if (isScrap && Area(polygon) < Limits::SMALLEST_AREA)
        return false;
    polygon = WithoutCrowding(polygon);
    if (polygon.size() > 1 && IsCrowded(polygon.back(), polygon.front()))
        polygon.erase(polygon.begin());
    return polygon.size() >= 3 && (isScrap || Area(polygon) >= Limits::SMALLEST_AREA);
}
