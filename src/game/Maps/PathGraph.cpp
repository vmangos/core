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

#include "PathGraph.h"
#include "MoveMapSharedDefines.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>
#include <map>
#include <set>
#include <stdexcept>

namespace Pathing
{
// ---- The files

static float const HALF_WORLD = 17066.666f;
static float const TILE_SIZE = 533.33333f;
static int const CELL_COUNT_SIDE = 512;                     // on the side of a tile
static float const CELLS_PER_YARD = 0.96f;
static float const CELL_SIZE = 1.0f / CELLS_PER_YARD;
static uint32 const ROOTS = 256;                            // the quadtree's first nodes: a tile's chunks
static int const ROOT_CELLS = 32;
static int const BUCKETS = 64;                              // on the side of a tile, to look up its surfaces

static uint32 const VERSION_TILE = 0x3010;
static uint32 const VERSION_MODEL = 0x30;

static uint8 const FLOOR_IS_SUBMERGED = 0x04;
static uint8 const GROUND_OPEN = 0x03;
static uint8 const GROUND_TOO_STEEP = 0x05;
static uint8 const GROUND_WET = 0x08;                      // a flag, deeper than one can wade
static uint32 const WHOLE_EDGE = 0xFFFFFF;
static uint32 const SAME_FILE = 0xFFFFFFFF;
static uint32 const NO_CELL = 0xFFFFFFFF;
static float const NO_GROUND = -10000.0f;                   // heights under this stand for a hole

#pragma pack(push, 1)
struct FileSurface
{
    uint8 flags;
    uint8 cornersHere;
    uint8 linksHere;
    uint8 unused;
    float normal[3];
    float distance;
    uint32 cornersFrom;
    uint32 linksFrom;
    float height;
};

struct FileLink
{
    uint8 flags;
    uint8 edge;
    uint16 unused;
    uint32 unusedPoint;
    uint32 portal;                                          // 24 bits first index, 8 bits count
    uint32 tile;
    uint16 surface;
    uint16 unknown;
};

struct FileStep
{
    uint16 tile;
    int16 unknown;
    uint16 surface;
    uint16 unknown2;
    float position[3];
    int16 edge;
    uint16 unknown3;
};

struct FileLeaf
{
    uint16 stepsFrom;
    uint8 stepCount;
    uint8 type;
    int16 liquidLevel;
    uint16 unused;
    uint16 westCell, northCell, eastCell, southCell;
};

union FileCell
{
    FileLeaf leaf;
    uint32 quarters[4];                                     // the quarters, clockwise from the corner with the lowest x and y
};
#pragma pack(pop)

static_assert(sizeof(FileSurface) == 0x20 && sizeof(FileLink) == 0x14 && sizeof(FileStep) == 0x18 && sizeof(FileCell) == 0x10, "pathing file");

// ---- The searches

static uint32 const MAX_SEARCHED = 8192;                    // nodes, for one path. 16 bits have to do for their numbers
static uint32 const MAX_SEARCHED_CUT_OFF = 1024;            // ... to a place that no way leads to, only to get nearer
static uint32 const MAX_ISLAND = 32;                        // nodes round the end, to find out about that first
static uint32 const SEARCHED_BEFORE_GUIDE = 128;            // a search that is this long asks the regions for the way,
static uint32 const MAX_GUIDED = 16000;                     // and looks at no more of them than these
static uint32 const MAX_SEARCHED_GUIDED_OFF = 2048;         // nodes, when they say that there is none
static float const GUIDE_SLACK = 1.05f;                     // a region is only gone to when a way through it is no longer
static float const GUIDE_EXTRA = 10.0f;                     // than the best one times this, and yards more
static int const REGION_CELLS = 32;                         // on the side of a region of squares. Roots are that large
static float const REGION_SIZE = 32.0f;                     // ... of surfaces, in yards
static float const REGION_HEIGHT = 8.0f;
static float const WALK_STEP = 1.1f;                        // up or down, straight on
static float const CHEAP_STEP = 0.7f;                       // links go up to 2 yards: a higher step than this one is
static float const STEP_COST = 5.0f;                        // only taken when the way round is long, in yards a yard
static float const EAGERNESS = 1.2f;                        // over 1 a search goes for the end more than for the shortest way
static uint32 const MAX_WALKED = 512;                       // nodes, straight on
static size_t const MAX_POINTS = 250;
static float const CORNER_DISTANCE = 0.5f;                  // a way keeps this far from the ends of a portal
static float const STEP_RANGE = 2.1f;                       // between a square and a surface that a contact joins
static float const CONTACT_STEP = 1.6f;
static float const CONTACT_GAP = 3.0f;                      // a contact that is further off the ground joins nothing
static float const GROUND_STEP = 4.0f;                      // between two points that follow the ground
static float const GROUND_TOLERANCE = 0.3f;

// The files call ground of more than 53 degrees steep, a cliff too. Creatures climb what is up to 75.
static float const MAX_CLIMB = 3.73f;                       // its tangent
// The files call water of more than 1.5 yards deep. To the server nothing is under water before 2.
static float const MAX_WADE = 2.0f;

struct Surface
{
    Vector3 normal;
    float distance;
    float low[2], high[2];
    float bottom, top;
    uint32 firstVertex;
    uint32 linksFrom;
    uint32 stepsFrom;                                       // of Tile::surfaceContacts
    uint16 stepCount;
    uint16 linksHere;
    uint8 cornersHere;
    uint8 flags;
};

struct Link
{
    Vector3 left, right;                                    // of the portal, seen by who goes through it
    int32 tile;                                             // y << 8 | x, -1 for the own
    uint16 surface;
    uint8 edge;
};

// A square of the ground, or the four quarters that one is divided into. This is most of what a tile takes: everything
// about a leaf is together here, in 16 bytes.
union Cell
{
    struct
    {
        uint16 westCell;
        uint8 flags;                                        // NavTerrain
        uint8 shape;                                        // the size in cells and IN_LIQUID, 0 when divided: no child's number is that high
        uint16 northCell;
        int16 liquidLevel;
        uint32 firstNeighbor;                               // of Tile::GetNeighbor: the usable squares of this tile around it
        uint16 firstContact;                                // of Tile::cellContacts
        uint8 neighborCount;                                // up to 32 on a side
        uint8 contactCount;

        bool IsLiquid() const { return (shape & IN_LIQUID) != 0; }
        int GetSize() const { return shape & ~IN_LIQUID; }
        int GetEastCell() const { return westCell + GetSize() - 1; }
        int GetSouthCell() const { return northCell + GetSize() - 1; }
    } leaf;
    uint32 quarters[4];

    static uint8 const IN_LIQUID = 0x80;
    bool IsLeaf() const { return leaf.shape != 0; }
};

static_assert(sizeof(Cell) == 0x10, "a tile's squares");

struct Contact
{
    Vector3 position;
    uint32 cell;
    uint16 surface;
};

// Nodes near each other that one can walk between without leaving them, and that the same may walk on. Whether there is a
// way, and about where, is found out with these much sooner than with the nodes.
struct Region
{
    uint32 linksFrom;                                       // of Tile::regionLinks, up to the next region's
    uint32 cellsFrom;                                       // of Tile::borderCells, too
    uint32 flags;                                           // without NAV_STEEP_SLOPES
};

struct RegionLink
{
    Vector3 a, b;                                           // the ends of where the regions touch
    uint32 target;                                          // a region of this tile, or a surface of another
    int32 tile;                                             // y << 8 | x, -1 for the own
};

struct Tile
{
    int x = 0, y = 0;
    std::vector<Surface> surfaces;
    std::vector<Vector3> vertices;                          // every surface's own, counterclockwise from above
    std::vector<Link> links;
    std::vector<Cell> cells;
    std::vector<uint16> neighbors;                          // of the cells. When their numbers fit, that is nearly always,
    std::vector<uint32> wideNeighbors;                      // otherwise here
    std::vector<Contact> contacts;
    std::vector<uint32> surfaceContacts;                    // numbers of contacts, for each surface
    std::vector<uint32> cellContacts;                       // ... for each cell
    std::vector<uint32> bucketStarts;
    std::vector<uint16> buckets;
    std::vector<Region> regions;                            // and one more, for where the last one's links end
    std::vector<RegionLink> regionLinks;
    std::vector<uint32> borderCells;                        // the squares of each region that are at the tile's border
    std::vector<uint16> surfaceRegions;                     // the region of each surface
    std::vector<uint16> cellRegions;                        // ... of each cell
    float low[2] = { 0, 0 };                                // of the buckets
    float bucketSize[2] = { 1, 1 };
    std::unique_ptr<TerrainSource> terrain;

    uint32 GetNeighbor(uint32 i) const { return wideNeighbors.empty() ? neighbors[i] : wideNeighbors[i]; }

    float GetSurfaceHeight(Surface const& surface, float px, float py) const
    {
        return -(surface.normal.x * px + surface.normal.y * py + surface.distance) / surface.normal.z;
    }

    int GetBucket(float value, int axis) const
    {
        return std::min(BUCKETS - 1, std::max(0, int((value - low[axis]) / bucketSize[axis])));
    }
};

// ---- Nodes: bit 32 up the tile + 1, bit 31 a cell, below it the number

static NodeRef const CELL_BIT = 0x80000000;

static NodeRef MakeRef(Tile const& tile, uint32 index, bool isCell)
{
    return (NodeRef(tile.y * Graph::TILES + tile.x + 1) << 32) | (isCell ? CELL_BIT : 0) | index;
}

static bool IsCell(NodeRef node) { return (node & CELL_BIT) != 0; }
static uint32 GetIndex(NodeRef node) { return uint32(node & 0x7FFFFFFF); }

static float Cross2D(Vector3 const& a, Vector3 const& b) { return a.x * b.y - a.y * b.x; }
static float Cross2D(Vector3 const& a, Vector3 const& b, Vector3 const& c) { return Cross2D(b - a, c - a); }
static float Distance2D(Vector3 const& a, Vector3 const& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y)); }

static Vector3 ClosestOnSegment2D(Vector3 const& a, Vector3 const& b, Vector3 const& p)
{
    Vector3 const d = b - a;
    float const length = d.x * d.x + d.y * d.y;
    float const t = length > 0.0f ? ((p.x - a.x) * d.x + (p.y - a.y) * d.y) / length : 0.0f;
    return a + d * std::min(1.0f, std::max(0.0f, t));
}

// Shortens a segment to a convex outline. exit: the edge where it ends
static bool TrimSegment(Vector3 const* corners, uint32 count, Vector3 const& from, Vector3 const& direction, float& first, float& last, uint32& exit)
{
    first = -FLT_MAX;
    last = FLT_MAX;
    exit = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        Vector3 const& a = corners[i];
        Vector3 const& b = corners[i + 1 < count ? i + 1 : 0];
        Vector3 const edge = b - a;
        float const length = std::sqrt(edge.x * edge.x + edge.y * edge.y);
        if (length < 0.0001f)
            continue;
        // How far out, at the line's start and gained along it
        float const outside = -Cross2D(edge, from - a) / length;
        float const gain = -Cross2D(edge, direction) / length;
        if (std::fabs(gain) < 0.000001f)
        {
            if (outside > 0.02f)
                return false;
            continue;
        }
        float const t = -outside / gain;
        if (gain > 0.0f)
        {
            if (t < last)
            {
                last = t;
                exit = i;
            }
        }
        else if (t > first)
            first = t;
    }
    return first <= last;
}

static bool IsWithin(Vector3 const* corners, uint32 count, Vector3 const& p, float tolerance)
{
    for (uint32 i = 0; i < count; ++i)
    {
        Vector3 const edge = corners[i + 1 < count ? i + 1 : 0] - corners[i];
        float const side = Cross2D(edge, p - corners[i]);
        if (side < 0.0f && side < -tolerance * std::sqrt(edge.x * edge.x + edge.y * edge.y))
            return false;
    }
    return true;
}

// ---- Reading

// Whether all are numbers that a position can have
static bool AreOnMap(float const* values, size_t count)
{
    return std::all_of(values, values + count, [](float value) { return std::fabs(value) < 3.0f * HALF_WORLD; });
}

struct FileData
{
    std::vector<FileSurface> surfaces;
    std::vector<FileLink> links;
    std::vector<FileStep> contacts;
    std::vector<FileCell> cells;
    std::vector<uint32> indices, portalIndices;
    std::vector<float> vertices, portalVertices;

    // problem: what is wrong with the file, when it returns false
    bool Read(std::vector<uint8> const& file, uint32 wantedVersion, std::string& problem);

    private:
        void CheckReferences() const;
        void CheckQuadtree() const;
};

// A file is a row of chunks: a name of four letters, stored backwards, the size, and as many bytes.
struct ChunkTable
{
    std::map<std::string, std::pair<uint8 const*, size_t>> chunks;

    explicit ChunkTable(std::vector<uint8> const& file)
    {
        for (size_t at = 0; at < file.size();)
        {
            uint32 size = 0;
            if (file.size() - at >= 8)
                memcpy(&size, &file[at + 4], 4);
            if (file.size() - at < 8 || file.size() - at - 8 < size)
                throw std::runtime_error("ends too early");
            chunks[std::string(file.rend() - at - 4, file.rend() - at)] = { file.data() + at + 8, size };
            at += 8 + size_t(size);
        }
    }

    // A chunk as rows of one type, none if there is no such chunk
    template <class T>
    std::vector<T> Get(char const* name) const
    {
        auto const chunk = chunks.find(name);
        if (chunk == chunks.end() || !chunk->second.second)
            return {};
        if (chunk->second.second % sizeof(T))
            throw std::runtime_error(std::string("has half a row in ") + name);
        std::vector<T> rows(chunk->second.second / sizeof(T));
        memcpy(rows.data(), chunk->second.first, chunk->second.second);
        return rows;
    }
};

static void Demand(bool condition, char const* problem)
{
    if (!condition)
        throw std::runtime_error(problem);
}

// Whether a list has so many entries from a place on
static bool Has(size_t listSize, uint32 first, uint32 count) { return first <= listSize && count <= listSize - first; }

