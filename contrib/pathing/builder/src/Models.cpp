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

#include "Models.h"
#include "Limits.h"

using namespace Pathing;

static float const LIQUID_TILE = 4.1666665f;                // yards
static uint32_t const NO_NODE = 0xFFFF;
static float const ON_PLANE = 0.01f;                        // yards: then it may be on either side

static std::vector<Triangle> ReadTriangles(View view, size_t count)
{
    std::vector<Triangle> triangles(count);
    for (size_t i = 0; i < count; ++i)
        triangles[i] = view.Get<Triangle>(i * sizeof(Triangle));
    return triangles;
}

static std::vector<Vec3> ReadPoints(View view, size_t count)
{
    std::vector<Vec3> points(count);
    for (size_t i = 0; i < count; ++i)
        points[i] = view.Vector(i * 12);
    return points;
}

static bool AreCornersThere(std::vector<Triangle> const& triangles, size_t points)
{
    return std::all_of(triangles.begin(), triangles.end(), [=](Triangle const& t)
    {
        return std::max({ t.corners[0], t.corners[1], t.corners[2] }) < points;
    });
}

static bool IsWmo(View file)
{
    return file.Has(0, 12) && file.U32(0) == 0x4D564552 && file.U32(4) >= 4 && file.U32(8) == 17;   // MVER
}

// ---- Rooms

char const* Room::Parse(Bytes const& file)
{
    size_t const headBytes = 0x44;
    View const whole(file);
    if (!IsWmo(whole))
        return "has the wrong format: a WMO of version 17 is needed";
    // The size of MOGP is often wrong, and it always goes on to the end.
    View const group = whole.From(8 + size_t(whole.U32(4)));
    if (!group.Has(0, 8 + headBytes) || group.U32(0) != 0x4D4F4750)
        return "has no MOGP";

    View const header = group.From(8);
    uint32_t const flags = header.U32(8);
    isOutdoor = (flags & 0x8) != 0;
    allowsMounts = (flags & 0x8000) != 0;
    bool const isOutOfReach = (flags & 0x80) != 0;          // scenery that one falls through
    bounds = header.Bounds(12);

    View materials, nodes;
    bool isLiquidGood = true;
    if (!ForChunks(header.From(headBytes), [&](std::string const& name, View chunk)
        {
            if (name == "MOPY")
                materials = chunk;
            else if (name == "MOVI")
                triangles = ReadTriangles(chunk, chunk.Size() / 6);
            else if (name == "MOVT")
                points = ReadPoints(chunk, chunk.Size() / 12);
            else if (name == "MOBN")
                nodes = chunk;
            else if (name == "MOBR")
            {
                m_leafTriangles.resize(chunk.Size() / 2);
                for (size_t i = 0; i < m_leafTriangles.size(); ++i)
                    m_leafTriangles[i] = chunk.U16(i * 2);
            }
            else if (name == "MLIQ")
                isLiquidGood = ParseLiquid(chunk);
        }))
        return "is cut off";
    if (!isLiquidGood)
        return "has a broken MLIQ";
    if (materials.Size() / 2 != triangles.size())
        return "has a MOPY that does not go with its MOVI";

    // Solid: what is made to collide, and what is drawn unless it is mere detail
    m_isSolid.resize(triangles.size());
    for (size_t i = 0; i < triangles.size(); ++i)
    {
        uint8_t const use = materials.U8(i * 2);
        bool const isDetail = (use & 0x04) != 0, collides = (use & 0x08) != 0, isDrawn = (use & 0x20) != 0;
        m_isSolid[i] = !isOutOfReach && (collides || (isDrawn && !isDetail));
        if (m_isSolid[i])
            solid.push_back(uint16_t(i));
    }
    return Validate(nodes);
}

