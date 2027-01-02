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

#include "Floors.h"
#include "Limits.h"

#include <algorithm>
#include <tuple>

using namespace Pathing;

static constexpr float AIR_OVER_LIQUID = 0.5f;              // the least that a swimmer needs over the surface
static constexpr size_t MOST_CORNERS = 255;                 // the file counts them in a byte

Plane Pathing::LidOver(Vec3 const& corner, Vec3 const& normal)
{
    return { -normal, Dot<Y>(normal, { corner.x, corner.y, corner.z + Limits::HEADROOM }) };
}

bool Floor::IsFlatEnough() const
{
    return Steepness(shape) >= (IsSubmerged() ? Limits::STEEPEST_SUBMERGED : Limits::STEEPEST);
}

bool Floor::LeadsTo(Floor const* other) const
{
    return std::any_of(links.begin(), links.end(), [=](FloorLink const& link) { return link.to == other; });
}

Plane Floor::Lid(Vec3 const& normal) const
{
    if (IsSubmerged())
        return { { 0.0f, 0.0f, -1.0f }, source.liquidLevel + AIR_OVER_LIQUID };
    return LidOver(shape[0], normal);
}

// A floor that takes the place of another one, or of a part of it
static Floor Remake(Floor const& old, Outline&& shape)
{
    Floor floor;
    floor.source = old.source;
    floor.isWorked = true;
    floor.shape = std::move(shape);
    return floor;
}

// ---- The set

FloorSet::Spot FloorSet::Put(Spot before, Floor&& floor)
{
    Spot const spot = m_set.insert(before, std::move(floor));
    spot->spot = spot;
    spot->bounds = BoxAround(spot->shape);
    spot->id = m_index.Insert(&*spot, spot->bounds);
    return spot;
}

FloorSet::Spot FloorSet::Remove(Spot floor)
{
    m_index.Erase(floor->id);
    return m_set.erase(floor);
}

void FloorSet::Shape()
{
    JoinAll();
    CutAll();
    JoinAll();
    Settle();
}

void FloorSet::Settle()
{
    for (Spot floor = m_set.begin(); floor != m_set.end();)
    {
        size_t const corners = floor->shape.size();
        if (!Tidy(floor->shape, false) || !floor->IsFlatEnough())
        {
            floor = Remove(floor);
            continue;
        }
        if (floor->shape.size() != corners)
        {
            floor->bounds = BoxAround(floor->shape);
            m_index.Update(floor->id, floor->bounds);
        }

        nonstd::optional<Plane> const plane = PlaneOf<Z>(floor->shape, floor->isWorked);
        nonstd::optional<Vec3> const middle = MiddleOf(floor->shape, floor->isWorked);
        bool const isFine = plane && middle;
        floor->result.plane = isFine ? *plane : Plane{ { 0.0f, 0.0f, 1.0f }, -floor->shape[0].z };
        floor->result.middle = isFine ? *middle : floor->shape[0];
        ++floor;
    }
}

// ---- Joining

static bool IsSameCorner(Vec3 const& a, Vec3 const& b)
{
    return IsClose(a, b, 0.005f);
}

// How far a way turns at its second point, as the area between the two steps. It is negative for a turn to the right, as
// seen from where the normal points to.
static float BendAt(Vec3 const& before, Vec3 const& here, Vec3 const& after, Vec3 const& normal)
{
    Vec3 const turn = Cross(here - before, after - here);
    float const size = Length<Z>(turn);
    return Dot<Z>(turn, normal) < 0.0f ? -size : size;
}

// Takes out corners in the middle of a straight line, down to a triangle. laid: the corners' places on the floor's plane,
// by which that is decided. Corner 0 is looked at last, as the files show, when all the others have been decided on.
static Outline WithoutStraight(Outline const& corners, Outline const& laid, Vec3 const& normal)
{
    size_t const count = corners.size();
    size_t remaining = count;
    std::vector<size_t> kept;
    for (size_t i = 1; i <= count; ++i)
    {
        size_t const here = i % count;
        size_t const before = kept.empty() ? 0 : kept.back();
        size_t const after = here ? (here + 1) % count : kept.front();
        if (remaining > 3 && BendAt(laid[before], laid[here], laid[after], normal) < 0.031622777f)    // the root of 0.001
            --remaining;
        else
            kept.push_back(here);
    }
    if (!kept.back())
        std::rotate(kept.begin(), kept.end() - 1, kept.end());

    Outline result;
    for (size_t i : kept)
        result.push_back(corners[i]);
    return result;
}