bool FileData::Read(std::vector<uint8> const& file, uint32 wantedVersion, std::string& problem)
{
    try
    {
        ChunkTable const table(file);
        Demand(table.Get<uint32>("MVER") == std::vector<uint32>(1, wantedVersion), "has another version");
        vertices = table.Get<float>("MSVT");
        indices = table.Get<uint32>("MSVI");
        surfaces = table.Get<FileSurface>("MSUR");
        links = table.Get<FileLink>("MSLK");
        portalVertices = table.Get<float>("MSPV");
        portalIndices = table.Get<uint32>("MSPI");
        cells = table.Get<FileCell>("MPRR");
        contacts = table.Get<FileStep>("MPRL");
        CheckReferences();
        CheckQuadtree();
        return true;
    }
    catch (std::runtime_error const& error)
    {
        problem = error.what();
        return false;
    }
}

// That nothing points to what is not there, and that no number is endless or none: with one a search would go on forever
void FileData::CheckReferences() const
{
    auto const checkCorners = [](std::vector<float> const& positions, std::vector<uint32> const& numbers)
    {
        Demand(positions.size() % 3 == 0 && AreOnMap(positions.data(), positions.size()), "has a corner that is nowhere");
        uint32 const highest = numbers.empty() ? 0 : *std::max_element(numbers.begin(), numbers.end());
        Demand(numbers.empty() || highest < positions.size() / 3, "lacks a corner");
    };
    checkCorners(vertices, indices);
    checkCorners(portalVertices, portalIndices);

    Demand(surfaces.size() <= 0xFFFF, "has too many surfaces");
    Demand(contacts.size() <= 0xFFFF, "has too many contacts");
    for (FileSurface const& surface : surfaces)
    {
        Demand(surface.cornersHere >= 3 && Has(indices.size(), surface.cornersFrom, surface.cornersHere), "has a surface without corners");
        Demand(!surface.linksHere || Has(links.size(), surface.linksFrom, surface.linksHere), "has a surface without its links");
        Demand(AreOnMap(surface.normal, 3) && surface.normal[2] > 0.01f, "has a surface that nobody can stand on");
    }
    for (FileLink const& link : links)
    {
        uint32 const first = link.portal & 0xFFFFFF, count = link.portal >> 24;
        Demand(first == WHOLE_EDGE || Has(portalIndices.size(), first, count), "has a link without its portal");
    }
    for (FileStep const& contact : contacts)
        Demand(AreOnMap(contact.position, 3), "has a contact that is nowhere");
}

void FileData::CheckQuadtree() const
{
    if (cells.empty())
        return;
    Demand(cells.size() >= ROOTS, "has too few cells");

    // Where the tree puts each square. A leaf has to say the same. Quarters come later in the list than what they belong to,
    // and belong to one square only, so that one gets to a leaf from everywhere.
    struct Square { int column, row, size; };
    int const side = CELL_COUNT_SIDE / ROOT_CELLS;
    std::vector<Square> squares(cells.size(), Square{ 0, 0, 0 });
    for (int i = 0; i < int(ROOTS); ++i)
        squares[i] = { i % side * ROOT_CELLS, i / side * ROOT_CELLS, ROOT_CELLS };
    for (size_t i = 0; i < cells.size(); ++i)
    {
        Square const square = squares[i];
        FileLeaf const& leaf = cells[i].leaf;
        if (leaf.type)
        {
            Demand(Has(contacts.size(), leaf.stepsFrom, leaf.stepCount), "has a cell without its contacts");
            Demand(square.size && leaf.westCell == square.column && leaf.eastCell == square.column + square.size - 1 &&
                leaf.northCell == square.row && leaf.southCell == square.row + square.size - 1, "has a cell in the wrong place");
            continue;
        }
        int const half = square.size / 2;
        Square const quarters[4] = { { square.column, square.row, half }, { square.column + half, square.row, half },
            { square.column + half, square.row + half, half }, { square.column, square.row + half, half } };
        for (int j = 0; j < 4; ++j)
        {
            uint32 const next = cells[i].quarters[j];
            Demand(half && next > i && next < cells.size() && !squares[next].size, "has cells in disorder");
            squares[next] = quarters[j];
        }
    }
}

// Which cells of a tile are on a cliff. That takes four heights to find out, and is asked up to six times for a cell while
// its square is split: each is looked at once, when it is asked for first.
class Cliffs
{
    public:
        Cliffs(TerrainSource const& terrain, int x, int y) : m_terrain(terrain), m_x(x), m_y(y) {}

        // column and row are the tile's
        bool Has(int column, int row)
        {
            if (m_cells.empty())
                m_cells.resize(CELL_COUNT_SIDE * CELL_COUNT_SIDE, UNKNOWN);
            uint8& cell = m_cells[row * CELL_COUNT_SIDE + column];
            if (cell == UNKNOWN)
            {
                if (IsGentle(column, row))
                {
                    int const left = column - column % GROUND_CELLS, top = row - row % GROUND_CELLS;
                    for (int i = top; i < top + GROUND_CELLS; ++i)
                        std::fill_n(&m_cells[i * CELL_COUNT_SIDE + left], GROUND_CELLS, uint8(NONE));
                }
                else
                    cell = IsCliff(m_x * CELL_COUNT_SIDE + column, m_y * CELL_COUNT_SIDE + row) ? CLIFF : NONE;
            }
            return cell == CLIFF;
        }

    private:
        enum : uint8 { UNKNOWN, NONE, CLIFF };
        static int const GROUND_CELLS = 4;                  // on the side of a square of the grid's heights

        // Whether the square of the ground that a cell is in has no cliff at all. Near the limit it is not said, as the
        // slope that is measured for a cell is not exact.
        bool IsGentle(int column, int row) const
        {
            float const x = HALF_WORLD - (m_y * CELL_COUNT_SIDE + row + 0.5f) * CELL_SIZE, y = HALF_WORLD - (m_x * CELL_COUNT_SIDE + column + 0.5f) * CELL_SIZE;
            return m_terrain.GetSteepest(x, y) < 0.97f * MAX_CLIMB;
        }

        bool IsCliff(int column, int row) const
        {
            float const px = HALF_WORLD - (row + 0.5f) * CELL_SIZE, py = HALF_WORLD - (column + 0.5f) * CELL_SIZE, reach = 0.4f * CELL_SIZE;
            float const riseX = (m_terrain.GetHeight(px + reach, py) - m_terrain.GetHeight(px - reach, py)) / (2 * reach);
            float const riseY = (m_terrain.GetHeight(px, py + reach) - m_terrain.GetHeight(px, py - reach)) / (2 * reach);
            return riseX * riseX + riseY * riseY > MAX_CLIMB * MAX_CLIMB;
        }

        TerrainSource const& m_terrain;
        int const m_x, m_y;
        std::vector<uint8> m_cells;
};

// Splits the squares that lava, slime or a cliff is a part of, down to one cell. These are then neither walked into nor
// walked around by far.
static void SplitMixed(TerrainSource const& terrain, Cliffs& cliffs, FileData& file, int x, int y)
{
    // The liquid's kind is the chunk's: most chunks need no look at their cells.
    bool hasBurningAt[ROOTS] = {};
    if (terrain.HasBurning())
        for (uint32 i = 0; i < ROOTS; ++i)
            hasBurningAt[i] = terrain.HasBurningAt(HALF_WORLD - (y * CELL_COUNT_SIDE + (i / (CELL_COUNT_SIDE / ROOT_CELLS) + 0.5f) * ROOT_CELLS) * CELL_SIZE,
                HALF_WORLD - (x * CELL_COUNT_SIDE + (i % (CELL_COUNT_SIDE / ROOT_CELLS) + 0.5f) * ROOT_CELLS) * CELL_SIZE);
    auto isBurning = [&](int column, int row)
    {
        Vector3 position(HALF_WORLD - (y * CELL_COUNT_SIDE + row + 0.5f) * CELL_SIZE, HALF_WORLD - (x * CELL_COUNT_SIDE + column + 0.5f) * CELL_SIZE, 0.0f);
        position.z = terrain.GetHeight(position.x, position.y) + 0.1f;
        return (terrain.GetLiquid(position, false) & (NAV_MAGMA | NAV_SLIME)) != 0;
    };

    // The new squares come at the end, and are looked at again when their turn comes.
    for (size_t i = 0; i < file.cells.size(); ++i)
    {
        FileLeaf const leaf = file.cells[i].leaf;
        int const size = leaf.eastCell - leaf.westCell + 1;
        bool const hasBurning = leaf.type && hasBurningAt[leaf.northCell / ROOT_CELLS * (CELL_COUNT_SIDE / ROOT_CELLS) + leaf.westCell / ROOT_CELLS];
        if ((leaf.type != GROUND_TOO_STEEP && (leaf.type != GROUND_OPEN || !hasBurning)) || size < 2 || size % 2 || leaf.southCell - leaf.northCell + 1 != size)
            continue;

        // Mixed is what has a cell unlike its first one.
        auto isMixed = [&](auto&& test)
        {
            bool const first = test(leaf.westCell, leaf.northCell);
            for (int row = leaf.northCell; row <= leaf.southCell; ++row)
                for (int column = leaf.westCell; column <= leaf.eastCell; ++column)
                    if (test(column, row) != first)
                        return true;
            return false;
        };
        if (file.contacts.size() + leaf.stepCount > 0xFFFF ||
            (!(leaf.type == GROUND_TOO_STEEP && isMixed([&](int column, int row) { return cliffs.Has(column, row); })) && !(hasBurning && isMixed(isBurning))))
            continue;

        FileCell parent;
        for (int child = 0; child < 4; ++child)
        {
            FileCell cell;
            cell.leaf = leaf;
            cell.leaf.westCell = uint16(leaf.westCell + (child == 1 || child == 2 ? size / 2 : 0));
            cell.leaf.northCell = uint16(leaf.northCell + (child >= 2 ? size / 2 : 0));
            cell.leaf.eastCell = uint16(cell.leaf.westCell + size / 2 - 1);
            cell.leaf.southCell = uint16(cell.leaf.northCell + size / 2 - 1);
            cell.leaf.stepsFrom = uint16(file.contacts.size());
            cell.leaf.stepCount = 0;
            for (uint32 j = 0; j < leaf.stepCount; ++j)
            {
                FileStep const contact = file.contacts[leaf.stepsFrom + j];
                float const column = contact.position[0] * CELLS_PER_YARD - x * CELL_COUNT_SIDE, row = contact.position[2] * CELLS_PER_YARD - y * CELL_COUNT_SIDE;
                bool const isRight = column >= leaf.westCell + size / 2, isLow = row >= leaf.northCell + size / 2;
                if (isRight == (child == 1 || child == 2) && isLow == (child >= 2))
                {
                    file.contacts.push_back(contact);
                    ++cell.leaf.stepCount;
                }
            }
            parent.quarters[child] = uint32(file.cells.size());
            file.cells.push_back(cell);
        }
        file.cells[i] = parent;
    }
}

// Whether one can stand everywhere in a square of water
static bool IsWadeable(TerrainSource const& terrain, FileLeaf const& leaf, int x, int y)
{
    float const surface = leaf.liquidLevel * 0.25f;
    for (int row = leaf.northCell; row <= leaf.southCell; ++row)
        for (int column = leaf.westCell; column <= leaf.eastCell; ++column)
            if (surface - terrain.GetHeight(HALF_WORLD - (y * CELL_COUNT_SIDE + row + 0.5f) * CELL_SIZE, HALF_WORLD - (x * CELL_COUNT_SIDE + column + 0.5f) * CELL_SIZE) > MAX_WADE)
                return false;
    return true;
}

// In steep places, and everywhere when the maps are another client's, a floor can be far over or under the ground that the
// file joins it to. Water is left out: one swims up and down in it.
static void DropLooseContacts(Tile& tile)
{
    if (!tile.terrain)
        return;
    for (Contact& contact : tile.contacts)
    {
        if (contact.surface == 0xFFFF || contact.cell == NO_CELL || tile.cells[contact.cell].leaf.IsLiquid())
            continue;
        float const ground = tile.terrain->GetHeight(contact.position.x, contact.position.y);
        float const floor = tile.GetSurfaceHeight(tile.surfaces[contact.surface], contact.position.x, contact.position.y);
        if (ground > NO_GROUND && std::fabs(ground - floor) > CONTACT_GAP)
            contact.surface = 0xFFFF;
    }
}

// The contacts of each cell and of each surface
static void SortContacts(Tile& tile)
{
    tile.contacts.erase(std::remove_if(tile.contacts.begin(), tile.contacts.end(), [&](Contact const& contact)
    {
        return contact.surface == 0xFFFF || contact.cell == NO_CELL || !tile.cells[contact.cell].leaf.flags;
    }), tile.contacts.end());

    std::vector<uint32> firstOfSurface(tile.surfaces.size() + 1, 0);
    std::vector<uint32> firstOfCell(tile.cells.size() + 1, 0);
    for (Contact const& contact : tile.contacts)
    {
        ++firstOfSurface[contact.surface + 1];
        ++firstOfCell[contact.cell + 1];
    }
    for (size_t i = 0; i < tile.surfaces.size(); ++i)
    {
        tile.surfaces[i].stepCount = uint16(std::min<uint32>(0xFFFF, firstOfSurface[i + 1]));
        firstOfSurface[i + 1] += firstOfSurface[i];
        tile.surfaces[i].stepsFrom = firstOfSurface[i];
    }
    for (size_t i = 0; i < tile.cells.size(); ++i)
    {
        if (tile.cells[i].IsLeaf())
        {
            tile.cells[i].leaf.firstContact = uint16(firstOfCell[i]);
            tile.cells[i].leaf.contactCount = uint8(firstOfCell[i + 1]);    // no more than the file's stepCount
        }
        firstOfCell[i + 1] += firstOfCell[i];
    }

    tile.surfaceContacts.resize(tile.contacts.size());
    tile.cellContacts.resize(tile.contacts.size());
    for (size_t i = 0; i < tile.contacts.size(); ++i)
    {
        tile.surfaceContacts[firstOfSurface[tile.contacts[i].surface]++] = uint32(i);
        tile.cellContacts[firstOfCell[tile.contacts[i].cell]++] = uint32(i);
    }
}

// What lies west, east, north and south of a square: one of the same size, divided or not, or a larger leaf. NO_CELL is
// the tile's border.
struct Beside
{
    uint32 squares[4];
};