bool Room::ParseLiquid(View chunk)
{
    size_t const headBytes = 30;
    size_t const columns = chunk.U32(8), rows = chunk.U32(12);
    if (!chunk.Has(0, headBytes) || columns > 1024 || rows > 1024 || chunk.U32(0) != columns + 1 || chunk.U32(4) != rows + 1)
        return false;
    size_t const corners = (columns + 1) * (rows + 1);
    View const levels = chunk.From(headBytes);
    if (!levels.Has(0, corners * 8 + columns * rows))
        return false;

    m_liquidColumns = uint32_t(columns);
    m_liquidRows = uint32_t(rows);
    m_poolOrigin = chunk.Vector(16);
    m_liquidLevels.resize(corners);
    for (size_t i = 0; i < corners; ++i)
        m_liquidLevels[i] = levels.F32(i * 8 + 4);
    m_isWet.resize(columns * rows);
    for (size_t i = 0; i < m_isWet.size(); ++i)
        m_isWet[i] = (levels.U8(corners * 8 + i) & 0x0F) != 0x0F;
    return true;
}

// Reads the tree. An error, or null
char const* Room::Validate(View nodes)
{
    size_t const rowBytes = 16;
    for (size_t at = 0; at + rowBytes <= nodes.Size(); at += rowBytes)
    {
        View const row = nodes.From(at);
        Node node;
        node.axis = (row.U16(0) & 4) ? -1 : row.U16(0) & 3;
        node.below = row.U16(2);
        node.above = row.U16(4);
        node.count = row.U16(6);
        node.first = row.U32(8);
        node.middle = row.F32(12);
        m_branches.push_back(node);
    }

    // With at most one way to each node and none to the first, no walk from there can go in circles.
    std::vector<int> waysTo(m_branches.size() + 1);
    bool isInside = true;
    for (Node const& node : m_branches)
        if (node.axis < 0)
            isInside &= uint64_t(node.first) + node.count <= m_leafTriangles.size();
        else
        {
            isInside &= node.axis <= Z;
            for (uint32_t child : { node.below, node.above })
                if (child != NO_NODE)
                    ++waysTo[std::min<size_t>(child, m_branches.size())];
        }
    isInside &= std::all_of(m_leafTriangles.begin(), m_leafTriangles.end(), [&](uint16_t triangle) { return triangle < triangles.size(); });
    bool const isTree = !waysTo.front() && !waysTo.back() && std::all_of(waysTo.begin(), waysTo.end(), [](int ways) { return ways <= 1; });
    if (!isInside || !isTree)
        return "is damaged: its triangles cannot be looked up";
    return AreCornersThere(triangles, points.size()) ? nullptr : "is damaged: a corner is missing";
}

void Room::Query(Vec3 const& from, Vec3 const& to, std::vector<uint16_t>& found) const
{
    found.clear();
    if (m_branches.empty() || m_leafTriangles.empty())
        found = solid;
    else
        Descend(0, from, to, found);
}

void Room::Descend(uint32_t index, Vec3 const& from, Vec3 const& to, std::vector<uint16_t>& found) const
{
    if (index == NO_NODE)
        return;
    Node const& node = m_branches[index];
    if (node.axis < 0)
    {
        for (uint32_t i = node.first; i < node.first + node.count; ++i)
            if (m_isSolid[m_leafTriangles[i]])
                found.push_back(m_leafTriangles[i]);
        return;
    }

    float const atStart = from[node.axis] - node.middle;
    float const atEnd = to[node.axis] - node.middle;
    if (std::fabs(atStart) <= ON_PLANE || std::fabs(atEnd) <= ON_PLANE)
    {
        Descend(node.above, from, to, found);
        Descend(node.below, from, to, found);
        return;
    }

    uint32_t const near = atStart > 0.0f ? node.above : node.below;
    uint32_t const far = atStart > 0.0f ? node.below : node.above;
    if ((atStart > 0.0f) == (atEnd > 0.0f))
    {
        Descend(near, from, to, found);
        return;
    }
    Vec3 const between = (to - from) * (atStart / (atStart - atEnd)) + from;
    Descend(near, from, between, found);
    Descend(far, between, to, found);
}

nonstd::optional<float> Room::LiquidAt(Vec3 const& p) const
{
    // Negative ones become too large.
    auto const tileOf = [](float yards) { return uint32_t(int32_t(std::floor(yards / LIQUID_TILE))); };
    uint32_t const column = tileOf(p.x - m_poolOrigin.x);
    uint32_t const row = tileOf(p.y - m_poolOrigin.y);
    if (column < m_liquidColumns && row < m_liquidRows && m_isWet[row * m_liquidColumns + column])
        return m_liquidLevels[row * (m_liquidColumns + 1) + column];
    return nonstd::nullopt;
}

