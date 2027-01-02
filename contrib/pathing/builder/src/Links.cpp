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


#include "Links.h"
#include "Limits.h"

using namespace Pathing;

namespace
{
    constexpr float IN_LINE = 0.1f;                         // how far off a line an edge can be and still be in it
    constexpr float LONGEST_LEAP = 1.0f;
    constexpr float HIGHEST_STEP = 2.0f / 3.0f;
    constexpr float EYES = 0.33f;                           // over the middle of a floor

    // A gap in the wall that stands on an edge: one can go through there
    struct Doorway
    {
        Outline frame;
        Plane wall;

        // Whether a point is in it, or nearly
        bool Contains(Vec3 const& p) const
        {
            if (std::fabs(wall.DistanceTo(p)) >= 0.05f)
                return false;
            // Flat, seen from the side where it looks wider
            int const across = std::fabs(wall.normal.x) < std::fabs(wall.normal.y) ? X : Y;
            auto const turn = [=](Vec3 const& a, Vec3 const& b, Vec3 const& c)
            {
                return (b[across] - a[across]) * (c.z - a.z) - (b.z - a.z) * (c[across] - a[across]);
            };
            float whole = 0.0f;
            for (size_t i = 2; i < frame.size(); ++i)
                whole += turn(frame[0], frame[i - 1], frame[i]);
            for (size_t i = 0; i < frame.size(); ++i)
            {
                float const part = turn(frame[i], After(frame, i), p);
                if (!((whole >= 0.0f ? part : -part) >= -0.01f))
                    return false;
            }
            return true;
        }
    };

    // One edge of a floor, and what an opening there is trimmed to
    struct Exit
    {
        Floor const& floor;
        size_t edge;
        Plane const& wall;
        LinkTraits kind;
        std::vector<Plane> limits;
    };

    typedef std::vector<std::vector<Plane>> WallsById;
}

// A quick test, from the two corners of the box that are farthest ahead of the wall and farthest behind it
static bool IsNearWall(Plane const& wall, Box const& box)
{
    bool const isEast = wall.normal.x > 0.0f, isNorth = wall.normal.y > 0.0f;
    Vec3 const ahead(isEast ? box.high.x : box.low.x, isNorth ? box.high.y : box.low.y, 0.0f);
    Vec3 const behind(isEast ? box.low.x : box.high.x, isNorth ? box.low.y : box.high.y, 0.0f);
    float const spare = 0.1f;                               // more than rounding needs
    return wall.DistanceTo(behind) <= IN_LINE + spare && wall.DistanceTo(ahead) >= -LONGEST_LEAP - spare;
}

// Whether a floor has an edge between two points, in this direction
static bool HasEdge(Outline const& shape, std::vector<Plane> const& walls, Vec3 const& from, Vec3 const& to)
{
    for (size_t i = 0; i < shape.size(); ++i)
        if (IsClose(shape[i], from, Limits::WELD_DISTANCE) && IsClose(After(shape, i), to, Limits::WELD_DISTANCE) && walls[i].IsValid())
            return true;
    return false;
}

// What stands on an edge: an upright sheet, as high as the space over the floor
static Outline SheetOn(Floor const& floor, size_t edge)
{
    Vec3 const& a = floor.shape[edge];
    Vec3 const& b = After(floor.shape, edge);
    Outline sheet = { b, b, a, a };
    sheet[1].z = floor.IsSubmerged() ? floor.source.liquidLevel : b.z + Limits::HEADROOM;
    sheet[2].z = floor.IsSubmerged() ? floor.source.liquidLevel : a.z + Limits::HEADROOM;
    return sheet;
}

static Exit MakeExit(Floor const& floor, std::vector<Plane> const& walls, size_t edge, LinkTraits kind)
{
    Exit exit = { floor, edge, walls[edge], kind, {} };
    if (kind == LINK_LINE)
        exit.limits = { Before(walls, edge), After(walls, edge) };
    else if (kind == LINK_LEAP)
    {
        // The strip of ground before the edge
        Vec3 const& a = floor.shape[edge];
        Vec3 const& b = After(floor.shape, edge);
        Vec3 const out(exit.wall.normal.x * LONGEST_LEAP, exit.wall.normal.y * LONGEST_LEAP, 0.0f);
        WallsAround({ a, b, b - out, a - out }, exit.limits, true);
    }
    exit.limits.erase(std::remove_if(exit.limits.begin(), exit.limits.end(), [](Plane const& plane) { return !plane.IsValid(); }), exit.limits.end());
    exit.limits.push_back({ floor.result.plane.normal, -Dot<Y>(floor.result.plane.normal, floor.shape[0]) });
    exit.limits.push_back(floor.Lid(floor.result.plane.normal));
    return exit;
}