// Goes down the tree once. To look for each square from the top takes several times as long.
static std::vector<Beside> FindBeside(std::vector<FileCell> const& cells)
{
    std::vector<Beside> beside(cells.size());
    if (cells.empty())
        return beside;

    uint32 const side = CELL_COUNT_SIDE / ROOT_CELLS;
    for (uint32 i = 0; i < ROOTS; ++i)
        beside[i] = { { i % side ? i - 1 : NO_CELL, (i + 1) % side ? i + 1 : NO_CELL, i >= side ? i - side : NO_CELL, i + side < ROOTS ? i + side : NO_CELL } };

    for (size_t i = 0; i < cells.size(); ++i)
    {
        if (cells[i].leaf.type)
            continue;
        uint32 const* quarters = cells[i].quarters;
        auto within = [&](int direction, int child)
        {
            uint32 const square = beside[i].squares[direction];
            return square == NO_CELL || cells[square].leaf.type ? square : cells[square].quarters[child];
        };
        beside[quarters[0]] = { { within(0, 1), quarters[1], within(2, 3), quarters[3] } };
        beside[quarters[1]] = { { quarters[0], within(1, 0), within(2, 2), quarters[2] } };
        beside[quarters[2]] = { { quarters[3], within(1, 3), quarters[1], within(3, 1) } };
        beside[quarters[3]] = { { within(0, 2), quarters[2], quarters[0], within(3, 0) } };
    }
    return beside;
}

// Adds the usable leaves of a square that lie at the side it is reached from, in the order of their rows or columns.
static void AddFacing(std::vector<FileCell> const& cells, std::vector<uint8> const& flags, uint32 square, int side, std::vector<uint32>& neighbors)
{
    if (cells[square].leaf.type)
    {
        if (flags[square])
            neighbors.push_back(square);
        return;
    }
    static uint8 const FACING[4][2] = { { 1, 2 }, { 0, 3 }, { 3, 2 }, { 0, 1 } };
    AddFacing(cells, flags, cells[square].quarters[FACING[side][0]], side, neighbors);
    AddFacing(cells, flags, cells[square].quarters[FACING[side][1]], side, neighbors);
}

// The squares as they are searched. flags: NavTerrain, of each
static void MakeCells(Tile& tile, std::vector<FileCell> const& cells, std::vector<uint8> const& flags)
{
    std::vector<Beside> const beside = FindBeside(cells);
    std::vector<uint32> neighbors;
    neighbors.reserve(cells.size() * 4);
    tile.cells.resize(cells.size());
    for (size_t i = 0; i < cells.size(); ++i)
    {
        Cell& cell = tile.cells[i];
        FileLeaf const& from = cells[i].leaf;
        if (!from.type)
        {
            std::copy(cells[i].quarters, cells[i].quarters + 4, cell.quarters);
            continue;
        }

        cell.leaf.westCell = from.westCell;
        cell.leaf.northCell = from.northCell;
        cell.leaf.shape = uint8((from.eastCell - from.westCell + 1) | (from.type & GROUND_WET ? Cell::IN_LIQUID : 0));
        cell.leaf.flags = flags[i];
        cell.leaf.liquidLevel = from.liquidLevel;
        cell.leaf.firstContact = 0;
        cell.leaf.contactCount = 0;
        cell.leaf.firstNeighbor = uint32(neighbors.size());
        for (int side = 0; side < 4 && flags[i]; ++side)
            if (beside[i].squares[side] != NO_CELL)
                AddFacing(cells, flags, beside[i].squares[side], side, neighbors);
        cell.leaf.neighborCount = uint8(neighbors.size() - cell.leaf.firstNeighbor);
    }

    if (cells.size() <= 0x10000)
        tile.neighbors.assign(neighbors.begin(), neighbors.end());
    else
        tile.wideNeighbors.assign(neighbors.begin(), neighbors.end());
}

// The place on the map's grid of cells that a square begins and ends at
struct CellRange
{
    int west, north, east, south;

    template <class Leaf>
    CellRange(Tile const& tile, Leaf const& leaf) :
        west(tile.x * CELL_COUNT_SIDE + leaf.westCell), north(tile.y * CELL_COUNT_SIDE + leaf.northCell),
        east(tile.x * CELL_COUNT_SIDE + leaf.GetEastCell()), south(tile.y * CELL_COUNT_SIDE + leaf.GetSouthCell()) {}
};

// Where one crosses from a square to one beside it. Columns grow as the world's y falls, rows as its x does. Without
// heights: these are asked for where it is crossed.
static void GetSidePortal(CellRange const& here, CellRange const& other, Vector3& left, Vector3& right)
{
    // Out to +y (0) the left hand is at low x, to -y (1) at high x, to +x (2) at high y, to -x (3) at low y.
    int const side = other.east < here.west ? 0 : other.west > here.east ? 1 : other.south < here.north ? 2 : 3;
    bool const isAlongRows = side < 2;
    int const low = isAlongRows ? std::max(here.north, other.north) : std::max(here.west, other.west);
    int const high = isAlongRows ? std::min(here.south, other.south) : std::min(here.east, other.east);
    float const lowSide = HALF_WORLD - (high + 1) * CELL_SIZE, highSide = HALF_WORLD - low * CELL_SIZE;
    float const across = HALF_WORLD - (side == 0 ? here.west : side == 1 ? here.east + 1 : side == 2 ? here.north : here.south + 1) * CELL_SIZE;
    if (isAlongRows)
    {
        left = Vector3(side == 0 ? lowSide : highSide, across, 0.0f);
        right = Vector3(side == 0 ? highSide : lowSide, across, 0.0f);
        return;
    }
    left = Vector3(across, side == 2 ? highSide : lowSide, 0.0f);
    right = Vector3(across, side == 2 ? lowSide : highSide, 0.0f);
}

// Asks for heights in one square, or on one surface
class Ground
{
    public:
        Ground(Tile const& tile, NodeRef node) : m_tile(tile), m_surface(nullptr), m_level(0.0f), m_isLevel(true)
        {
            if (!IsCell(node))
            {
                m_surface = &tile.surfaces[GetIndex(node)];
                return;
            }
            auto const& leaf = tile.cells[GetIndex(node)].leaf;
            if (leaf.IsLiquid())
                m_level = leaf.liquidLevel * 0.25f;
            else if (tile.terrain)
            {
                // Never on the square's border: that can be the next tile's already, or a hole's, where the grid has no height.
                float const margin = 0.02f;
                m_isLevel = false;
                m_lowX = HALF_WORLD - (tile.y * CELL_COUNT_SIDE + leaf.GetSouthCell() + 1) * CELL_SIZE + margin;
                m_highX = HALF_WORLD - (tile.y * CELL_COUNT_SIDE + leaf.northCell) * CELL_SIZE - margin;
                m_lowY = HALF_WORLD - (tile.x * CELL_COUNT_SIDE + leaf.GetEastCell() + 1) * CELL_SIZE + margin;
                m_highY = HALF_WORLD - (tile.x * CELL_COUNT_SIDE + leaf.westCell) * CELL_SIZE - margin;
            }
        }

        float GetHeight(float x, float y) const
        {
            if (m_surface)
                return m_tile.GetSurfaceHeight(*m_surface, x, y);
            if (m_isLevel)
                return m_level;
            return m_tile.terrain->GetHeight(std::min(m_highX, std::max(m_lowX, x)), std::min(m_highY, std::max(m_lowY, y)));
        }

    private:
        Tile const& m_tile;
        Surface const* m_surface;
        float m_level;
        bool m_isLevel;
        float m_lowX, m_highX, m_lowY, m_highY;
};

// ---- Regions

static uint32 FindRoot(std::vector<uint32>& parents, uint32 node)
{
    while (parents[node] != node)
        node = parents[node] = parents[parents[node]];
    return node;
}

// Puts the tile's nodes into regions, and finds where these touch.
static void MakeRegions(Tile& tile)
{
    // Surfaces first, then cells. Joined are those of the same flags that touch and are in the same part of the tile.
    uint32 const surfaceCount = uint32(tile.surfaces.size()), count = surfaceCount + uint32(tile.cells.size());
    std::vector<uint32> parents(count);
    std::vector<uint64> parts(count, 0);
    for (uint32 i = 0; i < count; ++i)
        parents[i] = i;
    auto getCellFlags = [&](uint32 cell) { return tile.cells[cell].IsLeaf() ? tile.cells[cell].leaf.flags : uint8(0); };
    auto getFlags = [&](uint32 node)
    {
        return uint32(node < surfaceCount ? tile.surfaces[node].flags : getCellFlags(node - surfaceCount)) & ~uint32(NAV_STEEP_SLOPES);
    };
    for (uint32 i = 0; i < surfaceCount; ++i)
    {
        Surface const& surface = tile.surfaces[i];
        uint64 const column = uint64((surface.low[0] + surface.high[0]) * 0.5f / REGION_SIZE + 4096.0f);
        uint64 const row = uint64((surface.low[1] + surface.high[1]) * 0.5f / REGION_SIZE + 4096.0f);
        uint64 const storey = uint64((surface.bottom + surface.top) * 0.5f / REGION_HEIGHT + 8192.0f);
        parts[i] = getFlags(i) << 1 | (column & 0xFFFF) << 9 | (row & 0xFFFF) << 25 | (storey & 0xFFFF) << 41;
    }
    for (uint32 i = surfaceCount; i < count; ++i)
    {
        auto const& leaf = tile.cells[i - surfaceCount].leaf;
        if (getCellFlags(i - surfaceCount))
            parts[i] = 1 | getFlags(i) << 1 | uint64(leaf.westCell / REGION_CELLS) << 9 | uint64(leaf.northCell / REGION_CELLS) << 25;
    }

    // Calls function(from, to, left, right) for each way from a node to another of this tile
    auto forLinks = [&](auto&& function)
    {
        for (uint32 i = 0; i < surfaceCount; ++i)
            for (uint32 j = tile.surfaces[i].linksFrom; j < tile.surfaces[i].linksFrom + tile.surfaces[i].linksHere; ++j)
                if (tile.links[j].tile < 0 && tile.links[j].surface < surfaceCount)
                    function(i, tile.links[j].surface, [&](Vector3& left, Vector3& right) { left = tile.links[j].left; right = tile.links[j].right; });
        for (Contact const& contact : tile.contacts)
        {
            auto const getEnds = [&](Vector3& left, Vector3& right) { left = right = contact.position; };
            function(contact.surface, surfaceCount + contact.cell, getEnds);
            function(surfaceCount + contact.cell, contact.surface, getEnds);
        }
        for (uint32 i = surfaceCount; i < count; ++i)
            for (uint32 j = 0; getCellFlags(i - surfaceCount) && j < tile.cells[i - surfaceCount].leaf.neighborCount; ++j)
            {
                uint32 const beside = tile.GetNeighbor(tile.cells[i - surfaceCount].leaf.firstNeighbor + j);
                function(i, surfaceCount + beside, [&](Vector3& left, Vector3& right)
                {
                    GetSidePortal(CellRange(tile, tile.cells[i - surfaceCount].leaf), CellRange(tile, tile.cells[beside].leaf), left, right);
                });
            }
    };
    forLinks([&](uint32 from, uint32 to, auto const&)
    {
        if (from < to && parts[from] == parts[to])
            parents[FindRoot(parents, from)] = FindRoot(parents, to);
    });

    std::vector<uint32> numbers(count, 0xFFFFFFFF);
    auto isNode = [&](uint32 node) { return node < surfaceCount || getCellFlags(node - surfaceCount); };
    for (uint32 i = 0; i < count; ++i)
    {
        if (!isNode(i))
            continue;
        uint32& number = numbers[FindRoot(parents, i)];
        if (number == 0xFFFFFFFF)
        {
            number = uint32(tile.regions.size());
            tile.regions.push_back({ 0, 0, getFlags(i) });
        }
    }
    if (tile.regions.size() > 0xFFFF)
    {
        // More than there are in any known file: this tile's are not used.
        tile.regions.clear();
        return;
    }
    tile.surfaceRegions.resize(surfaceCount, 0);
    tile.cellRegions.resize(tile.cells.size(), 0);
    for (uint32 i = 0; i < count; ++i)
        if (isNode(i))
            (i < surfaceCount ? tile.surfaceRegions[i] : tile.cellRegions[i - surfaceCount]) = uint16(numbers[FindRoot(parents, i)]);
    auto getRegion = [&](uint32 node) { return uint32(node < surfaceCount ? tile.surfaceRegions[node] : tile.cellRegions[node - surfaceCount]); };

    // All ways between two regions become one, from end to end.
    struct Raw { uint64 key; uint32 from; bool hasHeight; Vector3 left, right; };
    std::vector<Raw> raws;
    forLinks([&](uint32 from, uint32 to, auto const& getEnds)
    {
        uint32 const a = getRegion(from), b = getRegion(to);
        if (a == b)
            return;
        Raw raw;
        raw.key = uint64(a) << 32 | b;
        raw.from = from;
        raw.hasHeight = from < surfaceCount || to < surfaceCount;
        getEnds(raw.left, raw.right);
        raws.push_back(raw);
    });
    std::stable_sort(raws.begin(), raws.end(), [](Raw const& a, Raw const& b) { return a.key < b.key; });

    std::vector<std::pair<uint32, RegionLink>> outward;     // to other tiles, each on its own
    for (uint32 i = 0; i < surfaceCount; ++i)
        for (uint32 j = tile.surfaces[i].linksFrom; j < tile.surfaces[i].linksFrom + tile.surfaces[i].linksHere; ++j)
            if (tile.links[j].tile >= 0)
                outward.push_back({ getRegion(i), { tile.links[j].left, tile.links[j].right, tile.links[j].surface, tile.links[j].tile } });
    std::stable_sort(outward.begin(), outward.end(), [](std::pair<uint32, RegionLink> const& a, std::pair<uint32, RegionLink> const& b) { return a.first < b.first; });

    std::vector<std::pair<uint32, uint32>> border;
    for (uint32 i = 0; i < tile.cells.size(); ++i)
    {
        auto const& leaf = tile.cells[i].leaf;
        if (getCellFlags(i) && (!leaf.westCell || !leaf.northCell || leaf.GetEastCell() == CELL_COUNT_SIDE - 1 || leaf.GetSouthCell() == CELL_COUNT_SIDE - 1))
            border.push_back({ tile.cellRegions[i], i });
    }
    std::sort(border.begin(), border.end());

    size_t nextRaw = 0, nextOutward = 0, nextBorder = 0;
    for (uint32 number = 0; number < tile.regions.size(); ++number)
    {
        tile.regions[number].linksFrom = uint32(tile.regionLinks.size());
        tile.regions[number].cellsFrom = uint32(tile.borderCells.size());
        while (nextRaw < raws.size() && raws[nextRaw].key >> 32 == number)
        {
            size_t last = nextRaw;
            float low[2] = { FLT_MAX, FLT_MAX }, high[2] = { -FLT_MAX, -FLT_MAX };
            for (; last < raws.size() && raws[last].key == raws[nextRaw].key; ++last)
                for (int axis = 0; axis < 2; ++axis)
                {
                    low[axis] = std::min(low[axis], std::min(raws[last].left[axis], raws[last].right[axis]));
                    high[axis] = std::max(high[axis], std::max(raws[last].left[axis], raws[last].right[axis]));
                }
            int const axis = high[0] - low[0] >= high[1] - low[1] ? 0 : 1;
            RegionLink link = { raws[nextRaw].left, raws[nextRaw].left, uint32(raws[nextRaw].key), -1 };
            Raw const* rawOfA = &raws[nextRaw];
            Raw const* rawOfB = rawOfA;
            for (; nextRaw < last; ++nextRaw)
                for (Vector3 const* point : { &raws[nextRaw].left, &raws[nextRaw].right })
                {
                    if ((*point)[axis] < link.a[axis])
                    {
                        link.a = *point;
                        rawOfA = &raws[nextRaw];
                    }
                    if ((*point)[axis] > link.b[axis])
                    {
                        link.b = *point;
                        rawOfB = &raws[nextRaw];
                    }
                }
            if (!rawOfA->hasHeight)
                link.a.z = Ground(tile, CELL_BIT | (rawOfA->from - surfaceCount)).GetHeight(link.a.x, link.a.y);
            if (!rawOfB->hasHeight)
                link.b.z = Ground(tile, CELL_BIT | (rawOfB->from - surfaceCount)).GetHeight(link.b.x, link.b.y);
            tile.regionLinks.push_back(link);
        }
        for (; nextOutward < outward.size() && outward[nextOutward].first == number; ++nextOutward)
            tile.regionLinks.push_back(outward[nextOutward].second);
        for (; nextBorder < border.size() && border[nextBorder].first == number; ++nextBorder)
            tile.borderCells.push_back(border[nextBorder].second);
    }
    tile.regions.push_back({ uint32(tile.regionLinks.size()), uint32(tile.borderCells.size()), 0 });
    tile.regions.shrink_to_fit();
    tile.regionLinks.shrink_to_fit();
    tile.borderCells.shrink_to_fit();
}

