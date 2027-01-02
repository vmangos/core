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

#include "Ground.h"
#include "Limits.h"

#include <map>
#include <tuple>

using namespace Pathing;

namespace
{
    constexpr float DOODAD_IN_THE_WAY = 0.1f;               // lower ones one just walks over
    constexpr float SKY = 1000.0f;                          // how far up a roof is looked for

    // What is known about a cell before it gets its traits
    struct CellFacts
    {
        bool isDeep = false;                                // one swims there
        bool isSteep = false;                               // its own triangle of the height map is
        bool isSteepNearby = false;                         // that one or the next
        bool isClosed = false;                              // by the map itself, or by a building
        bool isAtDoodad = false;
        bool isJudgedAlone = false;                         // not together with the three others of its block
    };

    typedef Grid<CellFacts, CELL_SIDE> Facts;
    typedef Grid<uint8_t, CELL_SIDE> Traits;
}

std::pair<float, float> Pathing::TileEnds(int tile)
{
    float const begin = float(tile) * TILE_YARDS;
    return { begin, begin + TILE_YARDS };
}

std::pair<float, float> Pathing::CellSpan(int tile, int first, int size)
{
    if (size >= CELLS_PER_CHUNK)
    {
        float const chunkYards = TILE_YARDS / CHUNKS;
        float const low = float(tile) * TILE_YARDS + float(first / CELLS_PER_CHUNK) * chunkYards;
        return { low, low + chunkYards };
    }

    // Half of the next larger square, because that is how it is rounded
    std::pair<float, float> span = CellSpan(tile, first, size * 2);
    float const middle = (span.first + span.second) * 0.5f;
    (first & size ? span.first : span.second) = middle;
    return span;
}

// Each cell is the mean of two means of two heights. Those are numbered 0 1 2 3 for the corners of its quad, row by row, and
// 4 for the center. One would expect the table to be symmetric. It is not quite, and neither are the shipped files.
std::unique_ptr<CellHeights> Pathing::MakeCellHeights(Terrain const& terrain)
{
    static uint8_t const sources[CELLS_PER_QUAD * CELLS_PER_QUAD][4] =
    {
        { 0, 0, 0, 4 }, { 0, 1, 0, 4 }, { 0, 1, 1, 4 }, { 1, 1, 1, 4 },
        { 0, 4, 1, 2 }, { 0, 4, 4, 4 }, { 1, 4, 4, 4 }, { 1, 4, 1, 3 },
        { 1, 2, 1, 4 }, { 4, 4, 1, 4 }, { 4, 4, 3, 4 }, { 1, 3, 3, 4 },
        { 1, 4, 2, 2 }, { 1, 4, 1, 3 }, { 3, 4, 1, 3 }, { 3, 4, 3, 3 },
    };

    std::unique_ptr<CellHeights> heights = std::make_unique<CellHeights>();
    for (int row = 0; row < CELL_SIDE; ++row)
        for (int column = 0; column < CELL_SIDE; ++column)
        {
            int const quadRow = row / CELLS_PER_QUAD, quadColumn = column / CELLS_PER_QUAD;
            uint8_t const (&source)[4] = sources[row % CELLS_PER_QUAD * CELLS_PER_QUAD + column % CELLS_PER_QUAD];
            auto const height = [&](int i)
            {
                return i == 4 ? terrain.quads.At(quadRow, quadColumn).center : terrain.corners.At(quadRow + i / 2, quadColumn + i % 2);
            };
            float const one = (height(source[0]) + height(source[1])) * 0.5f;
            float const two = (height(source[2]) + height(source[3])) * 0.5f;
            heights->At(row, column) = (one + two) * 0.5f;
        }
    return heights;
}