// Makes one polygon of two with a common edge, which begins at corner i of a and at corner k of b. Nothing if the result
// would not be a fair floor
static nonstd::optional<Outline> Unite(Outline const& a, size_t i, Outline const& b, size_t k, Plane const& plane)
{
    if (std::any_of(b.begin(), b.end(), [&](Vec3 const& p) { return std::fabs(plane.DistanceTo(p)) > 1.0f / 6.0f; }))
        return nonstd::nullopt;
    size_t common = 0;
    for (Vec3 const& p : a)
        common += std::any_of(b.begin(), b.end(), [&](Vec3 const& q) { return IsSameCorner(p, q); });
    if (common != 2)
        return nonstd::nullopt;

    // All of a, with the rest of b where the edge was
    Outline both = a;
    Outline detour;
    for (size_t n = 2; n < b.size(); ++n)
        detour.push_back(b[(k + n) % b.size()]);
    both.insert(both.begin() + i + 1, detour.begin(), detour.end());

    Outline laid;
    for (Vec3 const& p : both)
        laid.push_back({ p.x, p.y, plane.LevelAt(p) });
    for (size_t seam : { i, (i + detour.size() + 1) % both.size() })
        if (BendAt(Before(laid, seam), laid[seam], After(laid, seam), plane.normal) < -0.001f)     // it would be hollow there
            return nonstd::nullopt;
    both = WithoutStraight(both, laid, plane.normal);
    return both.size() <= MOST_CORNERS ? nonstd::optional<Outline>(std::move(both)) : nonstd::nullopt;
}

// Joins a floor with the first one around that fits. That is a matter of its own edges first and of age second.
bool FloorSet::Join(Spot& floor)
{
    struct Chance
    {
        size_t edge;
        uint32_t id;
        Floor* other;
        size_t edgeOfOther;
    };
    Outline const& shape = floor->shape;
    std::vector<Chance> chances;
    if (m_index.IsCrowded(floor->bounds))
        m_index.Search(floor->bounds, m_hits);
    else
        m_index.FindTouching(floor->bounds, m_hits);
    for (FloorIndex::Hit const& hit : m_hits)
    {
        if (hit.floor == &*floor || ((hit.floor->source.traits ^ floor->source.traits) & m_mustShare) || !hit.floor->bounds.Overlaps(floor->bounds))
            continue;
        // Both go round the same way, so the common edge is backwards in the other one.
        Outline const& other = hit.floor->shape;
        for (size_t edge = 0; edge < shape.size(); ++edge)
            for (size_t i = 0; i < other.size(); ++i)
                if (IsSameCorner(other[i], After(shape, edge)) && IsSameCorner(After(other, i), shape[edge]))
                {
                    chances.push_back({ edge, hit.id, hit.floor, i });
                    break;
                }
    }
    if (chances.empty())
        return false;
    nonstd::optional<Plane> const plane = PlaneOf<Z>(shape, floor->isWorked);
    if (!plane)
        return false;

    std::sort(chances.begin(), chances.end(), [](Chance const& a, Chance const& b) { return std::tie(a.edge, a.id) < std::tie(b.edge, b.id); });
    for (Chance const& chance : chances)
        if (nonstd::optional<Outline> both = Unite(shape, chance.edge, chance.other->shape, chance.edgeOfOther, *plane))
        {
            Spot const joined = Put(floor, Remake(*floor, std::move(*both)));
            Remove(chance.other->spot);
            Remove(floor);
            floor = joined;
            return true;
        }
    return false;
}

void FloorSet::JoinAll()
{
    for (Spot next = m_set.begin(); next != m_set.end();)
    {
        Spot const floor = next++;
        Outline const all = floor->shape;
        Outline& shape = floor->shape;
        shape.clear();
        for (size_t i = 0; i < all.size(); ++i)
            if (!IsSameCorner(all[i], Before(all, i)))
                shape.push_back(all[i]);
        if (shape.size() < 3)
            Remove(floor);
        else if (shape.size() < all.size())
            floor->bounds = BoxAround(shape);               // the index is not told: the files show that
    }

    for (Spot floor = m_set.begin(); floor != m_set.end(); ++floor)
        while (Join(floor)) { }
}

// ---- Cutting

// The space that has to be free over a floor, as the planes around it. None if the floor has no plane itself
static std::vector<Plane> SpaceOver(Floor const& floor)
{
    std::vector<Plane> sides;
    nonstd::optional<Plane> const ground = PlaneOf<Y>(floor.shape, floor.isWorked);
    if (ground)
    {
        WallsAround(floor.shape, sides);
        sides.erase(std::remove_if(sides.begin(), sides.end(), [](Plane const& wall) { return !wall.IsValid(); }), sides.end());
        sides.push_back(*ground);
        sides.push_back(floor.Lid(ground->normal));
    }
    return sides;
}

static float const CUT_THICKNESS = 0.05f;