// Some floors that are one in the world are not linked in the file. Where two surfaces touch, or nearly do with a small step
// between, and a unit gets across, they are linked here. Often there is a reason not to: a wall on the edge.
static void LinkTouchingSurfaces(Tile& tile)
{
    static constexpr float BIN = 8.0f;
    static constexpr float LEAST_WIDTH = 0.5f;
    static constexpr float TOUCHING = 0.05f;
    static constexpr float LEVEL = 0.1f;
    static constexpr float MOST_APART = 0.7f;
    static constexpr float MOST_STEP = 1.1f;
    static constexpr int NEARBY = 4;                        // no steps between surfaces with so few links from one to the other
    static constexpr float SAMPLE_DISTANCE = 0.5f;
    static constexpr float STEP = 0.7f;                     // to each side of the edge

    struct Edge
    {
        uint32 surface;
        uint8 number;
        Vector3 from, to;
    };
    std::vector<Edge> edges;
    std::vector<std::pair<uint64, uint32>> bins;            // the squares that each edge goes through
    for (uint32 i = 0; i < tile.surfaces.size(); ++i)
    {
        Surface const& surface = tile.surfaces[i];
        for (uint32 j = 0; j < surface.cornersHere; ++j)
        {
            Edge const edge = { i, uint8(j), tile.vertices[surface.firstVertex + j], tile.vertices[surface.firstVertex + (j + 1) % surface.cornersHere] };
            if (Distance2D(edge.from, edge.to) < LEAST_WIDTH)
                continue;
            bool isLinked = false;                          // all of it
            for (uint32 k = surface.linksFrom; k < surface.linksFrom + surface.linksHere && !isLinked; ++k)
                isLinked = tile.links[k].edge == j && tile.links[k].right == edge.from && tile.links[k].left == edge.to;
            if (isLinked)
                continue;

            int low[2], high[2];
            for (int axis = 0; axis < 2; ++axis)
            {
                low[axis] = int(std::floor((std::min(edge.from[axis], edge.to[axis]) - MOST_APART) / BIN));
                high[axis] = int(std::floor((std::max(edge.from[axis], edge.to[axis]) + MOST_APART) / BIN));
            }
            for (int x = low[0]; x <= high[0]; ++x)
                for (int y = low[1]; y <= high[1]; ++y)
                    bins.push_back({ uint64(uint32(x)) << 32 | uint32(y), uint32(edges.size()) });
            edges.push_back(edge);
        }
    }
    std::sort(bins.begin(), bins.end());

    auto const areLinked = [&](uint32 from, uint32 to)
    {
        Surface const& surface = tile.surfaces[from];
        for (uint32 i = surface.linksFrom; i < surface.linksFrom + surface.linksHere; ++i)
            if (tile.links[i].tile < 0 && tile.links[i].surface == to)
                return true;
        return false;
    };

    std::vector<uint32> around;
    auto const areNear = [&](uint32 from, uint32 to)
    {
        around.assign(1, from);
        size_t done = 0;
        for (int i = 0; i < NEARBY; ++i)
            for (size_t const end = around.size(); done < end; ++done)
            {
                Surface const& surface = tile.surfaces[around[done]];
                for (uint32 j = surface.linksFrom; j < surface.linksFrom + surface.linksHere; ++j)
                {
                    Link const& link = tile.links[j];
                    if (link.tile >= 0 || link.surface >= tile.surfaces.size() || std::find(around.begin(), around.end(), link.surface) != around.end())
                        continue;
                    if (link.surface == to)
                        return true;
                    around.push_back(link.surface);
                }
            }
        return false;
    };

    std::vector<std::pair<uint32, Link>> missing;           // with the surface that it leads from
    std::set<std::pair<uint32, uint32>> tested;
    for (size_t first = 0, end; first < bins.size(); first = end)
    {
        for (end = first + 1; end < bins.size() && bins[end].first == bins[first].first;)
            ++end;
        for (size_t i = first; i < end; ++i)
        {
            for (size_t j = i + 1; j < end; ++j)
            {
                Edge const& a = edges[bins[i].second];
                Edge const& b = edges[bins[j].second];
                if (a.surface == b.surface)
                    continue;
                float const length = Distance2D(a.from, a.to);
                Vector3 const along((a.to.x - a.from.x) / length, (a.to.y - a.from.y) / length, 0.0f);
                // How far b is to the right, that is outside of a
                float const fromApart = -Cross2D(along, b.from - a.from), toApart = -Cross2D(along, b.to - a.from);
                if (std::min(fromApart, toApart) < -TOUCHING || std::max(fromApart, toApart) > MOST_APART)
                    continue;
                // Both are counterclockwise: beside each other they go opposite ways.
                float const bFrom = (b.from - a.from).dot(along), bTo = (b.to - a.from).dot(along);
                float const low = std::max(0.0f, bTo), high = std::min(length, bFrom);
                if (bFrom <= bTo || high - low < LEAST_WIDTH)
                    continue;
                auto const onA = [&](float at) { return a.from + (a.to - a.from) * (at / length); };
                auto const onB = [&](float at) { return b.from + (b.to - b.from) * ((bFrom - at) / (bFrom - bTo)); };
                float const step = std::max(std::fabs(onA(low).z - onB(low).z), std::fabs(onA(high).z - onB(high).z));
                if (step > MOST_STEP)
                    continue;
                bool const isTouching = step <= LEVEL && std::max(fromApart, toApart) <= TOUCHING;
                if (areLinked(a.surface, b.surface) || areLinked(b.surface, a.surface) ||
                    !tested.insert({ bins[i].second, bins[j].second }).second ||
                    (!isTouching && areNear(a.surface, b.surface)))
                    continue;

                // The widest part that a unit gets across
                Vector3 const side(along.y * STEP, -along.x * STEP, 0.0f);
                int const samples = std::max(1, int((high - low) / SAMPLE_DISTANCE));
                float const width = (high - low) / samples;
                int best = 0, bestEnd = 0;
                for (int k = 0, start = 0; k < samples; ++k)
                {
                    // Straight on, at an angle and along the edge
                    Vector3 const begin = onA(low + width * k), finish = onA(low + width * (k + 1));
                    Vector3 const begin2 = onB(low + width * k), finish2 = onB(low + width * (k + 1));
                    if (!tile.terrain->CanStep((begin + finish) * 0.5f - side, (begin2 + finish2) * 0.5f + side) ||
                        !tile.terrain->CanStep(begin - side, finish2 + side) || !tile.terrain->CanStep(finish - side, begin2 + side) ||
                        (isTouching && !tile.terrain->CanStep(begin, finish)))
                        start = k + 1;
                    else if (k + 1 - start > bestEnd - best)
                    {
                        best = start;
                        bestEnd = k + 1;
                    }
                }
                if (best == bestEnd)
                    continue;

                Link link;
                link.tile = -1;
                link.surface = decltype(link.surface)(b.surface);
                link.edge = a.number;
                link.right = onA(low + width * best);
                link.left = onA(low + width * bestEnd);
                missing.push_back({ a.surface, link });
                link.surface = decltype(link.surface)(a.surface);
                link.edge = b.number;
                link.right = onB(low + width * bestEnd);
                link.left = onB(low + width * best);
                missing.push_back({ b.surface, link });
            }
        }
    }
    if (missing.empty())
        return;

    std::stable_sort(missing.begin(), missing.end(), [](std::pair<uint32, Link> const& a, std::pair<uint32, Link> const& b) { return a.first < b.first; });
    std::vector<Link> links;
    links.reserve(tile.links.size() + missing.size());
    size_t next = 0;
    for (uint32 i = 0; i < tile.surfaces.size(); ++i)
    {
        Surface& surface = tile.surfaces[i];
        uint32 const from = uint32(links.size());
        links.insert(links.end(), tile.links.begin() + surface.linksFrom, tile.links.begin() + surface.linksFrom + surface.linksHere);
        for (; next < missing.size() && missing[next].first == i; ++next)
            links.push_back(missing[next].second);
        surface.linksFrom = from;
        surface.linksHere = uint16(links.size() - from);
    }
    tile.links.swap(links);
}