nonstd::optional<float> Room::SurfaceOver(Outline const& polygon) const
{
    for (Vec3 const& corner : polygon)
        if (nonstd::optional<float> const level = LiquidAt(corner))
            if (*level - corner.z > Limits::WADING_DEPTH)
                return level;
    return nonstd::nullopt;
}

// ---- Where the rooms are

RoomMap::Squares RoomMap::SquaresOf(Box const& box) const
{
    auto const squareOf = [this](float position, float start, int count)
    {
        return int(std::min(std::max(0.0f, (position - start) / m_yards), float(count - 1)));
    };
    return { squareOf(box.low.x, m_area.low.x, m_columns), squareOf(box.low.y, m_area.low.y, m_rows),
             squareOf(box.high.x, m_area.low.x, m_columns), squareOf(box.high.y, m_area.low.y, m_rows) };
}

void RoomMap::Draw(std::vector<Box> const& bounds)
{
    m_bounds = bounds;
    m_area = Box();
    for (Box const& box : bounds)
        if (!box.IsEmpty())
            m_area.Add(box);
    m_columns = m_rows = 0;
    if (m_area.IsEmpty())
        return;

    Vec3 const size = m_area.Size();
    m_yards = std::max(16.0f, std::max(size.x, size.y) / float(MOST_SQUARES));
    m_columns = Clamp(int(size.x / m_yards) + 1, 1, MOST_SQUARES);
    m_rows = Clamp(int(size.y / m_yards) + 1, 1, MOST_SQUARES);
    m_squares.assign(size_t(m_columns) * m_rows, {});
    m_spans.assign(bounds.size(), {});
    for (size_t i = 0; i < bounds.size(); ++i)
    {
        if (bounds[i].IsEmpty())
            continue;
        m_spans[i] = SquaresOf(bounds[i]);
        for (int y = m_spans[i].top; y <= m_spans[i].bottom; ++y)
            for (int x = m_spans[i].left; x <= m_spans[i].right; ++x)
                m_squares[size_t(y) * m_columns + x].push_back(uint16_t(i));
    }
}

void RoomMap::Find(Vec3 const& from, Vec3 const& to, std::vector<uint16_t>& found) const
{
    found.clear();
    if (!m_columns)
        return;
    Box line;
    line.Add(from);
    line.Add(to);
    Squares const span = SquaresOf(line);
    for (int y = span.top; y <= span.bottom; ++y)
        for (int x = span.left; x <= span.right; ++x)
            for (uint16_t room : m_squares[size_t(y) * m_columns + x])
                // Only in the first square that both are in
                if (x == std::max(span.left, m_spans[room].left) && y == std::max(span.top, m_spans[room].top)
                    && m_bounds[room].IsMetBy(from, to))
                    found.push_back(room);
    if (span.left != span.right || span.top != span.bottom)
        std::sort(found.begin(), found.end());
}

// ---- Loading

template <class T, class Load>
T const* ModelStore::Get(Shelf<T>& shelf, std::string const& name, Load load)
{
    Slot<T>* slot;
    {
        std::lock_guard<std::mutex> guard(m_mutex);
        slot = &shelf[Lower(name)];
    }
    // Others wait for the first one that comes.
    std::call_once(slot->once, [&]
    {
        std::unique_ptr<T> model = load();
        std::lock_guard<std::mutex> guard(m_mutex);
        slot->model = std::move(model);
    });
    return slot->model.get();
}

Building const* ModelStore::LoadedBuilding(std::string const& name)
{
    return Get(m_loadedBuildings, name, [&]
    {
        std::unique_ptr<Building> building = LoadBuilding(name);
        if (building && buildFloors)
            buildFloors(*building);
        return building;
    });
}

Doodad const* ModelStore::LoadedDoodad(std::string const& name)
{
    return Get(m_doodads, name, [&] { return LoadDoodad(name); });
}