// Which triangles of the height map are too steep, and where the water is deep
static void StudyTerrain(int x, int y, Terrain const& terrain, CellHeights const& heights, Facts& facts)
{
    float const originX = float(y) * TILE_YARDS, originY = float(x) * TILE_YARDS;
    for (int row = 0; row < QUADS; ++row)
        for (int column = 0; column < QUADS; ++column)
        {
            Terrain::Quad const& quad = terrain.quads.At(row, column);
            auto const point = [&](float r, float c, float height) { return Vec3(originX + r * QUAD_YARDS, originY + c * QUAD_YARDS, height); };
            auto const corner = [&](int r, int c) { return point(float(r), float(c), terrain.corners.At(r, c)); };
            // Round the quad: every two neighbors make a triangle with the center.
            Vec3 const center = point(float(row) + 0.5f, float(column) + 0.5f, quad.center);
            Vec3 const ring[5] = { corner(row, column), corner(row, column + 1), corner(row + 1, column + 1), corner(row + 1, column), corner(row, column) };
            bool isSteep[4];                                // top, right, bottom, left
            for (int side = 0; side < 4; ++side)
                isSteep[side] = std::fabs(Plane::Through(ring[side], ring[side + 1], center).normal.z) < Limits::STEEPEST;

            for (int i = 0; i < 4; ++i)
                for (int j = 0; j < 4; ++j)
                {
                    int const toSide[4] = { i, 3 - j, 3 - i, j };
                    int const nearest = *std::min_element(toSide, toSide + 4);
                    CellFacts& cell = facts.At(row * 4 + i, column * 4 + j);
                    cell.isClosed = quad.isBlocked;
                    for (int side = 0; side < 4; ++side)
                        if (isSteep[side])
                        {
                            if (toSide[side] == nearest)    // two sides on a diagonal
                                cell.isSteep = true;
                            if (toSide[side] < 2)
                                cell.isSteepNearby = true;
                        }
                    cell.isDeep = quad.isWet && quad.liquidLevel - heights.At(row * 4 + i, column * 4 + j) > Limits::WADING_DEPTH;
                }
        }
}

// ---- What stands on the ground

namespace
{
    struct Face
    {
        Vec3 corners[3];
        Box bounds;
    };

    // What of one object is close to some place
    struct Thing
    {
        Object const* object;
        std::vector<Face const*> faces;
    };

    // A square of cells that objects may cover
    struct Patch
    {
        int row, column, size;
        std::vector<Thing> things;
        Box space;                                          // the ground in it, and as far up as a unit reaches
    };

    // Finds the cells that are covered. It looks at whole chunks and takes them apart only where it sees a reason to, so what
    // is small and far from everything else is overlooked at times, as it was in the shipped files.
    class CoverStudy
    {
        public:
            CoverStudy(int x, int y, CellHeights const& heights, std::vector<Object> const& objects, Facts& facts);
            void Run();

        private:
            int const m_tileX, m_tileY;
            CellHeights const& m_heights;
            Facts& m_facts;
            std::vector<std::vector<Face>> m_faces;         // by object
            std::vector<Patch> m_open;                      // still to be looked at

            void Open(int row, int column, int size, std::vector<Thing> const& things);
            bool IsToDivide(Patch const& patch) const;
            void Conclude(Patch const& patch);
    };
}

// Whether a triangle is clearly beside a space, by planes that the boxes know nothing of: its own and the upright ones
// through its edges. The margin is far more than the thickness and the rounding of a clipping.
static bool IsBeside(Vec3 const (&corners)[3], Box const& space)
{
    double const margin = 0.1;
    double const halfX = (double(space.high.x) - space.low.x) * 0.5 + margin;
    double const halfY = (double(space.high.y) - space.low.y) * 0.5 + margin;
    double const halfZ = (double(space.high.z) - space.low.z) * 0.5 + margin;
    double x[3], y[3], z[3];                                // from the middle of the space
    for (int i = 0; i < 3; ++i)
    {
        x[i] = corners[i].x - (double(space.low.x) + space.high.x) * 0.5;
        y[i] = corners[i].y - (double(space.low.y) + space.high.y) * 0.5;
        z[i] = corners[i].z - (double(space.low.z) + space.high.z) * 0.5;
    }
    for (int i = 0; i < 3; ++i)
    {
        int const next = (i + 1) % 3, other = (i + 2) % 3;
        double const acrossX = y[next] - y[i], acrossY = x[i] - x[next];
        double const atEdge = acrossX * x[i] + acrossY * y[i], atOther = acrossX * x[other] + acrossY * y[other];
        double const reach = std::fabs(acrossX) * halfX + std::fabs(acrossY) * halfY;
        if (std::min(atEdge, atOther) > reach || std::max(atEdge, atOther) < -reach)
            return true;
    }
    double const abX = x[1] - x[0], abY = y[1] - y[0], abZ = z[1] - z[0];
    double const acX = x[2] - x[0], acY = y[2] - y[0], acZ = z[2] - z[0];
    double const normalX = abY * acZ - abZ * acY, normalY = abZ * acX - abX * acZ, normalZ = abX * acY - abY * acX;
    return std::fabs(normalX * x[0] + normalY * y[0] + normalZ * z[0])
        > std::fabs(normalX) * halfX + std::fabs(normalY) * halfY + std::fabs(normalZ) * halfZ;
}