static Tile* MakeTile(FileData& file, int x, int y, bool isModel, std::unique_ptr<TerrainSource> terrain, Cliffs* cliffs)
{
    std::unique_ptr<Tile> tile(new Tile);
    tile->x = x;
    tile->y = y;
    tile->terrain = std::move(terrain);

    auto place = [isModel](float const* p)
    {
        return isModel ? Vector3(p[0], p[1], p[2]) : Vector3(HALF_WORLD - p[0], HALF_WORLD - p[1], p[2]);
    };

    float low[2] = { FLT_MAX, FLT_MAX }, high[2] = { -FLT_MAX, -FLT_MAX };
    tile->surfaces.reserve(file.surfaces.size());
    tile->vertices.reserve(file.indices.size());
    tile->links.reserve(file.links.size());

    for (FileSurface const& from : file.surfaces)
    {
        Surface surface;
        surface.normal = isModel ? Vector3(from.normal[0], from.normal[1], from.normal[2]) : Vector3(-from.normal[0], -from.normal[1], from.normal[2]);
        surface.cornersHere = from.cornersHere;
        surface.firstVertex = uint32(tile->vertices.size());
        surface.linksFrom = uint32(tile->links.size());
        surface.stepsFrom = 0;
        surface.stepCount = 0;
        surface.low[0] = surface.low[1] = surface.bottom = FLT_MAX;
        surface.high[0] = surface.high[1] = surface.top = -FLT_MAX;

        Vector3 middle(0.0f, 0.0f, 0.0f);
        for (uint32 i = 0; i < from.cornersHere; ++i)
        {
            Vector3 const vertex = place(&file.vertices[file.indices[from.cornersFrom + i] * 3]);
            tile->vertices.push_back(vertex);
            middle += vertex / float(from.cornersHere);
            for (int axis = 0; axis < 2; ++axis)
            {
                surface.low[axis] = std::min(surface.low[axis], vertex[axis]);
                surface.high[axis] = std::max(surface.high[axis], vertex[axis]);
            }
            surface.bottom = std::min(surface.bottom, vertex.z);
            surface.top = std::max(surface.top, vertex.z);
        }
        // Through the middle, where the world's large numbers cost the least
        surface.distance = -(surface.normal.x * middle.x + surface.normal.y * middle.y + surface.normal.z * middle.z);

        float area = 0.0f;
        for (uint32 i = 1; i + 1 < from.cornersHere; ++i)
            area += Cross2D(tile->vertices[surface.firstVertex], tile->vertices[surface.firstVertex + i], tile->vertices[surface.firstVertex + i + 1]);
        bool const isReversed = area < 0.0f;
        if (isReversed)
            std::reverse(tile->vertices.begin() + surface.firstVertex, tile->vertices.end());

        surface.flags = NAV_GROUND;
        if (from.flags & FLOOR_IS_SUBMERGED)
        {
            surface.flags = tile->terrain ? uint8(tile->terrain->GetLiquid(middle + Vector3(0.0f, 0.0f, 0.5f), true)) : 0;
            if (!surface.flags)
                surface.flags = NAV_WATER;
        }

        for (uint32 i = 0; i < from.linksHere; ++i)
        {
            FileLink const& source = file.links[from.linksFrom + i];
            if (source.edge >= from.cornersHere)
                continue;

            Link link;
            link.surface = source.surface;
            link.edge = isReversed ? uint8((2 * from.cornersHere - 2 - source.edge) % from.cornersHere) : source.edge;
            link.tile = source.tile == SAME_FILE ? -1 : int32(source.tile & 0xFFFF);
            if (link.tile == (y << 8 | x))
                link.tile = -1;

            // Who leaves a counterclockwise outline has the edge's end on the left.
            Vector3 const& a = tile->vertices[surface.firstVertex + link.edge];
            Vector3 const& b = tile->vertices[surface.firstVertex + (link.edge + 1) % from.cornersHere];
            link.right = a;
            link.left = b;

            uint32 const first = source.portal & 0xFFFFFF, count = source.portal >> 24;
            if (first != WHOLE_EDGE && count)
            {
                Vector3 const direction = b - a;
                float lowest = FLT_MAX, highest = -FLT_MAX;
                for (uint32 j = 0; j < count; ++j)
                {
                    Vector3 corner = place(&file.portalVertices[file.portalIndices[first + j] * 3]);
                    float const along = (corner.x - a.x) * direction.x + (corner.y - a.y) * direction.y;
                    corner.z = tile->GetSurfaceHeight(surface, corner.x, corner.y);
                    if (along < lowest)
                    {
                        lowest = along;
                        link.right = corner;
                    }
                    if (along > highest)
                    {
                        highest = along;
                        link.left = corner;
                    }
                }
            }
            tile->links.push_back(link);
        }
        surface.linksHere = uint16(tile->links.size() - surface.linksFrom);

        for (int axis = 0; axis < 2; ++axis)
        {
            low[axis] = std::min(low[axis], surface.low[axis]);
            high[axis] = std::max(high[axis], surface.high[axis]);
        }
        tile->surfaces.push_back(surface);
    }

    if (tile->terrain)
        LinkTouchingSurfaces(*tile);

    // A floor that is only in part within the lava's or slime's outline does not count as under it in the file. All of them
    // hang together with one that does.
    std::vector<uint32> burning;
    for (uint32 i = 0; tile->terrain && i < tile->surfaces.size(); ++i)
        if (tile->surfaces[i].flags & (NAV_MAGMA | NAV_SLIME))
            burning.push_back(i);
    std::vector<bool> isTested(burning.empty() ? 0 : tile->surfaces.size(), false);
    while (!burning.empty())
    {
        Surface const& from = tile->surfaces[burning.back()];
        burning.pop_back();
        for (uint32 i = from.linksFrom; i < from.linksFrom + from.linksHere; ++i)
        {
            Link const& link = tile->links[i];
            if (link.tile >= 0 || link.surface >= tile->surfaces.size() || isTested[link.surface])
                continue;
            isTested[link.surface] = true;
            Surface& to = tile->surfaces[link.surface];
            if (!(to.flags & NAV_GROUND))
                continue;

            Vector3 middle(0.0f, 0.0f, 0.1f);
            for (uint32 j = 0; j < to.cornersHere; ++j)
                middle += tile->vertices[to.firstVertex + j] / float(to.cornersHere);
            uint32 const liquid = tile->terrain->GetLiquid(middle, true) & (NAV_MAGMA | NAV_SLIME);
            if (!liquid)
                continue;
            to.flags = uint8(liquid);
            burning.push_back(link.surface);
        }
    }

    // The ground
    std::vector<uint8> cellFlags(file.cells.size(), 0);
    tile->contacts.resize(file.contacts.size());
    for (size_t i = 0; i < file.contacts.size(); ++i)
    {
        FileStep const& from = file.contacts[i];
        tile->contacts[i].position = Vector3(HALF_WORLD - from.position[2], HALF_WORLD - from.position[0], from.position[1]);
        tile->contacts[i].cell = NO_CELL;                   // one that no square has is not used
        // Another tile's: there is none in the known files.
        tile->contacts[i].surface = from.tile == (y << 8 | x) && from.surface < tile->surfaces.size() ? from.surface : 0xFFFF;
    }

    for (size_t i = 0; i < file.cells.size(); ++i)
    {
        FileLeaf const& leaf = file.cells[i].leaf;
        if (!leaf.type)
            continue;

        Vector3 middle(HALF_WORLD - (y * CELL_COUNT_SIDE + (leaf.northCell + leaf.southCell + 1) * 0.5f) * CELL_SIZE,
            HALF_WORLD - (x * CELL_COUNT_SIDE + (leaf.westCell + leaf.eastCell + 1) * 0.5f) * CELL_SIZE, 0.0f);

        if (leaf.type & GROUND_WET)
        {
            // Lava and slime are liquid like water in the file.
            middle.z = leaf.liquidLevel * 0.25f - 1.0f;
            uint32 const liquid = tile->terrain ? tile->terrain->GetLiquid(middle, false) : 0;
            cellFlags[i] = uint8(liquid ? liquid : uint32(NAV_WATER));
            if (!(liquid & (NAV_MAGMA | NAV_SLIME)) && tile->terrain && IsWadeable(*tile->terrain, leaf, x, y))
            {
                // From here on it is ground that is wet.
                cellFlags[i] = NAV_GROUND | NAV_WATER;
                file.cells[i].leaf.type = GROUND_OPEN;
            }
        }
        else if (leaf.type == GROUND_OPEN || leaf.type == GROUND_TOO_STEEP)
        {
            uint32 liquid = 0;
            if (tile->terrain)
            {
                middle.z = tile->terrain->GetHeight(middle.x, middle.y) + 0.1f;
                liquid = tile->terrain->GetLiquid(middle, false);
            }
            // Shallow water is for those that walk and those that only swim, what burns for neither.
            uint32 flags = liquid & (NAV_MAGMA | NAV_SLIME) ? liquid : NAV_GROUND | liquid;
            if (leaf.type == GROUND_TOO_STEEP)
                flags = cliffs && cliffs->Has(leaf.westCell, leaf.northCell) ? 0 : flags | NAV_STEEP_SLOPES;
            cellFlags[i] = uint8(flags);
        }

        for (uint32 j = 0; j < leaf.stepCount; ++j)
            tile->contacts[leaf.stepsFrom + j].cell = uint32(i);
    }

    MakeCells(*tile, file.cells, cellFlags);

    // The surfaces by place: counted first, then filled in
    if (!tile->surfaces.empty())
    {
        for (int axis = 0; axis < 2; ++axis)
        {
            tile->low[axis] = low[axis];
            tile->bucketSize[axis] = std::max(0.01f, (high[axis] - low[axis]) / BUCKETS);
        }
        tile->bucketStarts.assign(BUCKETS * BUCKETS + 1, 0);
        auto forBuckets = [&](Surface const& surface, auto&& function)
        {
            for (int row = tile->GetBucket(surface.low[1], 1); row <= tile->GetBucket(surface.high[1], 1); ++row)
                for (int column = tile->GetBucket(surface.low[0], 0); column <= tile->GetBucket(surface.high[0], 0); ++column)
                    function(row * BUCKETS + column);
        };
        for (Surface const& surface : tile->surfaces)
            forBuckets(surface, [&](int bucket) { ++tile->bucketStarts[bucket + 1]; });
        for (int i = 0; i < BUCKETS * BUCKETS; ++i)
            tile->bucketStarts[i + 1] += tile->bucketStarts[i];
        tile->buckets.resize(tile->bucketStarts.back());
        std::vector<uint32> next(tile->bucketStarts.begin(), tile->bucketStarts.end() - 1);
        for (size_t i = 0; i < tile->surfaces.size(); ++i)
            forBuckets(tile->surfaces[i], [&](int bucket) { tile->buckets[next[bucket]++] = uint16(i); });
    }

    DropLooseContacts(*tile);
    SortContacts(*tile);
    MakeRegions(*tile);
    return tile.release();
}

// ---- Threads

std::shared_lock<nonstd::shared_mutex> ReadLock::Share()
{
    static std::atomic<uint32> threads(0);
    static thread_local uint32 const part = threads++ % PARTS;

    if (m_isWanted.load(std::memory_order_relaxed))
        std::lock_guard<std::mutex> const turn(m_turn);
    return std::shared_lock<nonstd::shared_mutex>(m_parts[part].mutex);
}

ReadLock::Alone::Alone(ReadLock& lock) : m_lock(lock)
{
    m_lock.m_turn.lock();
    m_lock.m_isWanted.store(true, std::memory_order_relaxed);
    for (Part& part : m_lock.m_parts)
        part.mutex.lock();
}

ReadLock::Alone::~Alone()
{
    for (Part& part : m_lock.m_parts)
        part.mutex.unlock();
    m_lock.m_isWanted.store(false, std::memory_order_relaxed);
    m_lock.m_turn.unlock();
}

// ---- The graph's tiles

Graph::Graph() : m_tileCount(0), m_model(nullptr)
{
    for (auto& row : m_grid)
        for (auto& tile : row)
            tile.store(nullptr, std::memory_order_relaxed);
}

Graph::~Graph()
{
    for (auto& row : m_grid)
        for (auto& tile : row)
            delete tile.load(std::memory_order_relaxed);
    delete m_model;
}

bool Graph::AddTile(int x, int y, std::vector<uint8> const& data, std::unique_ptr<TerrainSource> terrain, std::string& error)
{
    FileData file;
    if (x < 0 || x >= TILES || y < 0 || y >= TILES || m_grid[y][x].load())
    {
        error = "is loaded already, or no tile of a map";
        return false;
    }
    if (!file.Read(data, VERSION_TILE, error))
        return false;
    std::unique_ptr<Cliffs> cliffs;
    if (terrain)
    {
        cliffs.reset(new Cliffs(*terrain, x, y));
        SplitMixed(*terrain, *cliffs, file, x, y);
    }
    std::unique_ptr<Tile> tile(MakeTile(file, x, y, false, std::move(terrain), cliffs.get()));
    Tile* none = nullptr;
    if (!m_grid[y][x].compare_exchange_strong(none, tile.get(), std::memory_order_release, std::memory_order_relaxed))
    {
        error = "was loaded twice at once";
        return false;
    }
    tile.release();
    ++m_tileCount;
    return true;
}

bool Graph::SetModel(std::vector<uint8> const& data, std::string& error)
{
    FileData file;
    if (!file.Read(data, VERSION_MODEL, error))
        return false;
    file.cells.clear();
    file.contacts.clear();
    delete m_model;
    m_model = MakeTile(file, 0, 0, true, nullptr, nullptr);
    return true;
}

bool Graph::RemoveTile(int x, int y)
{
    if (x < 0 || x >= TILES || y < 0 || y >= TILES)
        return false;
    std::unique_ptr<Tile> tile;                             // freed after the searches may go on
    {
        ReadLock::Alone const guard(m_lock);
        tile.reset(m_grid[y][x].exchange(nullptr));
    }
    if (!tile)
        return false;
    --m_tileCount;
    return true;
}

void Graph::RemoveAllTiles()
{
    for (int y = 0; y < TILES; ++y)
        for (int x = 0; x < TILES; ++x)
            if (HasTile(x, y))                              // most are not there, and need no lock
                RemoveTile(x, y);
}

Tile const* Graph::GetTile(int x, int y) const
{
    if (m_model)
        return x || y ? nullptr : m_model;
    return x >= 0 && x < TILES && y >= 0 && y < TILES ? m_grid[y][x].load(std::memory_order_acquire) : nullptr;
}

Tile const* Graph::GetTile(NodeRef node) const
{
    if (!(node >> 32))
        return nullptr;
    int const index = int(node >> 32) - 1;
    return GetTile(index % TILES, index / TILES);
}

void Graph::GetTileAt(float x, float y, int& tileX, int& tileY)
{
    tileX = int(std::floor((HALF_WORLD - y) / TILE_SIZE));
    tileY = int(std::floor((HALF_WORLD - x) / TILE_SIZE));
}

bool Graph::HasTile(int x, int y) const { return GetTile(x, y) != nullptr; }

bool Graph::HasTileAt(float x, float y) const
{
    int tileX, tileY;
    GetTileAt(x, y, tileX, tileY);
    return m_model || HasTile(tileX, tileY);
}

GraphStats Graph::GetStats() const
{
    auto const guard = LockForSearch();
    GraphStats stats;
    for (int i = 0; i < TILES * TILES; ++i)
    {
        Tile const* tile = GetTile(i % TILES, i / TILES);
        if (!tile)
            continue;
        ++stats.tiles;
        stats.surfaces += uint32(tile->surfaces.size());
        stats.links += uint32(tile->links.size());
        stats.contacts += uint32(tile->contacts.size());
        for (Cell const& cell : tile->cells)
            stats.cells += cell.IsLeaf();
        stats.memory += sizeof(Tile) + tile->surfaces.size() * sizeof(Surface) + tile->vertices.size() * sizeof(Vector3) + tile->links.size() * sizeof(Link) +
            tile->cells.size() * sizeof(Cell) + tile->contacts.size() * sizeof(Contact) +
            (tile->wideNeighbors.size() + tile->surfaceContacts.size() + tile->cellContacts.size() + tile->bucketStarts.size()) * sizeof(uint32) +
            tile->regions.size() * sizeof(Region) + tile->regionLinks.size() * sizeof(RegionLink) + tile->borderCells.size() * sizeof(uint32) +
            (tile->neighbors.size() + tile->buckets.size() + tile->surfaceRegions.size() + tile->cellRegions.size()) * sizeof(uint16);
    }
    return stats;
}

// ---- Nodes

NodeRef Graph::FindCellAt(int column, int row) const
{
    if (m_model || column < 0 || row < 0)
        return 0;
    Tile const* tile = GetTile(column / CELL_COUNT_SIDE, row / CELL_COUNT_SIDE);
    if (!tile || tile->cells.empty())
        return 0;

    column %= CELL_COUNT_SIDE;
    row %= CELL_COUNT_SIDE;
    uint32 index = uint32(row / ROOT_CELLS * (CELL_COUNT_SIDE / ROOT_CELLS) + column / ROOT_CELLS);
    for (int half = ROOT_CELLS / 2; !tile->cells[index].IsLeaf(); half /= 2)
    {
        if (!half)
            return 0;
        bool const isRight = (column & half) != 0, isLow = (row & half) != 0;
        index = tile->cells[index].quarters[isLow ? (isRight ? 2 : 3) : (isRight ? 1 : 0)];
    }
    return tile->cells[index].leaf.flags ? MakeRef(*tile, index, true) : 0;
}

NodeRef Graph::GetCellAt(float x, float y) const
{
    return FindCellAt(int(std::floor((HALF_WORLD - y) * CELLS_PER_YARD)), int(std::floor((HALF_WORLD - x) * CELLS_PER_YARD)));
}

uint32 Graph::GetFlags(NodeRef node) const
{
    auto const guard = LockForSearch();
    return GetNodeFlags(node);
}

uint32 Graph::GetNodeFlags(NodeRef node) const
{
    Tile const* tile = GetTile(node);
    if (!tile)
        return 0;
    return IsCell(node) ? tile->cells[GetIndex(node)].leaf.flags : tile->surfaces[GetIndex(node)].flags;
}

std::string Graph::Describe(NodeRef node) const
{
    auto const guard = LockForSearch();
    Tile const* tile = GetTile(node);
    if (!tile)
        return "nothing";
    return std::string(IsCell(node) ? "ground cell " : "surface ") + std::to_string(GetIndex(node)) +
        (m_model ? std::string() : " of tile " + std::to_string(tile->x) + "_" + std::to_string(tile->y));
}