// The part of a polygon in a space, unless it is a mere splinter
static nonstd::optional<Outline> PartInside(Outline const& polygon, std::vector<Plane> const& space)
{
    Outline part = polygon;
    for (Plane const& side : space)
        if (!KeepFront(part, side, CUT_THICKNESS, false))
            return nonstd::nullopt;
    for (size_t i = 0; i < part.size(); ++i)
    {
        Vec3 const edge = part[i] - Before(part, i);
        if (Dot<Z>(edge, edge) < 0.001f)
            return nonstd::nullopt;
    }
    return part;
}

// Cuts out of a floor what lies under an obstacle. The rest comes in pieces, one for each side of the obstacle where there
// is any. Nothing if the obstacle does not lie over it after all
static nonstd::optional<std::vector<Outline>> CutOut(Outline const& shape, Outline const& obstacle)
{
    std::vector<Outline> pieces;
    std::vector<Plane> sides;
    WallsAround(obstacle, sides);
    Outline under = shape;
    Slicer slicer;
    for (Plane const& side : sides)
    {
        if (!side.IsValid())
            continue;
        slicer.Lay(under, side, CUT_THICKNESS);
        if (!slicer.HasFront())
            return nonstd::nullopt;
        if (!slicer.HasBack())
            continue;
        Outline inside, piece;
        if (!slicer.Front(inside))
            return nonstd::nullopt;
        if (slicer.Back(piece) && Tidy(piece, true))
            pieces.push_back(std::move(piece));
        under = std::move(inside);
    }
    return pieces;
}

// Looks for something in the way over a floor and replaces the floor by what the first such thing leaves of it. False if
// nothing is there
bool FloorSet::Cut(Spot floor)
{
    Box around = floor->bounds;
    if (floor->IsSubmerged())
        around.high.z = std::max(around.high.z, floor->source.liquidLevel + AIR_OVER_LIQUID);
    float const spare = 1.0f;                               // joined floors are not quite flat
    Box reach = around;
    reach.low.z -= spare;
    reach.high.z = std::max(around.high.z, floor->bounds.high.z + Limits::HEADROOM) + spare;
    std::vector<Plane> space;
    auto const cutBy = [&](FloorIndex::Hit const& hit) -> nonstd::optional<std::vector<Outline>>
    {
        if (hit.floor == &*floor || !hit.floor->bounds.Overlaps(reach))
            return nonstd::nullopt;
        if (space.empty() && (space = SpaceOver(*floor)).empty())
            return nonstd::nullopt;
        nonstd::optional<Outline> const obstacle = PartInside(hit.floor->shape, space);
        return obstacle ? CutOut(floor->shape, *obstacle) : nonstd::nullopt;
    };

    nonstd::optional<std::vector<Outline>> pieces;
    // If there is too much around to see all of it, it has to be looked at again.
    floor->isToCut = m_index.IsCrowded(around) && !m_index.Search(around, m_hits);
    if (floor->isToCut)
    {
        for (size_t i = 0; i < m_hits.size() && !pieces; ++i)
            pieces = cutBy(m_hits[i]);
    }
    else
    {
        // All neighbors touch it, but hardly ever one is in the way. Only for these it matters which comes first.
        m_index.FindTouching(reach, m_hits);
        m_hits.erase(std::remove_if(m_hits.begin(), m_hits.end(), [&](FloorIndex::Hit const& hit) { return !cutBy(hit); }), m_hits.end());
        m_index.Arrange(around, m_hits);
        if (!m_hits.empty())
            pieces = cutBy(m_hits.front());
    }
    if (!pieces)
        return false;

    for (Outline& piece : *pieces)
    {
        Floor part = Remake(*floor, std::move(piece));
        if (!part.IsFlatEnough())                           // rounding the new corners can tilt a small one
            continue;
        // It is new for all that it lies near.
        Spot const spot = Put(m_set.begin(), std::move(part));
        bool const isCrowded = m_index.IsCrowded(spot->bounds);
        Box above = spot->bounds;                           // floors whose reach it is in, and some more
        above.low.z -= Limits::HEADROOM + 2.0f * spare;
        above.high.z += 2.0f * spare;
        m_index.FindTouching(above, m_touched);
        for (FloorIndex::Hit const& other : m_touched)
            other.floor->isToCut = true;
        if (isCrowded)
            for (Floor& other : m_set)
                other.isToCut = true;
    }
    Remove(floor);
    return true;
}

// Goes through the floors until nothing is in the way anywhere. New pieces are put in front, for the next round.
void FloorSet::CutAll()
{
    for (Floor& floor : m_set)
        floor.isToCut = true;
    for (bool isDone = false; !isDone;)
    {
        isDone = true;
        for (Spot next = m_set.begin(); next != m_set.end();)
        {
            Spot const floor = next++;
            // The space over a submerged one goes up to the surface, where it is not found from.
            if ((floor->isToCut || floor->IsSubmerged()) && Cut(floor))
                isDone = false;
        }
    }
}