// Whether there is a part of an object in a space that is in the way
static bool IsInTheWay(Thing const& thing, Box const& space)
{
    return std::any_of(thing.faces.begin(), thing.faces.end(), [&](Face const* face)
    {
        if (!face->bounds.Overlaps(space) || IsBeside(face->corners, space))
            return false;
        Outline part(face->corners, face->corners + 3);
        if (!KeepInside(part, space))
            return false;
        return thing.object->building || BoxAround(part).high.z - space.low.z >= DOODAD_IN_THE_WAY;
    });
}

static bool IsUpward(Vec3 const& a, Vec3 const& b, Vec3 const& c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0.0f;
}

// At which share of a line it goes through the plane of a triangle. Two triangles can lie in one place, and the last bit
// then says which is met first. So every step is rounded as it has to be: lengths in double, and not the same sum twice.
static float ShareToPlane(Vec3 const& a, Vec3 const& b, Vec3 const& c, Vec3 const& from, Vec3 const& to)
{
    Plane plane;
    plane.normal = Cross(a, b, c);
    double squares = 0.0;
    for (int axis = X; axis <= Z; ++axis)
        squares += double(plane.normal[axis]) * plane.normal[axis];
    plane.normal = plane.normal * float(1.0 / std::sqrt(squares));
    plane.offset = -Dot<X>(plane.normal, a);

    float const over = Dot<Z>(plane.normal, from) + plane.offset;
    float const under = Dot<Y>(plane.normal, to) + plane.offset;
    return over / (over - under);
}

// MeetsTriangle() for the way (0, 0, up). All that is left out there are products with 0, so the sums are the same.
static bool IsUnderTriangle(Vec3 const& from, float up, Vec3 const& a, Vec3 const& b, Vec3 const& c, float slack)
{
    float const abX = b.x - a.x, abY = b.y - a.y;
    float const pX = -(up * (c.y - a.y)), pY = up * (c.x - a.x);
    float const determinant = abY * pY + abX * pX;
    if (std::fabs(double(determinant)) < 0.000001)
        return false;

    float const inverse = 1.0f / determinant;
    float const sX = from.x - a.x, sY = from.y - a.y;
    float const u = (sY * pY + sX * pX) * inverse;
    if (u < -slack || u > slack + 1.0f)
        return false;
    float const v = up * (sX * abY - sY * abX) * inverse;
    return !(v < -slack || u + v > slack + 1.0f);
}

// Looks straight up from a point at the first face of a building. True if that turns its back. Nothing under the open sky
static nonstd::optional<bool> SeesBackOfBuilding(Object const& object, Vec3 const& from)
{
    Placement const& place = object.place;
    Vec3 const foot = place.ToModelForRoof(from);
    Vec3 const sky = place.ToModelForRoof({ from.x, from.y, from.z + SKY });
    nonstd::optional<bool> isBack;
    float nearest = 1.0f;
    Vec3 const up = place.UpInModel();
    bool const isUpright = up.x == 0.0f && up.y == 0.0f;    // most buildings do not lean
    std::vector<uint16_t> rooms, candidates, known;
    object.building->roomMap.Find(foot, sky, rooms);
    for (uint16_t number : rooms)
    {
        Room const& room = object.building->rooms[number];
        room.Query(foot, sky, candidates);
        // Of two that are equally near the later one counts, by where each is mentioned first.
        known.clear();
        for (uint16_t triangle : candidates)
        {
            Vec3 const& a = room.Corner(triangle, 0);
            Vec3 const& b = room.Corner(triangle, 1);
            Vec3 const& c = room.Corner(triangle, 2);
            float unused;
            if (isUpright ? !IsUnderTriangle(foot, up.z, a, b, c, Limits::SLACK_WMO) : !MeetsTriangle(foot, up, a, b, c, Limits::SLACK_WMO, unused))
                continue;
            if (std::find(known.begin(), known.end(), triangle) != known.end())
                continue;
            known.push_back(triangle);
            float const share = ShareToPlane(a, b, c, foot, sky);
            if (share >= 0.0f && share <= nearest)
            {
                nearest = share;
                isBack = IsUpward(a, b, c);
            }
        }
    }
    return isBack;
}