float Graph::GetHeight(NodeRef node, float x, float y) const
{
    return Ground(*GetTile(node), node).GetHeight(x, y);
}

uint32 Graph::GetOutline(NodeRef node, Vector3 const*& corners, Vector3 (&square)[4]) const
{
    Tile const* tile = GetTile(node);
    if (!IsCell(node))
    {
        Surface const& surface = tile->surfaces[GetIndex(node)];
        corners = &tile->vertices[surface.firstVertex];
        return surface.cornersHere;
    }

    auto const& leaf = tile->cells[GetIndex(node)].leaf;
    float const highX = HALF_WORLD - (tile->y * CELL_COUNT_SIDE + leaf.northCell) * CELL_SIZE, lowX = HALF_WORLD - (tile->y * CELL_COUNT_SIDE + leaf.GetSouthCell() + 1) * CELL_SIZE;
    float const highY = HALF_WORLD - (tile->x * CELL_COUNT_SIDE + leaf.westCell) * CELL_SIZE, lowY = HALF_WORLD - (tile->x * CELL_COUNT_SIDE + leaf.GetEastCell() + 1) * CELL_SIZE;
    square[0] = Vector3(lowX, lowY, 0.0f);
    square[1] = Vector3(highX, lowY, 0.0f);
    square[2] = Vector3(highX, highY, 0.0f);
    square[3] = Vector3(lowX, highY, 0.0f);
    corners = square;
    return 4;
}

// How one gets from a node to the next: by a link, by a contact (with its number in the tile), or to the square beside it
static uint32 const BY_LINK = 0;
static uint32 const BY_CONTACT = 0x40000000;
static uint32 const BY_SIDE = 0x80000000;
static uint32 const BY_NUMBER = 0x3FFFFFFF;

// Calls visit(target, targetTile) for each square of another tile that one touches. The next tiles can come and go.
template <class Visit>
void Graph::ForCellsOutside(NodeRef node, Visit visit) const
{
    Tile const& tile = *GetTile(node);
    auto const& leaf = tile.cells[GetIndex(node)].leaf;
    if (leaf.westCell != 0 && leaf.northCell != 0 && leaf.GetEastCell() != CELL_COUNT_SIDE - 1 && leaf.GetSouthCell() != CELL_COUNT_SIDE - 1)
        return;
    CellRange const range(tile, leaf);
    for (int side = 0; side < 4; ++side)
    {
        if (side == 0 ? leaf.westCell != 0 : side == 1 ? leaf.GetEastCell() != CELL_COUNT_SIDE - 1 : side == 2 ? leaf.northCell != 0 : leaf.GetSouthCell() != CELL_COUNT_SIDE - 1)
            continue;
        int const first = side < 2 ? range.north : range.west, last = side < 2 ? range.south : range.east;
        int const beside = side == 0 ? range.west - 1 : side == 1 ? range.east + 1 : side == 2 ? range.north - 1 : range.south + 1;
        for (int at = first; at <= last; ++at)
        {
            NodeRef const target = side < 2 ? FindCellAt(beside, at) : FindCellAt(at, beside);
            if (!target)
                continue;
            Tile const& targetTile = *GetTile(target);
            CellRange const other(targetTile, targetTile.cells[GetIndex(target)].leaf);
            at = side < 2 ? other.south : other.east;
            visit(target, targetTile);
        }
    }
}

// Calls visit(target, by, targetTile) for each node that one leads to.
template <class Visit>
void Graph::ForNeighbors(NodeRef node, Filter const& filter, Visit visit) const
{
    Tile const& tile = *GetTile(node);
    uint32 const index = GetIndex(node);

    if (!IsCell(node))
    {
        Surface const& surface = tile.surfaces[index];
        for (uint32 i = surface.linksFrom; i < surface.linksFrom + surface.linksHere; ++i)
        {
            Link const& link = tile.links[i];
            Tile const* target = link.tile < 0 ? &tile : GetTile(link.tile & 0xFF, link.tile >> 8);
            if (target && link.surface < target->surfaces.size() && filter.Passes(target->surfaces[link.surface].flags))
                visit(MakeRef(*target, link.surface, false), BY_LINK | i, *target);
        }
        for (uint32 i = surface.stepsFrom; i < surface.stepsFrom + surface.stepCount; ++i)
        {
            uint32 const number = tile.surfaceContacts[i], cell = tile.contacts[number].cell;
            if (filter.Passes(tile.cells[cell].leaf.flags))
                visit(MakeRef(tile, cell, true), BY_CONTACT | number, tile);
        }
        return;
    }

    auto const& leaf = tile.cells[index].leaf;
    for (uint32 i = leaf.firstContact; i < uint32(leaf.firstContact) + leaf.contactCount; ++i)
    {
        uint32 const number = tile.cellContacts[i], surface = tile.contacts[number].surface;
        if (filter.Passes(tile.surfaces[surface].flags))
            visit(MakeRef(tile, surface, false), BY_CONTACT | number, tile);
    }

    for (uint32 i = leaf.firstNeighbor; i < leaf.firstNeighbor + leaf.neighborCount; ++i)
    {
        uint32 const beside = tile.GetNeighbor(i);
        if (filter.Passes(tile.cells[beside].leaf.flags))
            visit(MakeRef(tile, beside, true), BY_SIDE, tile);
    }

    ForCellsOutside(node, [&](NodeRef target, Tile const& targetTile)
    {
        if (filter.Passes(targetTile.cells[GetIndex(target)].leaf.flags))
            visit(target, BY_SIDE, targetTile);
    });
}

Graph::Portal Graph::GetPortal(Tile const& tile, NodeRef node, uint32 by, Tile const& targetTile, NodeRef target) const
{
    if (!(by & (BY_CONTACT | BY_SIDE)))
    {
        Link const& link = tile.links[by & BY_NUMBER];
        return { target, link.left, link.right };
    }
    if (by & BY_CONTACT)
    {
        Vector3 const& position = tile.contacts[by & BY_NUMBER].position;
        return { target, position, position };
    }

    Portal portal;
    portal.target = target;
    GetSidePortal(CellRange(tile, tile.cells[GetIndex(node)].leaf), CellRange(targetTile, targetTile.cells[GetIndex(target)].leaf), portal.left, portal.right);
    return portal;
}

NodeRef Graph::FindNode(Vector3 const& position, Filter const& filter, float radius, float height, Vector3& closest) const
{
    auto const guard = LockForSearch();
    NodeRef best = 0;
    float bestDistance = FLT_MAX, bestHeight = FLT_MAX;

    // Straight over or under a node only the height counts, and little of it not at all: a unit's own is not exact.
    auto offer = [&](NodeRef node, Vector3 const& point, float up)
    {
        float const side = Distance2D(point, position);
        up = std::fabs(up);
        if (side > radius || up > height)
            return;
        float const rest = std::max(0.0f, up - 0.5f);
        float const distance = side * side + rest * rest;
        if (distance < bestDistance - 0.0001f || (distance < bestDistance + 0.0001f && up < bestHeight))
        {
            best = node;
            bestDistance = distance;
            bestHeight = up;
            closest = point;
        }
    };

    int westCell = 0, northCell = 0, eastCell = 0, southCell = 0;
    if (!m_model)
    {
        GetTileAt(position.x + radius, position.y + radius, westCell, northCell);
        GetTileAt(position.x - radius, position.y - radius, eastCell, southCell);
    }

    for (int tileY = northCell; tileY <= southCell; ++tileY)
    {
        for (int tileX = westCell; tileX <= eastCell; ++tileX)
        {
            Tile const* tile = GetTile(tileX, tileY);
            if (!tile || tile->surfaces.empty())
                continue;
            int const firstRow = tile->GetBucket(position.y - radius, 1), lastRow = tile->GetBucket(position.y + radius, 1);
            int const firstColumn = tile->GetBucket(position.x - radius, 0), lastColumn = tile->GetBucket(position.x + radius, 0);
            for (int row = firstRow; row <= lastRow; ++row)
            {
                for (int column = firstColumn; column <= lastColumn; ++column)
                {
                    int const bucket = row * BUCKETS + column;
                    for (uint32 i = tile->bucketStarts[bucket]; i < tile->bucketStarts[bucket + 1]; ++i)
                    {
                        uint16 const index = tile->buckets[i];
                        Surface const& surface = tile->surfaces[index];
                        if (!filter.Passes(surface.flags) || surface.bottom > position.z + height || surface.top < position.z - height ||
                            surface.low[0] > position.x + radius || surface.high[0] < position.x - radius ||
                            surface.low[1] > position.y + radius || surface.high[1] < position.y - radius)
                            continue;

                        // One that is further off than the best cannot be it. The margin is for what the calculation below
                        // is not exact by.
                        float const offX = std::max(0.0f, std::max(surface.low[0] - position.x, position.x - surface.high[0]));
                        float const offY = std::max(0.0f, std::max(surface.low[1] - position.y, position.y - surface.high[1]));
                        if (offX * offX + offY * offY > bestDistance + 0.1f)
                            continue;

                        Vector3 const* corners = &tile->vertices[surface.firstVertex];
                        Vector3 point = position;
                        if (!IsWithin(corners, surface.cornersHere, position, 0.01f))
                        {
                            float nearest = FLT_MAX, nearestSquared = FLT_MAX;
                            for (uint32 j = 0; j < surface.cornersHere; ++j)
                            {
                                Vector3 const candidate = ClosestOnSegment2D(corners[j], corners[j + 1 < surface.cornersHere ? j + 1 : 0], position);
                                float const squared = (candidate.x - position.x) * (candidate.x - position.x) + (candidate.y - position.y) * (candidate.y - position.y);
                                if (squared >= nearestSquared)
                                    continue;
                                nearestSquared = squared;
                                float const distance = std::sqrt(squared);
                                if (distance < nearest)
                                {
                                    nearest = distance;
                                    point = candidate;
                                }
                            }
                        }
                        point.z = tile->GetSurfaceHeight(surface, point.x, point.y);
                        offer(MakeRef(*tile, index, false), point, point.z - position.z);
                    }
                }
            }
        }
    }

    auto offerCell = [&](NodeRef node, Vector3 point)
    {
        if (!node || !filter.Passes(GetNodeFlags(node)))
            return;
        point.z = GetHeight(node, point.x, point.y);
        float up = point.z - position.z;
        // Anywhere between a liquid's surface and its ground is in it.
        Tile const* tile = GetTile(node);
        if (up > 0.0f && tile->cells[GetIndex(node)].leaf.IsLiquid())
            up = tile->terrain ? std::max(0.0f, tile->terrain->GetHeight(point.x, point.y) - position.z) : 0.0f;
        offer(node, point, up);
    };

    if (!m_model)
    {
        offerCell(GetCellAt(position.x, position.y), position);

        // Beside it only when nothing is right here
        if (bestDistance > 0.25f)
        {
            int const column = int(std::floor((HALF_WORLD - position.y) * CELLS_PER_YARD)), row = int(std::floor((HALF_WORLD - position.x) * CELLS_PER_YARD));
            int const reach = int(std::ceil(radius * CELLS_PER_YARD));
            for (int i = row - reach; i <= row + reach; ++i)
            {
                NodeRef node = 0;
                int lastOfNode = column - reach - 1;        // the square goes on to this column
                for (int j = column - reach; j <= column + reach; ++j)
                {
                    // The nearest place in the cell, a bit inside of it
                    float const margin = 0.02f;
                    float const lowX = HALF_WORLD - (i + 1) * CELL_SIZE + margin, lowY = HALF_WORLD - (j + 1) * CELL_SIZE + margin;
                    Vector3 const point(std::min(std::max(position.x, lowX), lowX + CELL_SIZE - 2 * margin),
                        std::min(std::max(position.y, lowY), lowY + CELL_SIZE - 2 * margin), position.z);
                    float const side = Distance2D(point, position);
                    if (side * side >= bestDistance || side > radius)
                        continue;
                    if (j > lastOfNode)
                    {
                        node = FindCellAt(j, i);
                        lastOfNode = j;
                        if (Tile const* tile = GetTile(node))
                            lastOfNode = tile->x * CELL_COUNT_SIDE + tile->cells[GetIndex(node)].leaf.GetEastCell();
                    }
                    offerCell(node, point);
                }
            }
        }
    }
    return best;
}

// ---- Straight on

// The node behind an edge that a line leaves over at t. t goes on when there is a gap between them.
NodeRef Graph::Cross(NodeRef node, NodeRef previous, uint32 edge, Vector3 const& from, Vector3 const& direction, float& t, Filter const& filter) const
{
    Tile const* tile = GetTile(node);
    float const length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    Vector3 const at = from + direction * t;
    float const reach = STEP_RANGE / length;
    // Mostly not needed: from a square to the next one it goes at any height.
    float height = 0.0f;
    bool hasHeight = false;
    NodeRef best = 0;
    float bestEnd = t, bestStart = t;

    // Of several the one that leads on the furthest
    auto offer = [&](NodeRef target, float gap, float step)
    {
        if (target == previous || target == node)
            return;
        Vector3 square[4];
        Vector3 const* corners;
        uint32 const count = GetOutline(target, corners, square);
        float first, last;
        uint32 exit;
        if (!TrimSegment(corners, count, from, direction, first, last, exit) || first > t + gap || last <= t)
            return;
        float const start = std::max(t, first);
        Vector3 const entry = from + direction * start;
        if (!hasHeight)
            height = GetHeight(node, at.x, at.y);
        hasHeight = true;
        if (std::fabs(GetHeight(target, entry.x, entry.y) - height) > step)
            return;
        if (last > bestEnd)
        {
            best = target;
            bestEnd = last;
            bestStart = start;
        }
    };

    if (!IsCell(node))
    {
        Surface const& surface = tile->surfaces[GetIndex(node)];
        for (uint32 i = 0; i < surface.linksHere; ++i)
        {
            Link const& link = tile->links[surface.linksFrom + i];
            // Only a few of them are near: the box around one tells most apart.
            if (at.x < std::min(link.left.x, link.right.x) - 0.1f || at.x > std::max(link.left.x, link.right.x) + 0.1f ||
                at.y < std::min(link.left.y, link.right.y) - 0.1f || at.y > std::max(link.left.y, link.right.y) + 0.1f)
                continue;
            if (Distance2D(ClosestOnSegment2D(link.right, link.left, at), at) > (link.edge == edge ? 0.05f : 0.02f))
                continue;
            Tile const* target = link.tile < 0 ? tile : GetTile(link.tile & 0xFF, link.tile >> 8);
            if (target && link.surface < target->surfaces.size() && filter.Passes(target->surfaces[link.surface].flags))
                offer(MakeRef(*target, link.surface, false), 1.5f / length, WALK_STEP);
        }
        if (best)
        {
            t = bestStart;
            return best;
        }

        bool hasContact = false;
        for (uint32 i = 0; i < surface.stepCount && !hasContact; ++i)
            hasContact = Distance2D(tile->contacts[tile->surfaceContacts[surface.stepsFrom + i]].position, at) < 2.0f * STEP_RANGE;
        for (float ahead = 0.02f; hasContact && ahead < STEP_RANGE; ahead += 0.25f)
        {
            Vector3 const point = at + direction * (ahead / length);
            NodeRef const cell = GetCellAt(point.x, point.y);
            if (!cell || !filter.Passes(GetNodeFlags(cell)))
                continue;
            offer(cell, ahead / length + 0.05f / length, CONTACT_STEP);
            break;
        }
        t = bestStart;
        return best;
    }

    auto const& leaf = tile->cells[GetIndex(node)].leaf;
    Vector3 const beyond = at + direction * (0.02f / length);
    NodeRef const beside = GetCellAt(beyond.x, beyond.y);
    if (beside && beside != node)
    {
        if (!filter.Passes(GetNodeFlags(beside)))
            return 0;
        return beside;
    }

    for (uint32 i = leaf.firstContact; i < uint32(leaf.firstContact) + leaf.contactCount; ++i)
    {
        Contact const& contact = tile->contacts[tile->cellContacts[i]];
        if (filter.Passes(tile->surfaces[contact.surface].flags))
            offer(MakeRef(*tile, contact.surface, false), reach, CONTACT_STEP);
    }
    t = bestStart;
    return best;
}