// Whether all corners of a sheet are so far behind a plane that clipping by it, and by others before, leaves nothing. The
// distance is far more than rounding can do.
static bool IsBehind(Floor const& floor, size_t edge, Plane const& plane)
{
    float const lid = floor.source.liquidLevel;
    for (Vec3 const& p : { floor.shape[edge], After(floor.shape, edge) })
        if (!(plane.DistanceTo(p) < -0.1f && plane.DistanceTo({ p.x, p.y, floor.IsSubmerged() ? lid : p.z + Limits::HEADROOM }) < -0.1f))
            return false;
    return true;
}

// Where an exit opens into the space over another floor, the best opening first
static std::vector<Outline> OpeningsTo(Exit const& exit, Floor const& other, std::vector<Plane> const& walls)
{
    auto const isInLine = [&](Vec3 const& p) { return std::fabs(exit.wall.DistanceTo(p)) < IN_LINE; };

    std::vector<size_t> edges;                              // of the other floor
    if (exit.kind == LINK_LINE)
    {
        for (size_t i = 0; i < walls.size(); ++i)
            if (walls[i].IsValid() && exit.wall.LooksLike(walls[i]) <= 1e-6f && isInLine(other.shape[i]) && isInLine(After(other.shape, i)))
                edges.push_back(i);
    }
    else
    {
        // Only the one that faces it best
        float best = 0.0f;
        for (size_t i = 0; i < walls.size(); ++i)
        {
            float const alike = exit.wall.LooksLike(walls[i]);
            if (alike < best)
            {
                best = alike;
                edges.assign(1, i);
            }
        }
    }

    std::vector<Outline> openings;
    for (size_t i : edges)
    {
        if (std::any_of(exit.limits.begin(), exit.limits.end(), [&](Plane const& limit) { return IsBehind(other, i, limit); }))
            continue;
        Outline opening = SheetOn(other, i);
        if (!std::all_of(exit.limits.begin(), exit.limits.end(), [&](Plane const& limit) { return ClipOpening(opening, limit); }) || opening.size() < 4)
            continue;
        if (exit.kind == LINK_LEAP)
            for (Vec3& p : opening)
            {
                // Moved over to the edge. Any second point straight ahead would do but for the last bits: it is 10 yards off.
                Vec3 const ahead(p.x + exit.wall.normal.x * 10.0f, p.y + exit.wall.normal.y * 10.0f, p.z);
                Vec3 const there = Crossing(p, exit.wall.DistanceTo(p), ahead, exit.wall.DistanceTo(ahead));
                p.x = there.x;
                p.y = there.y;
            }
        else if (!std::all_of(opening.begin(), opening.end(), isInLine))
            continue;
        openings.push_back(std::move(opening));
    }
    if (openings.size() > 1)
        std::stable_sort(openings.begin(), openings.end(), [](Outline const& a, Outline const& b) { return Area(a) > Area(b); });
    return openings;
}

template <class Iterator>
static Vec3 Average(Iterator begin, Iterator end)
{
    Vec3 sum;
    for (Iterator it = begin; it != end; ++it)
        sum += *it;
    float const n = float(end - begin);
    return { sum.x / n, sum.y / n, sum.z / n };
}

