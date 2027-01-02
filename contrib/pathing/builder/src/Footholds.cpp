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

#include "Footholds.h"
#include "Limits.h"

#include <map>
#include <tuple>

using namespace Pathing;

SideHeights::SideHeights(CellHeights const& heights) : m_heights(4 * CELL_SIDE)
{
    for (int i = 0; i < 4 * CELL_SIDE; ++i)
    {
        int const along = i % CELL_SIDE, last = CELL_SIDE - 1;
        int const row = i < 2 * CELL_SIDE ? i / CELL_SIDE * last : along;
        int const column = i < 2 * CELL_SIDE ? along : (i / CELL_SIDE - 2) * last;
        m_heights[i] = heights.At(row, column);
    }
}

// North, south, west, east
size_t SideHeights::PlaceOf(int row, int column)
{
    int const side = row == 0 ? 0 : row == CELL_SIDE - 1 ? 1 : column == 0 ? 2 : 3;
    return size_t(side * CELL_SIDE + (side < 2 ? column : row));
}

float GroundAround::At(int row, int column) const
{
    row = Clamp(row, -1, CELL_SIDE);
    column = Clamp(column, -1, CELL_SIDE);
    int const tileRow = (row + CELL_SIDE) / CELL_SIDE, tileColumn = (column + CELL_SIDE) / CELL_SIDE;
    if (tileRow != 1 || tileColumn != 1)
        if (SideHeights const* other = sides[tileRow * 3 + tileColumn])
            return other->At((row + CELL_SIDE) % CELL_SIDE, (column + CELL_SIDE) % CELL_SIDE);
    return own.At(Clamp(row, 0, CELL_SIDE - 1), Clamp(column, 0, CELL_SIDE - 1));
}

namespace
{
    constexpr float REACH = 2.0f;                           // from a leaf to the box of a floor
    constexpr float HIGHEST_CLIMB = 1.5f;
    constexpr float SAME_PLACE = 0.1f;
    constexpr size_t MOST_FLOORS_BETWEEN = 3;

    // What is at hand for a tile
    struct Scene
    {
        int tileX, tileY;
        GroundTree const& tree;
        GroundAround const& ground;
        Sight const& isHidden;
        std::vector<Floor const*> floors;                   // by number
        std::vector<std::vector<Plane>> walls;              // of each floor
    };

    // A way from the ground to a foothold
    struct Step
    {
        std::vector<uint32_t> between;                      // other floors that it leads over
        Foothold end;
        float length;
        float x, y;                                         // the direction from the middle of the leaf, of length 1
    };
}

static Box SquareOf(Scene const& scene, GroundNode const& leaf)
{
    Box square;
    std::tie(square.low.x, square.high.x) = CellSpan(scene.tileY, leaf.row, leaf.size);
    std::tie(square.low.y, square.high.y) = CellSpan(scene.tileX, leaf.column, leaf.size);
    square.low.z = square.high.z = 0.0f;
    return square;
}

// ---- Which floors are close to which leaves

// For each of the tree's leaves that one can walk or swim on, the floors around it in rising order
static std::vector<std::vector<uint32_t>> FloorsByLeaf(Scene const& scene)
{
    uint32_t const none = 0xFFFFFFFF;
    Grid<uint32_t, CELL_SIDE> leafAt;
    std::vector<Box> reaches;
    for (uint32_t i = 0; i < scene.tree.leaves.size(); ++i)
    {
        GroundNode const& leaf = scene.tree.nodes[scene.tree.leaves[i]];
        reaches.push_back(SquareOf(scene, leaf).Grown(REACH));
        for (int row = leaf.row; row < leaf.row + leaf.size; ++row)
            for (int column = leaf.column; column < leaf.column + leaf.size; ++column)
                leafAt.At(row, column) = leaf.traits & CELL_CLOSED ? none : i;
    }

    std::vector<std::vector<uint32_t>> nearby(scene.tree.leaves.size());
    for (uint32_t floor = 0; floor < scene.floors.size(); ++floor)
    {
        // A yard more than necessary, it is measured exactly below.
        Box const& bounds = scene.floors[floor]->bounds;
        Box const around = bounds.Grown(REACH + 1.0f);
        auto const cellOf = [](float position, int tile) { return Clamp(int((position - TileEnds(tile).first) / CELL_YARDS), 0, CELL_SIDE - 1); };
        int const endRow = cellOf(around.high.x, scene.tileY), endColumn = cellOf(around.high.y, scene.tileX);
        for (int row = cellOf(around.low.x, scene.tileY); row <= endRow; ++row)
            for (int column = cellOf(around.low.y, scene.tileX); column <= endColumn; ++column)
            {
                uint32_t const leaf = leafAt.At(row, column);
                if (leaf != none && (nearby[leaf].empty() || nearby[leaf].back() != floor) && bounds.OverlapsFlat(reaches[leaf]))
                    nearby[leaf].push_back(floor);
            }
    }
    return nearby;
}