bool Graph::Walk(NodeRef node, Vector3 const& from, Vector3 const& to, Filter const& filter, Waypoint& end, Way* way) const
{
    auto const guard = LockForSearch();
    if (GetTile(node))
        return WalkFrom(node, from, to, filter, end, way, false);
    end.node = 0;
    end.position = from;
    return false;
}

// isForWhole: way is only wanted when it gets there
bool Graph::WalkFrom(NodeRef node, Vector3 const& from, Vector3 const& to, Filter const& filter, Waypoint& end, Way* way, bool isForWhole) const
{
    Vector3 const direction(to.x - from.x, to.y - from.y, 0.0f);
    NodeRef previous = 0;
    float t = 0.0f;
    size_t const firstPoint = way ? way->size() : 0;

    // Heights cost the most here, and many walks end at a wall: they come last.
    auto finish = [&](bool isWhole)
    {
        end.position.z = GetHeight(end.node, end.position.x, end.position.y);
        if (way && (isWhole || !isForWhole))
            for (size_t i = firstPoint; i < way->size(); ++i)
                (*way)[i].position.z = GetHeight((*way)[i].node, (*way)[i].position.x, (*way)[i].position.y);
        return isWhole;
    };
    auto add = [&](NodeRef at, Vector3 const& position)
    {
        end.node = at;
        end.position = position;
        if (way)
            way->push_back(end);
    };

    add(node, from);
    if (direction.x * direction.x + direction.y * direction.y < 0.0001f)
        return finish(true);

    for (uint32 i = 0; i < MAX_WALKED; ++i)
    {
        Vector3 square[4];
        Vector3 const* corners;
        uint32 const count = GetOutline(node, corners, square);
        float first, last;
        uint32 edge;
        if (!TrimSegment(corners, count, from, direction, first, last, edge))
            last = t;
        last = std::max(t, last);

        add(node, from + direction * std::min(1.0f, last));
        if (last >= 1.0f)
            return finish(true);

        t = last;
        NodeRef const next = Cross(node, previous, edge, from, direction, t, filter);
        if (!next)
            return finish(false);
        previous = node;
        node = next;
        if (t >= 1.0f)                                      // the end is in the gap between the two
            return finish(true);
        add(node, from + direction * t);
    }
    return finish(false);
}

// ---- The way

// The nodes of one search: a number and the cost of each
class NodeTable
{
    public:
        struct Slot
        {
            NodeRef node = 0;
            float cost = 0.0f;
            uint16 number = 0;
            uint16 round = 0;
        };

        NodeTable() : m_bins(SIZE), m_round(0) {}

        void Clear()
        {
            if (!++m_round)
            {
                std::fill(m_bins.begin(), m_bins.end(), Slot());
                m_round = 1;
            }
        }

        // The slot of a node, or the one that it would take. It may never get full: searches are limited to less than half of it.
        Slot& Seek(NodeRef node)
        {
            // Four neighbors in the numbering share a cache line: they are neighbors on the map, too.
            uint32 at = uint32(((node >> 2) * 0x9E3779B97F4A7C15ull) >> 51) << 2 | uint32(node & 3);
            while (m_bins[at].round == m_round && m_bins[at].node != node)
                at = (at + 1) % SIZE;
            return m_bins[at];
        }

        bool IsTaken(Slot const& slot) const { return slot.round == m_round; }

        void Take(Slot& slot, NodeRef node, uint32 number, float cost)
        {
            slot.node = node;
            slot.cost = cost;
            slot.number = uint16(number);
            slot.round = m_round;
        }

        bool Has(NodeRef node) { return IsTaken(Seek(node)); }

        // False when it is there already
        bool Add(NodeRef node)
        {
            Slot& slot = Seek(node);
            if (IsTaken(slot))
                return false;
            Take(slot, node, 0, 0.0f);
            return true;
        }

    private:
        static uint32 const SIZE = 1 << 15;
        std::vector<Slot> m_bins;
        uint16 m_round;
};

// What to look at next: the lowest total first, then the lowest number. Both are in one integer, as floats that are not
// negative sort by their bits. A heap with four branches, which is flatter than that of the standard library.
class OpenNodes
{
    public:
        void Clear() { m_entries.clear(); }
        bool IsEmpty() const { return m_entries.empty(); }

        void Push(float total, uint32 number)
        {
            uint32 bits;
            memcpy(&bits, &total, sizeof(bits));
            uint64 const entry = uint64(bits) << 32 | number;
            size_t at = m_entries.size();
            m_entries.push_back(entry);
            for (; at && entry < m_entries[(at - 1) / 4]; at = (at - 1) / 4)
                m_entries[at] = m_entries[(at - 1) / 4];
            m_entries[at] = entry;
        }

        uint32 Pop(float* total = nullptr)
        {
            uint32 const number = uint32(m_entries.front());
            if (total)
            {
                uint32 const bits = uint32(m_entries.front() >> 32);
                memcpy(total, &bits, sizeof(bits));
            }
            uint64 const moved = m_entries.back();
            m_entries.pop_back();
            size_t const count = m_entries.size();
            if (!count)
                return number;
            size_t at = 0;
            for (size_t child = 1; child < count; child = at * 4 + 1)
            {
                size_t least = child;
                for (size_t i = child + 1; i < std::min(child + 4, count); ++i)
                    least = m_entries[i] < m_entries[least] ? i : least;
                if (m_entries[least] >= moved)
                    break;
                m_entries[at] = m_entries[least];
                at = least;
            }
            m_entries[at] = moved;
            return number;
        }

    private:
        std::vector<uint64> m_entries;
};

struct Graph::Search
{
    struct Node
    {
        NodeRef node;
        Vector3 position;                                   // where it was entered
        float cost;
        uint32 by;                                          // what it was entered by, from the parent
        uint16 parent;
        bool isClosed;
    };

    std::vector<Node> nodes;
    NodeTable numbers;
    OpenNodes open;
    std::vector<NodeRef> island;                            // what the end can be reached from, as far as looked
    NodeTable isInIsland;

    struct Guide
    {
        NodeRef region;                                     // like a surface's of that number
        Vector3 exit;                                       // where the way to the end leaves it
        float rest;                                         // from there
        bool isSettled;
    };
    std::vector<Guide> guides;
    NodeTable guideNumbers;
    OpenNodes openGuides;

    void Clear()
    {
        nodes.clear();
        numbers.Clear();
        open.Clear();
    }
};

Graph::Search& Graph::GetSearch()
{
    static thread_local Search search;
    return search;
}

// Where the straight line to the goal goes through, or as near to it as the portal lets
static Vector3 MeetingPoint(Vector3 const& left, Vector3 const& right, Vector3 const& from, Vector3 const& goal)
{
    Vector3 const span = left - right, direction = goal - from;
    float const divisor = Cross2D(direction, span);
    if (std::fabs(divisor) < 0.0001f)
        return ClosestOnSegment2D(right, left, from);
    float const t = Cross2D(right - from, direction) / divisor;
    return right + span * std::min(1.0f, std::max(0.0f, t));
}

// The region of a node, 0 when its tile has none
static NodeRef GetRegion(Tile const& tile, NodeRef node)
{
    if (tile.regions.empty())
        return 0;
    return MakeRef(tile, IsCell(node) ? tile.cellRegions[GetIndex(node)] : tile.surfaceRegions[GetIndex(node)], false);
}

// Finds how far the regions between the start and the end are from that, and where to leave them for it. They touch each
// other both ways.
Graph::Outlook Graph::MakeGuide(NodeRef start, Vector3 const& from, NodeRef end, Vector3 const& to, Filter const& filter) const
{
    Search& search = GetSearch();
    // The flags of a region are without this one.
    if ((filter.include | filter.exclude) & NAV_STEEP_SLOPES)
        return OUTLOOK_UNKNOWN;
    NodeRef const startRegion = GetRegion(*GetTile(start), start), endRegion = GetRegion(*GetTile(end), end);
    if (!startRegion || !endRegion)
        return OUTLOOK_UNKNOWN;

    search.guides.clear();
    search.guideNumbers.Clear();
    search.openGuides.Clear();
    search.guides.push_back({ endRegion, to, 0.0f, false });
    search.guideNumbers.Take(search.guideNumbers.Seek(endRegion), endRegion, 0, 0.0f);
    search.openGuides.Push((to - from).length(), 0);

    float longest = FLT_MAX;
    bool isKnown = true;
    while (!search.openGuides.IsEmpty())
    {
        float total;
        uint32 const number = search.openGuides.Pop(&total);
        if (total > longest)
            break;
        if (search.guides[number].isSettled)
            continue;
        search.guides[number].isSettled = true;
        Search::Guide const here = search.guides[number];
        if (here.region == startRegion)
            longest = total * GUIDE_SLACK + GUIDE_EXTRA;

        auto offer = [&](Tile const& tile, uint32 index, Vector3 const& a, Vector3 const& b)
        {
            if (!filter.Passes(tile.regions[index].flags))
                return;
            NodeRef const target = MakeRef(tile, index, false);
            NodeTable::Slot& slot = search.guideNumbers.Seek(target);
            bool const isSeen = search.guideNumbers.IsTaken(slot);
            if (isSeen ? slot.cost <= here.rest || search.guides[slot.number].isSettled : search.guides.size() >= MAX_GUIDED)
                return;
            Vector3 const exit = MeetingPoint(a, b, here.exit, from);
            float const rest = here.rest + (exit - here.exit).length();
            if (!isSeen)
            {
                search.guideNumbers.Take(slot, target, uint32(search.guides.size()), rest);
                search.guides.emplace_back();
            }
            else if (slot.cost <= rest)
                return;
            slot.cost = rest;
            search.guides[slot.number] = { target, exit, rest, false };
            search.openGuides.Push(rest + (exit - from).length(), slot.number);
        };

        Tile const& tile = *GetTile(here.region);
        Region const* region = &tile.regions[GetIndex(here.region)];
        for (uint32 i = region[0].linksFrom; i < region[1].linksFrom; ++i)
        {
            RegionLink const& link = tile.regionLinks[i];
            if (link.tile < 0)
            {
                offer(tile, link.target, link.a, link.b);
                continue;
            }
            Tile const* target = GetTile(link.tile & 0xFF, link.tile >> 8);
            if (!target || link.target >= target->surfaces.size())
                continue;
            if (target->regions.empty())
                isKnown = false;
            else
                offer(*target, target->surfaceRegions[link.target], link.a, link.b);
        }
        for (uint32 i = region[0].cellsFrom; i < region[1].cellsFrom; ++i)
        {
            NodeRef const cell = MakeRef(tile, tile.borderCells[i], true);
            ForCellsOutside(cell, [&](NodeRef target, Tile const& targetTile)
            {
                if (targetTile.regions.empty())
                {
                    isKnown = false;
                    return;
                }
                Vector3 left, right;
                GetSidePortal(CellRange(tile, tile.cells[tile.borderCells[i]].leaf), CellRange(targetTile, targetTile.cells[GetIndex(target)].leaf), left, right);
                left.z = right.z = here.exit.z;
                offer(targetTile, targetTile.cellRegions[GetIndex(target)], left, right);
            });
        }
        if (search.guides.size() >= MAX_GUIDED)
            isKnown = false;
        if (!isKnown && longest == FLT_MAX)
            return OUTLOOK_UNKNOWN;
    }
    return longest < FLT_MAX ? OUTLOOK_GUIDED : OUTLOOK_CUT_OFF;
}

// Whether there is a way only to few nodes from the end, and the start is none of them
bool Graph::IsIsland(NodeRef start, NodeRef end, Filter const& filter) const
{
    Search& search = GetSearch();
    search.island.assign(1, end);
    search.isInIsland.Clear();
    search.isInIsland.Add(end);
    bool isStartThere = start == end;
    for (size_t i = 0; i < search.island.size(); ++i)
    {
        if (isStartThere || i == MAX_ISLAND)
            return false;
        ForNeighbors(search.island[i], filter, [&](NodeRef target, uint32, Tile const&)
        {
            if (!search.isInIsland.Add(target))
                return;
            search.island.push_back(target);
            isStartThere |= target == start;
        });
    }
    return !isStartThere;
}