// The closest ties are made first: all edges are tried for one kind before the next kind gets a turn. Once two floors are
// linked, no weaker link joins them.
static void LinkFloor(Floor& floor, std::vector<FloorIndex::Hit> const& around, WallsById const& wallsById, Sight const& isHidden)
{
    std::vector<Plane> const& walls = wallsById[floor.id];
    std::vector<Doorway> doorways;
    std::vector<bool> isShared(walls.size());

    // For each edge, one after the other, the floors that are near its wall. All kinds of links are only looked for there.
    std::vector<Box> boxes;
    for (FloorIndex::Hit const& other : around)
        boxes.push_back(other.floor->bounds);
    std::vector<FloorIndex::Hit> near;
    std::vector<size_t> nearFrom;
    for (Plane const& wall : walls)
    {
        nearFrom.push_back(near.size());
        for (size_t i = 0; i < around.size() && wall.IsValid(); ++i)
            if (IsNearWall(wall, boxes[i]) && around[i].floor != &floor)
                near.push_back(around[i]);
    }
    nearFrom.push_back(near.size());

    for (LinkTraits kind : { LINK_EDGE, LINK_LINE, LINK_LEAP })
        for (size_t edge = 0; edge < walls.size(); ++edge)
        {
            if (!walls[edge].IsValid() || isShared[edge])
                continue;
            Vec3 const& a = floor.shape[edge];
            Vec3 const& b = After(floor.shape, edge);
            nonstd::optional<Exit> exit;
            for (size_t i = nearFrom[edge]; i < nearFrom[edge + 1]; ++i)
            {
                FloorIndex::Hit const& other = near[i];
                if (kind == LINK_EDGE)
                {
                    if (!HasEdge(other.floor->shape, wallsById[other.id], b, a))
                        continue;
                    if (!floor.LeadsTo(other.floor))
                        floor.links.push_back({ other.floor, LINK_EDGE, false, edge, {} });
                    Vec3 const up(0.0f, 0.0f, Limits::HEADROOM);
                    doorways.push_back({ { a, b, b + up, a + up }, walls[edge] });
                    isShared[edge] = true;
                    break;
                }

                if (floor.LeadsTo(other.floor))
                    continue;
                if (!exit)
                    exit.emplace(MakeExit(floor, walls, edge, kind));
                for (Outline& opening : OpeningsTo(*exit, *other.floor, wallsById[other.id]))
                {
                    Vec3 const center = Average(opening.rbegin(), opening.rend());
                    // Nobody leaps through a door that is there already.
                    if (kind == LINK_LEAP && std::any_of(doorways.begin(), doorways.end(), [&](Doorway const& doorway) { return doorway.Contains(center); }))
                        continue;
                    Vec3 const eyes(0.0f, 0.0f, EYES);
                    if (isHidden(floor.result.middle + eyes, center) || isHidden(other.floor->result.middle + eyes, center))
                        continue;
                    Plane const& ground = exit->limits[exit->limits.size() - 2];
                    auto const isLow = [&](Vec3 const& p) { return std::fabs(p.z - ground.HeightAt(p.x, p.y)) <= HIGHEST_STEP; };
                    bool const isStepped = std::count_if(opening.begin(), opening.end(), isLow) < 2;
                    doorways.push_back({ opening, walls[edge] });
                    floor.links.push_back({ other.floor, kind, isStepped, edge, std::move(opening) });
                    break;
                }
            }
        }
}

void Pathing::LinkFloors(FloorSet& set, std::vector<Floor*> const& guests, Sight const& isHidden)
{
    // The guests are in the index while it takes.
    FloorIndex& index = set.Index();
    uint32_t const firstGuest = index.NextId();
    WallsById walls(firstGuest);
    for (Floor const& floor : set.All())
        WallsAround(floor.shape, walls[floor.id]);
    for (Floor* guest : guests)
    {
        index.Insert(guest, guest->bounds);
        walls.emplace_back();
        WallsAround(guest->shape, walls.back());
    }
    std::vector<FloorIndex::Hit> around;
    for (Floor& floor : set.All())
    {
        index.Search(floor.bounds, around);
        LinkFloor(floor, around, walls, isHidden);
    }
    index.EraseFrom(firstGuest);

    // Within a tile every link has to work in both directions. The list is complete before the first one goes, so that
    // one loss does not cause another.
    std::vector<std::pair<Floor*, Floor const*>> lonely;
    for (Floor& floor : set.All())
        for (FloorLink const& link : floor.links)
            if (link.to->source.tile == floor.source.tile && !link.to->LeadsTo(&floor))
                lonely.push_back({ &floor, link.to });
    for (auto const& ends : lonely)
    {
        std::vector<FloorLink>& links = ends.first->links;
        links.erase(std::find_if(links.begin(), links.end(), [&](FloorLink const& link) { return link.to == ends.second; }));
    }
}

Vec3 Pathing::CrossingPoint(Floor const& floor, FloorLink const& link)
{
    if (!link.opening.empty())
    {
        // In midwater, or on the floor where there is none
        Vec3 const center = Average(link.opening.begin(), link.opening.end());
        return { center.x, center.y, floor.IsSubmerged() ? center.z : floor.result.plane.HeightAt(center.x, center.y) };
    }
    // Not with Average(), which makes 0 of -0
    Vec3 center = (floor.shape[link.edge] + After(floor.shape, link.edge)) * 0.5f;
    if (floor.IsSubmerged())
        center.z = (center.z + floor.source.liquidLevel) * 0.5f;
    return center;
}