// ---- One step

// The middle of the cell in a leaf that is closest to a point
static Vec3 NearestCell(Scene const& scene, GroundNode const& leaf, Vec3 const& point)
{
    Box const square = SquareOf(scene, leaf);
    Vec3 nearest;
    float least = FLT_MAX;
    for (int i = 0; i < leaf.size * leaf.size; ++i)
    {
        int const row = i / leaf.size, column = i % leaf.size;
        Vec3 const cell(square.low.x + float(row) * CELL_YARDS + CELL_YARDS * 0.5f, square.low.y + float(column) * CELL_YARDS + CELL_YARDS * 0.5f,
                        scene.ground.own.At(leaf.row + row, leaf.column + column));
        Vec3 const apart = cell - point;
        if (Dot<Z>(apart, apart) < least)
        {
            least = Dot<Z>(apart, apart);
            nearest = cell;
        }
    }
    return nearest;
}

static bool IsOver(std::vector<Plane> const& walls, Vec3 const& p)
{
    return std::none_of(walls.begin(), walls.end(), [&](Plane const& wall) { return wall.DistanceTo(p) < -0.05f; });
}

// Where a swimmer gets out: halfway along the line in which a floor meets the surface. Only the part near the leaf counts.
static nonstd::optional<Vec3> LandingPlace(Floor const& floor, Box const& reach, float surface)
{
    Box water = reach.Column();
    water.high.z = surface;
    Outline part = floor.shape;
    if (!KeepInside(part, water))
        return nonstd::nullopt;
    part.erase(std::remove_if(part.begin(), part.end(), [=](Vec3 const& p) { return std::fabs(p.z - surface) > Limits::CLIP_THICKNESS; }), part.end());
    return part.empty() ? nonstd::nullopt : nonstd::optional<Vec3>((part.front() + part.back()) * 0.5f);
}

// Whether the straight way between two points gets into the space over a floor
static bool IsBetween(Scene const& scene, uint32_t floorIndex, Vec3 from, Vec3 to)
{
    Floor const& floor = *scene.floors[floorIndex];
    Box way;
    way.Add(from);
    way.Add(to);
    if (!way.OverlapsFlat(floor.bounds))
        return false;

    // Shortened to what is in front of one plane after the other
    std::vector<Plane> sides = scene.walls[floorIndex];
    sides.push_back(LidOver(floor.shape[0], floor.result.plane.normal));
    sides.push_back(floor.result.plane);
    for (Plane const& side : sides)
    {
        if (!side.IsValid())
            continue;
        float ends[2] = { side.DistanceTo(from), side.DistanceTo(to) };
        for (float& end : ends)
            if (std::fabs(end) < Limits::CLIP_THICKNESS)
                end = 0.0f;
        if (ends[0] <= 0.0f && ends[1] <= 0.0f)
            return false;
        if (ends[0] >= 0.0f && ends[1] >= 0.0f)
            continue;
        Vec3 const border = Crossing(from, ends[0], to, ends[1]);
        if (ends[0] < 0.0f)
            from = border;
        else
            to = border;
    }
    return true;
}