// A*. corridor: the portals to the end, or to the node nearest to it
bool Graph::FindCorridor(NodeRef start, Vector3 const& from, NodeRef end, Vector3 const& to, Filter const& filter, std::vector<Portal>& corridor, bool mayGuide) const
{
    Search& search = GetSearch();
    search.Clear();
    corridor.clear();

    // Nearly every way that is not there is cut off near its end: on a roof, a ledge, behind water. To find that out from
    // the start would take a search of everything.
    uint32 limit = MAX_SEARCHED;
    bool const isEndPassed = filter.Passes(GetNodeFlags(end));
    if (!isEndPassed || IsIsland(start, end, filter))
        limit = MAX_SEARCHED_CUT_OFF;
    Outlook outlook = isEndPassed && mayGuide ? OUTLOOK_NONE : OUTLOOK_UNKNOWN;

    // About how far it is to the end, less than 0 from where one should not go
    auto getRest = [&](Tile const& tile, NodeRef node, Vector3 const& position)
    {
        if (outlook != OUTLOOK_GUIDED)
            return (to - position).length() * EAGERNESS;
        NodeTable::Slot const& slot = search.guideNumbers.Seek(GetRegion(tile, node));
        if (!search.guideNumbers.IsTaken(slot) || !search.guides[slot.number].isSettled)
            return -1.0f;
        Search::Guide const& guide = search.guides[slot.number];
        return std::max((to - position).length(), guide.rest + (guide.exit - position).length()) * EAGERNESS;
    };

    search.nodes.push_back({ start, from, 0.0f, 0, 0, false });
    search.numbers.Take(search.numbers.Seek(start), start, 0, 0.0f);
    search.open.Push((to - from).length(), 0);

    uint32 nearest = 0;
    float nearestDistance = (to - from).length();
    bool isFound = false;

    while (!search.open.IsEmpty())
    {
        uint32 const number = search.open.Pop();
        if (search.nodes[number].isClosed)
            continue;
        search.nodes[number].isClosed = true;

        // By value: the nodes can move
        Search::Node const current = search.nodes[number];
        NodeRef const here = current.node;
        if (here == end)
        {
            nearest = number;
            isFound = true;
            break;
        }

        if (outlook == OUTLOOK_NONE && search.nodes.size() >= SEARCHED_BEFORE_GUIDE)
        {
            outlook = MakeGuide(start, from, end, to, filter);
            if (outlook == OUTLOOK_CUT_OFF)
                limit = MAX_SEARCHED_GUIDED_OFF;
            if (outlook == OUTLOOK_GUIDED)
            {
                // From here on by the guide, this node too
                search.nodes[number].isClosed = false;
                search.open.Clear();
                for (uint32 i = 0; i < search.nodes.size(); ++i)
                {
                    Search::Node const& node = search.nodes[i];
                    float const rest = node.isClosed ? -1.0f : getRest(*GetTile(node.node), node.node, node.position);
                    if (rest >= 0.0f)
                        search.open.Push(node.cost + rest, i);
                }
                continue;
            }
        }

        float const costHere = current.cost;
        NodeRef const previous = number ? search.nodes[current.parent].node : 0;
        Tile const& tile = *GetTile(here);
        bool const isCell = IsCell(here);
        Ground const ground(tile, here);
        ForNeighbors(here, filter, [&](NodeRef target, uint32 by, Tile const& targetTile)
        {
            // Back is never shorter.
            if (target == previous)
                return;
            NodeTable::Slot& slot = search.numbers.Seek(target);
            bool const isKnown = search.numbers.IsTaken(slot);
            uint32 const next = isKnown ? slot.number : uint32(search.nodes.size());
            // What was left once is not gone back to, even if this way there is a bit shorter: the line is pulled straight
            // in the end, and to do it all again from there costs more than it gains.
            if (isKnown ? slot.cost <= costHere || search.nodes[next].isClosed : next >= limit)
                return;

            Portal const portal = GetPortal(tile, here, by, targetTile, target);
            Vector3 position = MeetingPoint(portal.left, portal.right, current.position, to);
            // No height can make this way the shorter one
            if (isKnown && slot.cost <= costHere + Distance2D(position, current.position))
                return;
            if (isCell)
                position.z = ground.GetHeight(position.x, position.y);
            float cost = costHere + (position - current.position).length();
            if (!IsCell(target))
            {
                float const height = targetTile.GetSurfaceHeight(targetTile.surfaces[GetIndex(target)], position.x, position.y);
                float const step = std::fabs(height - position.z);
                if (step > CHEAP_STEP)
                    cost += step * STEP_COST;
                position.z = height;
            }

            if (!isKnown)
            {
                search.numbers.Take(slot, target, next, cost);
                search.nodes.emplace_back();
            }
            else if (slot.cost <= cost + 0.001f)
                return;
            slot.cost = cost;
            search.nodes[next] = { target, position, cost, by, uint16(number), false };
            float const rest = (to - position).length();
            float const restOfWay = getRest(targetTile, target, position);
            if (restOfWay >= 0.0f)
                search.open.Push(cost + restOfWay, next);
            if (rest < nearestDistance)
            {
                nearestDistance = rest;
                nearest = next;
            }
        });
    }

    // Not with the guide's help, then without
    if (!isFound && outlook == OUTLOOK_GUIDED)
        return FindCorridor(start, from, end, to, filter, corridor, false);

    // Parents are closed and stay as they are: this ends at the start.
    for (uint32 number = nearest; number; number = search.nodes[number].parent)
    {
        Search::Node const& node = search.nodes[number];
        NodeRef const parent = search.nodes[node.parent].node;
        corridor.push_back(GetPortal(*GetTile(parent), parent, node.by, *GetTile(node.node), node.node));
    }
    std::reverse(corridor.begin(), corridor.end());
    return isFound;
}

// A place where a way changes its direction, and the first portal behind it
struct Bend
{
    size_t portal;
    Vector3 position;
    bool isEnd;
};

// What can be seen from a bend gets narrower with each portal. Where the next one is out of sight, the way has to go round
// the corner that hides it. The last "portal" is the end itself, with both sides in one point.
static Bend FindBend(Bend const& bend, std::vector<Vector3> const& lefts, std::vector<Vector3> const& rights)
{
    Vector3 const& eye = bend.position;
    size_t const last = lefts.size() - 1;
    size_t first = bend.portal;
    // Right on a portal there is nothing to see of it.
    while (first < last && std::min(Distance2D(eye, lefts[first]), Distance2D(eye, rights[first])) < 0.001f)
        ++first;

    std::vector<Vector3> const* const sides[2] = { &rights, &lefts };
    size_t limits[2] = { first, first };                    // the portals that limit the view to each side
    for (size_t i = first + 1; i <= last; ++i)
        for (int side = 0; side < 2; ++side)
        {
            Vector3 const& corner = (*sides[side])[i];
            // How far the corner is from a line of sight, to the inside as seen from this side
            auto const inside = [&](Vector3 const& limit) { return side ? -Cross2D(eye, limit, corner) : Cross2D(eye, limit, corner); };
            if (!(inside((*sides[side])[limits[side]]) >= 0.0f))
                continue;
            Vector3 const& opposite = (*sides[!side])[limits[!side]];
            if (inside(opposite) > 0.0f)
                return { limits[!side] + 1, opposite, false };
            limits[side] = i;
        }
    return { last, lefts[last], true };
}

// The shortest line through the portals (a funnel). corners: where it bends. way: these, and where it crosses each portal
void Graph::PullString(NodeRef start, Vector3 const& from, Vector3 const& to, std::vector<Portal> const& corridor, std::vector<Waypoint>& corners, Way& way) const
{
    size_t const count = corridor.size();
    std::vector<Vector3> lefts(count + 1, to), rights(count + 1, to);
    for (size_t i = 0; i < count; ++i)
    {
        Vector3 const span = corridor[i].left - corridor[i].right;
        float const length = Distance2D(corridor[i].left, corridor[i].right);
        float const inset = length > 0.01f ? std::min(CORNER_DISTANCE / length, 0.4f) : 0.0f;
        lefts[i] = corridor[i].left - span * inset;
        rights[i] = corridor[i].right + span * inset;
    }

    std::vector<Bend> bends(1, { 0, from, false });
    while (!bends.back().isEnd)
        bends.push_back(FindBend(bends.back(), lefts, rights));

    // Each portal is crossed on the line between the bends before and after it.
    corners.clear();
    way.clear();
    NodeRef node = start;
    size_t portal = 0;
    for (size_t i = 0; i < bends.size(); ++i)
    {
        for (; portal < std::min(bends[i].portal, count); ++portal)
        {
            Vector3 crossing = MeetingPoint(lefts[portal], rights[portal], bends[i - 1].position, bends[i].position);
            crossing.z = GetHeight(node, crossing.x, crossing.y);
            way.push_back({ node, crossing });
            node = corridor[portal].target;
            crossing.z = GetHeight(node, crossing.x, crossing.y);
            way.push_back({ node, crossing });
        }
        Waypoint corner = { node, bends[i].position };
        corner.position.z = GetHeight(node, corner.position.x, corner.position.y);
        corners.push_back(corner);
        way.push_back(corner);
    }
}

static float LengthOf(Waypoint const* first, Waypoint const* last)
{
    float length = 0.0f;
    for (; first < last; ++first)
        length += (first[1].position - first[0].position).length();
    return length;
}

// Leaves out what is near enough to the straight line between the points that stay.
static void Simplify(std::vector<Vector3>& points, float tolerance)
{
    std::vector<Vector3> result;
    for (size_t anchor = 0; anchor < points.size();)
    {
        result.push_back(points[anchor]);
        size_t next = anchor + 1;
        for (; next + 1 < points.size() && next - anchor < 64; ++next)
        {
            Vector3 const line = points[next + 1] - points[anchor];
            float const length = line.x * line.x + line.y * line.y;
            bool isNear = length > 0.0001f;
            for (size_t i = anchor + 1; isNear && i <= next; ++i)
            {
                float const t = ((points[i].x - points[anchor].x) * line.x + (points[i].y - points[anchor].y) * line.y) / length;
                Vector3 const on = points[anchor] + line * t;
                isNear = t >= 0.0f && t <= 1.0f && Distance2D(on, points[i]) < 0.1f && std::fabs(on.z - points[i].z) < tolerance;
            }
            if (!isNear)
                break;
        }
        anchor = next;
    }
    points.swap(result);
}

bool Graph::FindPath(NodeRef start, Vector3 const& from, NodeRef end, Vector3 const& to, Filter const& filter, bool cornersOnly,
    std::vector<Vector3>& points, bool& isComplete, bool& hasLiquid) const
{
    points.clear();
    isComplete = false;
    hasLiquid = false;
    auto const guard = LockForSearch();
    if (!GetTile(start) || !GetTile(end))
        return false;

    // Straight on, but over a steep hill only when that is no longer than the way around
    Filter level = filter;
    level.exclude |= NAV_STEEP_SLOPES;
    Way way;
    Waypoint last;
    isComplete = WalkFrom(start, from, to, level, last, &way, true) && last.node == end;

    if (!isComplete)
    {
        std::vector<Portal> corridor;
        std::vector<Waypoint> corners;
        isComplete = FindCorridor(start, from, end, to, filter, corridor, true);

        Vector3 goal = to;
        if (!isComplete)
        {
            if (corridor.empty())
            {
                points.push_back(from);
                hasLiquid = (GetNodeFlags(start) & (NAV_WATER | NAV_MAGMA | NAV_SLIME)) != 0;
                return true;
            }
            // As near as the last node gets
            Vector3 square[4];
            Vector3 const* outline;
            uint32 const count = GetOutline(corridor.back().target, outline, square);
            if (!IsWithin(outline, count, to, 0.0f))
            {
                float nearest = FLT_MAX;
                for (uint32 i = 0; i < count; ++i)
                {
                    Vector3 const candidate = ClosestOnSegment2D(outline[i], outline[(i + 1) % count], to);
                    float const distance = Distance2D(candidate, to);
                    if (distance < nearest)
                    {
                        nearest = distance;
                        goal = candidate;
                    }
                }
            }
        }

        Way pulled;
        PullString(start, from, goal, corridor, corners, pulled);

        // The portals of squares, and contacts most of all, bend a way that could be straight: walk past the bends.
        way.clear();
        Way direct;
        size_t at = 0;
        for (size_t i = 0; i + 1 < corners.size();)
        {
            // How far the pulled way is to a corner
            auto findCorner = [&](size_t corner)
            {
                size_t stop = at;
                while (stop + 1 < pulled.size() && !(pulled[stop].node == corners[corner].node && pulled[stop].position == corners[corner].position && stop > at))
                    ++stop;
                return stop;
            };
            size_t next = i + 1;
            bool isPast = false;
            for (size_t j = std::min(corners.size() - 1, i + 8); j > i + 1 && !isPast; --j)
            {
                direct.clear();
                Waypoint arrival;
                isPast = WalkFrom(corners[i].node, corners[i].position, corners[j].position, filter, arrival, &direct, true) &&
                    (arrival.node == corners[j].node || (std::fabs(arrival.position.z - corners[j].position.z) < 0.5f && IsCell(arrival.node) == IsCell(corners[j].node))) &&
                    LengthOf(&direct.front(), &direct.back()) <= LengthOf(&pulled[at], &pulled[findCorner(j)]) * 1.05f + 0.5f;
                if (isPast)
                    next = j;
            }
            size_t const stop = findCorner(next);
            if (isPast)
                way.insert(way.end(), direct.begin(), direct.end());
            else
                way.insert(way.end(), pulled.begin() + at, pulled.begin() + stop + 1);
            at = stop;
            i = next;
        }
    }

    for (size_t i = 0; i < way.size(); ++i)
    {
        if (GetNodeFlags(way[i].node) & (NAV_WATER | NAV_MAGMA | NAV_SLIME))
            hasLiquid = true;
        // Between two places on the ground it goes up and down.
        if (i && way[i].node == way[i - 1].node && IsCell(way[i].node))
        {
            Vector3 const& a = way[i - 1].position;
            Vector3 const& b = way[i].position;
            int const steps = int(Distance2D(a, b) / GROUND_STEP);
            for (int step = 1; step <= steps; ++step)
            {
                Vector3 between = a + (b - a) * (float(step) / (steps + 1));
                between.z = GetHeight(way[i].node, between.x, between.y);
                points.push_back(between);
            }
        }
        if (points.empty() || (points.back() - way[i].position).squaredLength() > 0.01f)
            points.push_back(way[i].position);
        else if (i + 1 == way.size())
            points.back() = way[i].position;
    }
    // A way past the bends can end on a floor that is a little over or under the right one.
    if (isComplete)
        points.back() = to;

    float tolerance = cornersOnly ? 2.0f : GROUND_TOLERANCE;
    Simplify(points, tolerance);
    while (points.size() > MAX_POINTS && tolerance < 4.0f)
        Simplify(points, tolerance *= 2.0f);
    if (points.size() > MAX_POINTS)
    {
        points.resize(MAX_POINTS);
        isComplete = false;
    }
    return true;
}
}