static nonstd::optional<bool> SeesBackOfDoodad(Thing const& thing, Vec3 const& from)
{
    // The sums go as if the height were the second number, which it is in an ADT.
    auto const turned = [](Vec3 const& p) { return Vec3(p.y, p.z, p.x); };
    nonstd::optional<bool> isBack;
    float nearest = SKY;
    for (Face const* face : thing.faces)
    {
        Vec3 const& a = face->corners[0];
        Vec3 const& b = face->corners[1];
        Vec3 const& c = face->corners[2];
        float way;
        if (MeetsTriangle(turned(from), { 0.0f, 1.0f, 0.0f }, turned(a), turned(b), turned(c), Limits::SLACK_DOODAD, way) && way > 0.0f && way < nearest)
        {
            nearest = way;
            isBack = IsUpward(a, b, c);
        }
    }
    return isBack;
}

// Whether a place is inside an object: looking up from the ground there, one sees a face from behind.
static bool IsInside(Thing const& thing, Box const& space)
{
    // A bridge far overhead does not count, nor does a cave far below.
    Object const& object = *thing.object;
    Box const extent = object.building ? object.drawn : object.place.ToWorld(object.doodad->solid);
    if (extent.low.z > space.high.z || extent.high.z < space.low.z || (object.building && !extent.OverlapsFlat(space)))
        return false;
    Vec3 const middle = space.Middle();
    Vec3 const ground(middle.x, middle.y, space.low.z);
    nonstd::optional<bool> const isBack = object.building ? SeesBackOfBuilding(object, ground) : SeesBackOfDoodad(thing, ground);
    return isBack && *isBack;
}

CoverStudy::CoverStudy(int x, int y, CellHeights const& heights, std::vector<Object> const& objects, Facts& facts)
    : m_tileX(x), m_tileY(y), m_heights(heights), m_facts(facts), m_faces(objects.size())
{
    std::vector<std::vector<Thing>> perChunk(CHUNKS * CHUNKS);
    for (size_t i = 0; i < objects.size(); ++i)
    {
        Object const& object = objects[i];
        std::vector<Face>& faces = m_faces[i];
        auto const add = [&](Vec3 const& a, Vec3 const& b, Vec3 const& c)
        {
            faces.push_back({ { a, b, c }, {} });
            faces.back().bounds = BoxAround(faces.back().corners);
        };
        if (object.building)
        {
            for (Room const& room : object.building->rooms)
                for (uint16_t triangle : room.solid)
                    add(object.place.ToWorld<X, X>(room.Corner(triangle, 0)), object.place.ToWorld<X, X>(room.Corner(triangle, 1)),
                        object.place.ToWorld<X, X>(room.Corner(triangle, 2)));
        }
        else if (!object.doodad->IsSlim())
        {
            std::vector<Vec3> const& points = object.doodad->points;
            for (Triangle const& triangle : object.doodad->triangles)
                add(object.place.ToWorld<Z, X>(points[triangle.corners[0]]), object.place.ToWorld<Z, X>(points[triangle.corners[1]]),
                    object.place.ToWorld<Z, X>(points[triangle.corners[2]]));
        }

        // One can be inside a building without a face near, so that is noted down everywhere.
        if (object.building)
            for (std::vector<Thing>& things : perChunk)
                things.push_back({ &object, {} });
        float const perYard = CHUNKS / TILE_YARDS;
        for (Face const& face : faces)
        {
            Box const reach = face.bounds.Grown(0.2f);
            auto const first = [=](float position, int tile) { return std::max(int(std::floor((position - TileEnds(tile).first) * perYard)), 0); };
            auto const last = [=](float position, int tile) { return std::min(int(std::floor((position - TileEnds(tile).first) * perYard)), CHUNKS - 1); };
            for (int row = first(reach.low.x, y); row <= last(reach.high.x, y); ++row)
                for (int column = first(reach.low.y, x); column <= last(reach.high.y, x); ++column)
                {
                    std::vector<Thing>& things = perChunk[row * CHUNKS + column];
                    if (things.empty() || things.back().object != &object)
                        things.push_back({ &object, {} });
                    things.back().faces.push_back(&face);
                }
        }
    }
    for (int i = 0; i < CHUNKS * CHUNKS; ++i)
        Open(i / CHUNKS * CELLS_PER_CHUNK, i % CHUNKS * CELLS_PER_CHUNK, CELLS_PER_CHUNK, perChunk[i]);
}