// The edge that one gets to from outside a floor, and the point there. The last edge that is possible is taken.
static nonstd::optional<Foothold> AtEdge(Scene const& scene, uint32_t floorIndex, Vec3 const& from)
{
    Floor const& floor = *scene.floors[floorIndex];
    std::vector<Plane> const& walls = scene.walls[floorIndex];
    for (size_t edge = walls.size(); edge--;)
    {
        float const distance = walls[edge].DistanceTo(from);
        Vec3 position(from.x - walls[edge].normal.x * distance, from.y - walls[edge].normal.y * distance, 0.0f);
        if (distance >= 0.0f || !IsOver(walls, position))
            continue;

        auto const cellOf = [](float yards, int tile) { return int(std::floor(yards * 0.96f)) - tile * CELL_SIDE; };    // 0.96 to a yard
        float const ground = scene.ground.At(cellOf(position.x, scene.tileY), cellOf(position.y, scene.tileX));
        float const level = floor.result.plane.HeightAt(position.x, position.y);
        position.z = std::max(level, ground);
        // Nothing is said about x: the shipped files have steps of any length that way.
        if (std::fabs(level - from.z) > HIGHEST_CLIMB || position.z - from.z > HIGHEST_CLIMB || std::fabs(position.y - from.y) > 2.0f)
            return nonstd::nullopt;
        return Foothold{ position, &floor, uint32_t(edge), 0 };
    }
    return nonstd::nullopt;
}

static nonstd::optional<Step> StepOnto(Scene const& scene, uint32_t node, uint32_t floorIndex, std::vector<uint32_t> const& nearby)
{
    GroundNode const& leaf = scene.tree.nodes[node];
    Floor const& floor = *scene.floors[floorIndex];
    std::vector<Plane> const& walls = scene.walls[floorIndex];
    Box const square = SquareOf(scene, leaf);
    nonstd::optional<Foothold> foothold;
    std::vector<uint32_t> between;

    nonstd::optional<Vec3> const landing = leaf.traits & CELL_SWIM ? LandingPlace(floor, square.Grown(REACH), leaf.liquidLevel) : nonstd::nullopt;
    if (landing)
        foothold = Foothold{ *landing, &floor, nonstd::nullopt, node };
    else
    {
        if (std::fabs(floor.result.plane.normal.z) <= 1e-9f || std::any_of(walls.begin(), walls.end(), [](Plane const& wall) { return !wall.IsValid(); }))
            return nonstd::nullopt;
        Vec3 const from = NearestCell(scene, leaf, floor.result.middle);
        if (IsOver(walls, from))
        {
            // The ground and the floor lie on each other.
            float const level = floor.result.plane.LevelAt(from);
            if (!(std::fabs(from.z - level) <= 1.0f))
                return nonstd::nullopt;
            foothold = Foothold{ { from.x, from.y, std::max(from.z, level) }, &floor, nonstd::nullopt, node };
        }
        else
        {
            foothold = AtEdge(scene, floorIndex, from);
            if (!foothold)
                return nonstd::nullopt;
            foothold->node = node;
            Vec3 const aim = foothold->position + Vec3(0.0f, 0.0f, 1.0f);
            for (uint32_t other : nearby)
                if (other != floorIndex && IsBetween(scene, other, from, aim))
                    between.push_back(other);
            if (between.size() > MOST_FLOORS_BETWEEN || scene.isHidden(from, aim))
                return nonstd::nullopt;
        }
    }

    float const x = foothold->position.x - (square.low.x + square.high.x) * 0.5f;
    float const y = foothold->position.y - (square.low.y + square.high.y) * 0.5f;
    float const length = std::sqrt(x * x + y * y);
    return Step{ std::move(between), *foothold, length, x / length, y / length };
}

// ---- Fewer steps

static bool AreNeighbors(GroundNode const& a, GroundNode const& b)
{
    return a.row <= b.row + b.size && b.row <= a.row + a.size && a.column <= b.column + b.size && b.column <= a.column + a.size;
}

static std::vector<Step> Without(std::vector<Step>& steps, std::vector<bool> const& isGone)
{
    std::vector<Step> rest;
    for (size_t i = 0; i < steps.size(); ++i)
        if (!isGone[i])
            rest.push_back(std::move(steps[i]));
    return rest;
}

