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

#include "TileMaker.h"
#include "Limits.h"
#include "Links.h"
#include "Output.h"

using namespace Pathing;

// ---- Buildings

// Goes into every PD4. A new number makes the files of earlier versions out of date.
static uint32_t const MODEL_RULES = 5;

// Cuts a triangle at a level. upper and lower get the parts, or nothing when they only touch it.
static void CutAtLevel(Outline const& triangle, float level, Outline& upper, Outline& lower)
{
    Slicer slicer;
    slicer.Lay(triangle, { { 0.0f, 0.0f, 1.0f }, -level }, 0.0f);
    // Always from the lower end, so that two triangles get the same point on their common edge
    auto const meet = [=](Vec3 const& a, float atA, Vec3 const& b, float atB) -> Vec3
    {
        Vec3 const p = a.z <= b.z ? Crossing(a, atA, b, atB) : Crossing(b, atB, a, atA);
        return { p.x, p.y, level };
    };
    if (slicer.HasFront())
        slicer.Collect(1.0f, upper, meet);
    if (slicer.HasBack())
        slicer.Collect(-1.0f, lower, meet);
}

static void AddTriangles(Room const& room, float steepest, FloorSet& floors)
{
    uint8_t const traits = (room.allowsMounts ? FLOOR_MOUNTS : 0) | (room.isOutdoor ? FLOOR_OUTDOOR : 0);
    auto const add = [&](Outline const& shape, nonstd::optional<float> level)
    {
        Outline copy = shape;
        if (!(Steepness(shape) >= (level ? Limits::STEEPEST_SUBMERGED : steepest)) || !Tidy(copy, false))
            return;
        Floor floor;
        floor.shape = shape;
        floor.source.traits = traits | (level ? FLOOR_SUBMERGED : 0);
        floor.source.liquidLevel = level ? *level : 0.0f;
        floors.Add(std::move(floor));
    };

    for (uint16_t index : room.solid)
    {
        Outline const triangle = { room.Corner(index, 0), room.Corner(index, 1), room.Corner(index, 2) };
        nonstd::optional<float> const level = Steepness(triangle) > 0.0f ? room.SurfaceOver(triangle) : nonstd::nullopt;
        if (!level)
        {
            add(triangle, nonstd::nullopt);
            continue;
        }
        Outline dry, wet;
        CutAtLevel(triangle, *level, dry, wet);
        if (dry.size() >= 3)
            add(dry, nonstd::nullopt);
        if (wet.size() >= 3)
            add(wet, level);
    }
}

void Pathing::MakeBuildingFloors(Building& building, FileStore& files, float steepest)
{
    std::string const name = WithExtension(building.name, ".pd4");
    Checksum checksum;
    checksum.Add(MODEL_RULES);
    checksum.Add(building.checksum);
    if (nonstd::optional<Bytes> const old = files.ReadOutput(name))
        if (nonstd::optional<std::vector<ModelFloor>> floors = ReadModelFile(*old, checksum.Get()))
        {
            building.floors = std::move(*floors);
            return;
        }

    FloorSet set(FloorIndex::Use::Model, building.bounds, FLOOR_MOUNTS | FLOOR_OUTDOOR | FLOOR_SUBMERGED);
    for (Room const& room : building.rooms)
        AddTriangles(room, steepest, set);
    set.Shape();
    LinkFloors(set, {}, SightInside(building));

    // One cannot get onto the tops of beams and walls, so these go.
    std::list<Floor>& floors = set.All();
    for (auto floor = floors.begin(); floor != floors.end();)
        floor = floor->links.empty() ? set.Remove(floor) : std::next(floor);
    set.Number();
    for (Floor const& floor : floors)
        building.floors.push_back({ floor.source.traits, floor.source.liquidLevel, floor.result.corners });
    building.isMade = true;
    files.Write(name, WriteModelFile(set, building.bounds, checksum.Get()));
}

// ---- Tiles

// Triangles of doodads that are smaller do not count as floors.
static float const SMALLEST_OF_DOODAD = 1.0f;

Placement Pathing::PlaceOf(Spawn const& spawn)
{
    // In parts of 1024. The files were made with six decimals of it.
    uint64_t const rounded = (uint64_t(spawn.scale) * 1000000 + 512) / 1024;
    return Placement(spawn.position, spawn.rotation, float(double(rounded) / 1e6));
}

TileMaker::TileMaker(int x, int y, TileFile&& file, ModelStore& models) : m_tileX(x), m_tileY(y), m_relief(std::make_unique<Terrain>(std::move(file.terrain)))
{
    for (Spawn const& spawn : file.doodads)
        if (Doodad const* doodad = models.LoadedDoodad(spawn.name))
            m_standing.emplace_back(doodad, PlaceOf(spawn), spawn.id);
    for (Spawn const& spawn : file.buildings)
        if (Building const* building = models.LoadedBuilding(spawn.name))
            m_standing.emplace_back(building, PlaceOf(spawn), spawn.extents, spawn.id);
    m_heights = MakeCellHeights(*m_relief);
    m_sides = std::make_unique<SideHeights>(*m_heights);
    BuildFloors();
}

TileMaker::TileMaker(int x, int y, Object const& building) : m_tileX(x), m_tileY(y), m_standing(1, building)
{
    BuildFloors();
}

static Box SquareOfTile(int x, int y)
{
    std::pair<float, float> const rows = TileEnds(y), columns = TileEnds(x);
    return { { rows.first, columns.first, 0.0f }, { rows.second, columns.second, 0.0f } };
}