// Puts a square on the list, with those of the things that matter there.
void CoverStudy::Open(int row, int column, int size, std::vector<Thing> const& things)
{
    Patch patch = { row, column, size, {}, {} };
    Box& space = patch.space;
    std::tie(space.low.x, space.high.x) = CellSpan(m_tileY, row, size);
    std::tie(space.low.y, space.high.y) = CellSpan(m_tileX, column, size);
    for (int r = row; r < row + size; ++r)
        for (int c = column; c < column + size; ++c)
        {
            space.low.z = std::min(space.low.z, m_heights.At(r, c));
            space.high.z = std::max(space.high.z, m_heights.At(r, c));
        }
    space.high.z += Limits::HEADROOM;

    for (Thing const& thing : things)
    {
        bool const isBuilding = thing.object->building != nullptr;
        Thing near = { thing.object, {} };
        // The top of a doodad counts from any height, one may be inside.
        for (Face const* face : thing.faces)
            if (face->bounds.OverlapsFlat(space) && face->bounds.high.z >= space.low.z && (!isBuilding || face->bounds.low.z <= space.high.z))
                near.faces.push_back(face);
        if (!near.faces.empty() || (isBuilding && thing.object->drawn.OverlapsFlat(space)))
            patch.things.push_back(std::move(near));
    }
    if (size == 1 || !patch.things.empty())
        m_open.push_back(std::move(patch));
}

void CoverStudy::Run()
{
    while (!m_open.empty())
    {
        Patch const patch = std::move(m_open.back());
        m_open.pop_back();
        if (patch.size == 1)
            Conclude(patch);
        else if (IsToDivide(patch))
            for (int row : { patch.row, patch.row + patch.size / 2 })
                for (int column : { patch.column, patch.column + patch.size / 2 })
                    Open(row, column, patch.size / 2, patch.things);
    }
}

bool CoverStudy::IsToDivide(Patch const& patch) const
{
    bool isAllDeep = true, isAnyDeep = false, isAnySteep = false;
    for (int row = patch.row; row < patch.row + patch.size; ++row)
        for (int column = patch.column; column < patch.column + patch.size; ++column)
        {
            CellFacts const& cell = m_facts.At(row, column);
            isAllDeep &= cell.isDeep;
            isAnyDeep |= cell.isDeep;
            isAnySteep |= cell.isSteepNearby;
        }
    // The last division needs a better reason than the ground, and in the water a better one than a wall.
    bool const isLast = patch.size == 2;
    if (!isLast && (isAnyDeep || isAnySteep))
        return true;
    return std::any_of(patch.things.begin(), patch.things.end(), [&](Thing const& thing)
    {
        bool const isIdle = isLast && isAllDeep && thing.object->building;
        return (!isIdle && IsInTheWay(thing, patch.space)) || IsInside(thing, patch.space);
    });
}

void CoverStudy::Conclude(Patch const& patch)
{
    CellFacts& cell = m_facts.At(patch.row, patch.column);
    cell.isJudgedAlone = true;
    for (Thing const& thing : patch.things)
    {
        bool& isCovered = thing.object->building ? cell.isClosed : cell.isAtDoodad;
        bool const isSwimmer = cell.isDeep && thing.object->building;   // can go along a wall
        isCovered = isCovered || (!isSwimmer && IsInTheWay(thing, patch.space)) || IsInside(thing, patch.space);
    }
}

// ---- The tree

// Cells are judged in blocks of four, unless there is something special about one of them.
static void JudgeCells(Facts const& facts, Traits& traits)
{
    for (int row = 0; row < CELL_SIDE; ++row)
        for (int column = 0; column < CELL_SIDE; ++column)
        {
            bool isAlone = false, isAllDeep = true;
            for (int r : { row & ~1, row | 1 })
                for (int c : { column & ~1, column | 1 })
                {
                    CellFacts const& cell = facts.At(r, c);
                    isAlone |= cell.isJudgedAlone || cell.isAtDoodad || cell.isClosed;
                    isAllDeep &= cell.isDeep;
                }

            CellFacts const& cell = facts.At(row, column);
            bool const isSwum = isAlone ? cell.isDeep : isAllDeep;
            bool const isSteep = isAlone ? cell.isSteep : cell.isSteepNearby;
            uint8_t result;
            if (isSwum)
                result = CELL_SWIM | (cell.isClosed ? CELL_CLOSED : cell.isAtDoodad ? CELL_BESIDE_DOODAD : 0);
            else
                result = cell.isClosed || cell.isAtDoodad ? CELL_CLOSED : isSteep ? CELL_TOO_STEEP : CELL_WALK;
            traits.At(row, column) = result | CELL_LEAF;
        }
}