// From neighboring leaves to the same place one step is enough, the shortest. Each step in turn competes with the earliest
// one that it coincides with. That one may have lost already, which still does not spare the new one.
static std::vector<Step> WithoutRepeated(Scene const& scene, std::vector<Step> steps)
{
    std::vector<bool> isGone(steps.size());
    std::multimap<float, uint32_t> byX;                     // those that did not lose when it was their turn
    for (uint32_t i = 0; i < steps.size(); ++i)
    {
        Vec3 const& place = steps[i].end.position;
        std::vector<uint32_t> same;
        for (auto it = byX.lower_bound(place.x - 2.0f * SAME_PLACE); it != byX.end() && it->first <= place.x + 2.0f * SAME_PLACE; ++it)
        {
            Foothold const& other = steps[it->second].end;
            if (Distance(place, other.position) < SAME_PLACE && AreNeighbors(scene.tree.nodes[steps[i].end.node], scene.tree.nodes[other.node]))
                same.push_back(it->second);
        }

        if (!same.empty())
        {
            uint32_t const earliest = *std::min_element(same.begin(), same.end());
            if (steps[i].length > steps[earliest].length)
            {
                isGone[i] = true;
                continue;
            }
            isGone[earliest] = true;
        }
        byX.emplace(place.x, i);
    }
    return Without(steps, isGone);
}

// A step over another floor is of no use if there is one onto that floor in about the same direction: that one is taken
// instead. In return it has to stay itself.
static std::vector<Step> WithoutDetours(std::vector<Step> steps)
{
    auto const hasDirection = [](Step const& step) { return step.length > 0.0005f; };
    std::vector<std::pair<uint32_t, uint32_t>> byFloor;
    for (uint32_t i = 0; i < steps.size(); ++i)
        if (hasDirection(steps[i]))
            byFloor.push_back({ steps[i].end.onto->result.number, i });
    std::sort(byFloor.begin(), byFloor.end());

    std::vector<bool> isGone(steps.size()), hasToStay(steps.size());
    auto const substituteFor = [&](Step const& step) -> nonstd::optional<uint32_t>
    {
        for (uint32_t floor : step.between)
            for (auto it = std::lower_bound(byFloor.begin(), byFloor.end(), std::make_pair(floor, 0u)); it != byFloor.end() && it->first == floor; ++it)
            {
                Step const& other = steps[it->second];
                if (!isGone[it->second] && step.x * other.x + step.y * other.y > 0.8660254f)        // within 30 degrees
                    return it->second;
            }
        return nonstd::nullopt;
    };
    for (uint32_t i = 0; i < steps.size(); ++i)
    {
        if (hasToStay[i] || !hasDirection(steps[i]))
            continue;
        if (nonstd::optional<uint32_t> const other = substituteFor(steps[i]))
        {
            isGone[i] = true;
            hasToStay[*other] = true;
        }
    }
    return Without(steps, isGone);
}

std::vector<Foothold> Pathing::FindFootholds(int x, int y, GroundTree const& tree, GroundAround const& ground, FloorSet const& floors, Sight const& isHidden)
{
    Scene scene = { x, y, tree, ground, isHidden, {}, {} };
    for (Floor const& floor : floors.All())
    {
        scene.floors.push_back(&floor);
        scene.walls.emplace_back();
        WallsAround(floor.shape, scene.walls.back());
    }
    if (scene.floors.empty())
        return {};

    std::vector<std::vector<uint32_t>> const nearby = FloorsByLeaf(scene);
    std::vector<Step> steps;
    for (uint32_t leaf = 0; leaf < nearby.size(); ++leaf)
        for (uint32_t floor : nearby[leaf])
            if (nonstd::optional<Step> step = StepOnto(scene, tree.leaves[leaf], floor, nearby[leaf]))
                steps.push_back(std::move(*step));

    std::vector<Foothold> footholds;
    for (Step const& step : WithoutDetours(WithoutRepeated(scene, std::move(steps))))
        footholds.push_back(step.end);
    return footholds;
}