std::unique_ptr<Building> ModelStore::LoadBuilding(std::string const& name)
{
    nonstd::optional<Bytes> const root = m_files.Read(name);
    if (!root || !IsWmo(*root))
    {
        m_files.Complain("%s: %s", name.c_str(), root ? "has the wrong format: a WMO of version 17 is needed" : "is missing");
        return nullptr;
    }

    std::unique_ptr<Building> building = std::make_unique<Building>();
    building->name = name;
    uint32_t parts = 0;
    bool hasHeader = false;
    bool const endsWell = ForChunks(*root, [&](std::string const& chunkName, View chunk)
    {
        if (chunkName == "MOHD")
        {
            hasHeader = chunk.Size() >= 0x40;
            parts = chunk.U32(4);
        }
        // The header has a box too, but not every exporter got it right.
        else if (chunkName == "MOGI")
            for (size_t at = 0; at + 32 <= chunk.Size(); at += 32)
                building->bounds.Add(chunk.Bounds(at + 4));
    });
    if (!hasHeader || !endsWell || parts > 0xFFFF)
    {
        m_files.Complain("%s: is damaged, or parts of it are missing", name.c_str());
        return nullptr;
    }
    if (building->bounds.IsEmpty())
        building->bounds = { Vec3(), Vec3() };

    Checksum checksum;
    checksum.Add(*root);
    uint32_t absent = 0;
    for (uint32_t i = 0; i < parts; ++i)
    {
        char number[16];
        snprintf(number, sizeof(number), "_%03u.wmo", i);
        std::string const partName = WithExtension(name, number);
        nonstd::optional<Bytes> const part = m_files.Read(partName);
        if (!part)
        {
            ++absent;
            continue;
        }
        checksum.Add(*part);
        Room room;
        if (char const* problem = room.Parse(*part))
        {
            m_files.Complain("%s: %s", partName.c_str(), problem);
            return nullptr;
        }
        building->rooms.push_back(std::move(room));
    }
    if (absent)
        m_files.Complain("%s: went without %u of its rooms", name.c_str(), absent);

    std::vector<Box> bounds;
    for (Room const& room : building->rooms)
        bounds.push_back(room.bounds);
    building->roomMap.Draw(bounds);

    // The same model has other floors by other rules.
    if (m_steepest != Limits::STEEPEST)
        checksum.Add(&m_steepest, sizeof(m_steepest));
    building->checksum = checksum.Get();
    return building;
}

std::unique_ptr<Doodad> ModelStore::LoadDoodad(std::string const& name)
{
    nonstd::optional<Bytes> const file = m_files.Read(name);
    View const view = file ? View(*file) : View();
    if (!view.Has(0, 0xE8) || view.U32(0) != 0x3032444D || view.U32(4) != 0x108)
    {
        m_files.Complain("%s: %s", name.c_str(), file ? "has the wrong format: an M2 of version 264 is needed" : "is missing");
        return nullptr;
    }

    std::unique_ptr<Doodad> doodad = std::make_unique<Doodad>();
    doodad->drawn = view.Bounds(0xA0);
    doodad->solid = view.Bounds(0xBC);
    size_t const corners = view.U32(0xD8), points = view.U32(0xE0);
    size_t const cornersAt = view.U32(0xDC), pointsAt = view.U32(0xE4);
    bool isGood = corners % 3 == 0 && (!corners || view.Has(cornersAt, corners * 2)) && (!points || view.Has(pointsAt, points * 12));
    if (isGood)
    {
        doodad->triangles = ReadTriangles(view.From(cornersAt), corners / 3);
        doodad->points = ReadPoints(view.From(pointsAt), points);
        isGood = AreCornersThere(doodad->triangles, points);
    }
    if (!isGood)
    {
        m_files.Complain("%s: has triangles that make no sense", name.c_str());
        return nullptr;
    }
    Checksum checksum;
    checksum.Add(*file);
    doodad->checksum = checksum.Get();
    return doodad;
}

bool Doodad::IsSlim() const
{
    return std::min(drawn.high.x - drawn.low.x, drawn.high.y - drawn.low.y) < 1.0f;      // a yard
}