// ---- Numbering

// Calls use(chain) for the cells that a point and its surroundings are in. They are so large that it is one most of the time.
template <class Use>
void PointNumbers::ForChains(Vec3 const& p, double around, Use use)
{
    int64_t from[3], to[3];
    for (int axis = X; axis <= Z; ++axis)
    {
        from[axis] = int64_t(std::floor((double(p[axis]) - around) * 4.0));
        to[axis] = int64_t(std::floor((double(p[axis]) + around) * 4.0));
    }
    for (int64_t x = from[X]; x <= to[X]; ++x)
        for (int64_t y = from[Y]; y <= to[Y]; ++y)
            for (int64_t z = from[Z]; z <= to[Z]; ++z)
            {
                // Different cells can share a chain, which does no harm.
                uint64_t const cell = (uint64_t(x) & 0x1FFFFF) << 42 | (uint64_t(y) & 0x1FFFFF) << 21 | (uint64_t(z) & 0x1FFFFF);
                use(m_chains[size_t((cell * 0x9E3779B97F4A7C15u) >> 32) & (m_chains.size() - 1)]);
            }
}

std::vector<uint32_t> const& PointNumbers::Of(Floor const& floor, std::vector<Vec3> const& points)
{
    // As many chains as points at least, always a power of two
    if (m_known.size() + points.size() > m_chains.size())
    {
        size_t count = 256;
        while (count < (m_known.size() + points.size()) * 2)
            count *= 2;
        m_chains.assign(count, NO_NUMBER);
        for (uint32_t i = 0; i < m_known.size(); ++i)
            ForChains(m_known[i].position, 0.0, [&](uint32_t& chain) { m_known[i].next = chain; chain = i; });
    }

    m_matches.clear();
    for (uint32_t i = 0; i < points.size(); ++i)
        ForChains(points[i], 2.0 * Limits::WELD_DISTANCE, [&](uint32_t chain)
        {
            for (uint32_t other = chain; other != NO_NUMBER; other = m_known[other].next)
                if (IsClose(m_known[other].position, points[i], Limits::WELD_DISTANCE))
                    m_matches.push_back({ i, other });
        });

    m_numbers.assign(points.size(), NO_NUMBER);
    if (!m_matches.empty())
    {
        std::sort(m_matches.begin(), m_matches.end());
        if (m_index.IsCrowded(floor.bounds))
            m_index.Search(floor.bounds, m_hits);
        else
        {
            m_hits.clear();
            for (Match const& match : m_matches)
                m_hits.push_back({ m_known[match.second].floor, nullptr });
            m_index.Arrange(floor.bounds, m_hits);
        }
        for (FloorIndex::Hit const& hit : m_hits)
            for (Match const& match : m_matches)
                if (m_numbers[match.first] == NO_NUMBER && m_known[match.second].floor == hit.id)
                    m_numbers[match.first] = m_known[match.second].number;
    }

    for (uint32_t i = 0; i < points.size(); ++i)
    {
        if (m_numbers[i] == NO_NUMBER)
        {
            m_numbers[i] = uint32_t(m_places.size());
            m_places.push_back(points[i]);
        }
        ForChains(points[i], 0.0, [&](uint32_t& chain)
        {
            m_known.push_back({ floor.id, m_numbers[i], points[i], chain });
            chain = uint32_t(m_known.size() - 1);
        });
    }
    return m_numbers;
}

void FloorSet::Number()
{
    uint32_t const gone = 0xFFFFFFFF;
    PointNumbers corners(m_index);
    std::list<Floor> dropped;                               // still in the index, and links may lead to them
    uint32_t count = 0;
    for (Spot next = m_set.begin(); next != m_set.end();)
    {
        Spot const floor = next++;
        std::vector<uint32_t> const& numbers = corners.Of(*floor, floor->shape);
        floor->result.corners.clear();
        for (size_t i = 0; i < numbers.size(); ++i)
            if (numbers[i] != Before(numbers, i))
                floor->result.corners.push_back(corners.Places()[numbers[i]]);

        if (floor->result.corners.size() >= 3)
            floor->result.number = count++;
        else
        {
            floor->result.number = gone;
            dropped.splice(dropped.end(), m_set, floor);
        }
    }

    if (!dropped.empty())
        for (Floor& floor : m_set)
            floor.links.erase(std::remove_if(floor.links.begin(), floor.links.end(), [=](FloorLink const& link) { return link.to->result.number == gone; }), floor.links.end());
    for (Floor const& floor : dropped)
        m_index.Erase(floor.id);
}