namespace
{
    // Says of any square whether all its cells are alike. It is put together from below: of squares of 2, 4, 8 cells ...
    class Likeness
    {
        public:
            explicit Likeness(Traits const& traits)
            {
                std::vector<uint8_t> finer;
                for (int row = 0; row < CELL_SIDE; ++row)
                    for (int column = 0; column < CELL_SIDE; ++column)
                        finer.push_back(traits.At(row, column));
                m_bySize[1] = finer;
                for (int size = 2; size <= CELLS_PER_CHUNK; size *= 2)
                {
                    int const side = CELL_SIDE / size;
                    std::vector<uint8_t> coarse;
                    for (int i = 0; i < side * side; ++i)
                    {
                        size_t const at = size_t(i / side) * 2 * side * 2 + i % side * 2;
                        uint8_t const first = finer[at];
                        bool const isAlike = first == finer[at + 1] && first == finer[at + side * 2] && first == finer[at + side * 2 + 1];
                        coarse.push_back(isAlike ? first : 0);
                    }
                    finer = coarse;
                    m_bySize[size] = std::move(coarse);
                }
            }

            // The traits that they have in common, or 0
            uint8_t Of(int row, int column, int size) const { return m_bySize.at(size)[size_t(row / size) * (CELL_SIDE / size) + column / size]; }

        private:
            std::map<int, std::vector<uint8_t>> m_bySize;
    };
}

// A square's liquid is as high as that of its quads is on average.
static float MeanLiquid(Terrain const& terrain, int row, int column, int size)
{
    int const side = std::max(size / CELLS_PER_QUAD, 1);
    float sum = 0.0f;
    for (int i = 0; i < side * side; ++i)
        sum += terrain.quads.At(row / CELLS_PER_QUAD + i / side, column / CELLS_PER_QUAD + i % side).liquidLevel;
    return sum / float(side * side);
}

static void Plant(GroundTree& tree, uint32_t number, Likeness const& likeness, Terrain const* terrain, int row, int column, int size)
{
    if (uint8_t const traits = likeness.Of(row, column, size))
    {
        GroundNode& node = tree.nodes[number];
        node.traits = traits;
        node.size = uint16_t(size);
        node.row = uint16_t(row);
        node.column = uint16_t(column);
        if (traits & CELL_SWIM)
            node.liquidLevel = MeanLiquid(*terrain, row, column, size);
        tree.leaves.push_back(number);
        return;
    }

    int const half = size / 2;
    std::pair<int, int> const corners[4] = { { row, column }, { row, column + half }, { row + half, column + half }, { row + half, column } };
    for (int i = 0; i < 4; ++i)
    {
        uint32_t const child = uint32_t(tree.nodes.size());
        tree.nodes.emplace_back();
        tree.nodes[number].children[i] = child;
        Plant(tree, child, likeness, terrain, corners[i].first, corners[i].second, half);
    }
}

static GroundTree PlantTree(Terrain const* terrain, Traits const& traits)
{
    Likeness const likeness(traits);
    GroundTree tree;
    tree.nodes.resize(CHUNKS * CHUNKS);
    for (uint32_t i = 0; i < CHUNKS * CHUNKS; ++i)
        Plant(tree, i, likeness, terrain, int(i) / CHUNKS * CELLS_PER_CHUNK, int(i) % CHUNKS * CELLS_PER_CHUNK, CELLS_PER_CHUNK);
    return tree;
}

GroundTree Pathing::MakeGroundTree(int x, int y, Terrain const& terrain, CellHeights const& heights, std::vector<Object> const& objects)
{
    Facts facts;
    StudyTerrain(x, y, terrain, heights, facts);
    CoverStudy(x, y, heights, objects, facts).Run();
    Traits traits;
    JudgeCells(facts, traits);
    return PlantTree(&terrain, traits);
}

GroundTree Pathing::MakeEmptyTree()
{
    Traits traits;
    for (int i = 0; i < CELL_SIDE * CELL_SIDE; ++i)
        traits.At(i / CELL_SIDE, i % CELL_SIDE) = CELL_LEAF | CELL_CLOSED;
    return PlantTree(nullptr, traits);
}