void TileMaker::BuildFloors()
{
    Box const square = SquareOfTile(m_tileX, m_tileY);
    for (Object const& object : m_standing)
        m_area.Add(object.drawn);
    if (m_standing.empty())
        m_area = square;
    for (int axis : { X, Y })
    {
        m_area.low[axis] = std::max(m_area.low[axis], square.low[axis]);
        m_area.high[axis] = std::min(m_area.high[axis], square.high[axis]);
    }

    m_set = std::make_unique<FloorSet>(FloorIndex::Use::Tile, m_area, FLOOR_OUTDOOR | FLOOR_SUBMERGED);
    for (Object const& object : m_standing)
        AcceptAllOf(object);
    m_set->Shape();
    m_set->Number();
}

void TileMaker::AcceptAllOf(Object const& object)
{
    Floor start;
    start.source.object = &object;
    start.source.tile = PackTile(m_tileX, m_tileY);

    if (object.doodad)
    {
        if (object.doodad->IsSlim())
            return;
        start.source.traits = FLOOR_MOUNTS | FLOOR_OUTDOOR;
        for (Triangle const& triangle : object.doodad->triangles)
        {
            auto const corner = [&](int i) -> Vec3 const& { return object.doodad->points[triangle.corners[i]]; };
            Floor floor = start;
            floor.shape = { object.place.ToWorld<Z, X>(corner(0)), object.place.ToWorld<Z, Z>(corner(1)), object.place.ToWorld<Z, Z>(corner(2)) };
            if (Area(floor.shape) >= SMALLEST_OF_DOODAD)
                Accept(std::move(floor));
        }
        return;
    }

    for (ModelFloor const& source : object.building->floors)
    {
        start.source.traits = source.traits | FLOOR_OF_BUILDING;
        start.source.liquidLevel = start.IsSubmerged() ? object.place.GetPosition().z + source.level : 0.0f;
        Outline placed;
        for (Vec3 const& corner : source.corners)
            placed.push_back(object.place.ToWorld<X, X>(corner));
        // Into triangles again, they are joined anew
        for (size_t i = 2; i < placed.size(); ++i)
        {
            Floor floor = start;
            floor.shape = { placed[0], placed[i - 1], placed[i] };
            Outline copy = floor.shape;
            if (Tidy(copy, false))
                Accept(std::move(floor));
        }
    }
}

void TileMaker::Accept(Floor&& floor)
{
    if (floor.IsFlatEnough() && CutToTile(floor.shape))
        m_set->Add(std::move(floor));
}

bool TileMaker::CutToTile(Outline& polygon) const
{
    Box const square = SquareOfTile(m_tileX, m_tileY);
    bool wasCut = false;
    Slicer slicer;
    Outline part;
    for (std::pair<Axis, bool> const& side : { std::make_pair(X, false), std::make_pair(Y, true), std::make_pair(X, true), std::make_pair(Y, false) })
    {
        Axis const axis = side.first;
        float const border = side.second ? square.high[axis] : square.low[axis];
        Plane plane;
        plane.normal[axis] = side.second ? -1.0f : 1.0f;
        plane.offset = side.second ? border : -border;
        slicer.Lay(polygon, plane, Limits::CLIP_THICKNESS);
        if (!slicer.HasFront())
            return false;
        if (!slicer.HasBack())
            continue;
        if (!slicer.Front(part))
            return false;
        // What is new lies on the border exactly.
        for (Vec3& p : part)
            if (std::find(polygon.begin(), polygon.end(), p) == polygon.end())
                p[axis] = border;
        polygon.swap(part);
        wasCut = true;
    }
    if (!wasCut)
        return true;

    // Not Tidy(): where the ring closes, the last corners go here and not the first.
    part = WithoutCrowding(polygon);
    while (part.size() > 1 && IsCrowded(part.front(), part.back()))
        part.pop_back();
    if (part.size() < 3 || Area(part) < Limits::SMALLEST_AREA)
        return false;
    for (size_t i = 2; i + 1 < part.size(); ++i)
        if (IsCrowded(part.front(), part[i]))
            return false;
    polygon.swap(part);
    return true;
}

nonstd::optional<Bytes> TileMaker::Finish(Around const& around)
{
    Box const reach = SquareOfTile(m_tileX, m_tileY).Grown(2.0f);      // as far as links can lead

    // The tiles around come west to east, each column from north to south. A tile's objects only matter if one can get there.
    std::vector<Floor*> guests;
    std::vector<Object const*> own, obstacles;
    for (Object const& object : m_standing)
        own.push_back(&object);
    obstacles = own;
    for (int i = 0; i < 9; ++i)
    {
        TileMaker const* other = around[i % 3 * 3 + i / 3];
        if (!other || other == this)
            continue;
        std::vector<Floor*> close;
        for (Floor& floor : other->m_set->All())
            if (floor.bounds.OverlapsFlat(reach))
                close.push_back(&floor);
        if (close.empty())
            continue;
        guests.insert(guests.end(), close.begin(), close.end());
        for (Object const& object : other->m_standing)
            obstacles.push_back(&object);
    }
    LinkFloors(*m_set, guests, SightAmong(obstacles));

    GroundTree tree;
    std::vector<Foothold> footholds;
    if (!m_relief)
        tree = MakeEmptyTree();
    else
    {
        tree = MakeGroundTree(m_tileX, m_tileY, *m_relief, *m_heights, m_standing);
        GroundAround ground = { *m_heights, {} };
        for (int i = 0; i < 9; ++i)
            if (around[i])
                ground.sides[i] = around[i]->m_sides.get();
        footholds = FindFootholds(m_tileX, m_tileY, tree, ground, *m_set, SightAmong(own));
    }

    // The others only need the sides from now on.
    m_relief.reset();
    m_heights.reset();
    return WriteTileFile(m_tileX, m_tileY, *m_set, m_area, tree, footholds);
}
