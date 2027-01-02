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

#include "MapFiles.h"

using namespace Pathing;

std::string Pathing::TilePath(std::string const& map, int x, int y, char const* extension, int digits)
{
    char numbers[48];
    snprintf(numbers, sizeof(numbers), "_%0*d_%0*d%s", digits, x, digits, y, extension);
    return "World\\Maps\\" + map + "\\" + map + numbers;
}

// The client has the models under another extension than the maps say.
static std::string CleanName(std::string name)
{
    std::replace(name.begin(), name.end(), '/', '\\');
    size_t const dot = name.rfind('.');
    if (dot == std::string::npos || name.size() > 255)
        return std::string();
    std::string const extension = Lower(name.substr(dot));
    return extension == ".mdx" || extension == ".mdl" ? name.substr(0, dot) + ".m2" : name;
}

static Spawn ReadBuilding(View row)
{
    Spawn spawn;
    spawn.id = row.U32(4);
    spawn.position = row.Vector(8);
    spawn.rotation = row.Vector(20);
    Box const box = row.Bounds(32);
    spawn.extents = { { box.low.z, box.low.x, box.low.y }, { box.high.z, box.high.x, box.high.y } };
    return spawn;
}

static Spawn ReadDoodad(View row)
{
    Spawn spawn;
    spawn.id = row.U32(4);
    spawn.position = row.Vector(8);
    spawn.rotation = row.Vector(20);
    spawn.scale = row.U16(32);
    return spawn;
}

namespace
{
    // One kind of objects: the rows, and two tables to get from a row to a name
    struct SpawnChunks
    {
        View names, offsets, rows;

        bool Read(size_t rowSize, Spawn (&read)(View), std::vector<Spawn>& spawns) const
        {
            for (size_t at = 0; at + rowSize <= rows.Size(); at += rowSize)
            {
                size_t const nameAt = size_t(rows.U32(at)) * 4;
                spawns.push_back(read(rows.From(at)));
                if (offsets.Has(nameAt, 4))
                    spawns.back().name = CleanName(names.Text(offsets.U32(nameAt)));
                if (spawns.back().name.empty())
                    return false;
            }
            return true;
        }
    };
}

// Sets the liquid of a chunk's quads. False if there are no data where the flags say so
static bool ReadLiquid(View chunk, uint32_t flags, Terrain& terrain, int topRow, int leftColumn)
{
    if (chunk.U32(0x64) <= 8)
        return true;

    // There is a layer for each kind of liquid: two heights, then 9 x 9 corners of 8 bytes, 8 x 8 quads of one byte and a rest.
    size_t const layerBytes = 804, firstCorner = 8, firstQuad = 656;
    size_t at = chunk.U32(0x60);
    std::vector<std::pair<uint32_t, View>> layers;
    for (uint32_t kind = 0; kind < 4; ++kind)
        if (flags >> (2 + kind) & 1)
        {
            if (!chunk.Has(at, layerBytes))
                return false;
            layers.insert(layers.begin(), { kind, chunk.From(at) });
            at += layerBytes;
        }

    // A corner belongs to the quad on its lower right, if there is one. The last layer that has liquid there counts.
    auto const levelAt = [&](int row, int column) -> nonstd::optional<float>
    {
        for (std::pair<uint32_t, View> const& layer : layers)
        {
            uint32_t const use = layer.second.U8(firstQuad + std::min(row, 7) * 8 + std::min(column, 7)) & 0xF;
            if (use != 0xF && (use & 3) == layer.first)
                return layer.second.F32(firstCorner + (row * 9 + column) * 8 + 4);
        }
        return nonstd::nullopt;
    };
    for (int i = 0; !layers.empty() && i < 64; ++i)
    {
        int const row = i / 8, column = i % 8;
        float sum = 0.0f;
        int count = 0;
        for (nonstd::optional<float> const& level : { levelAt(row, column), levelAt(row, column + 1), levelAt(row + 1, column), levelAt(row + 1, column + 1) })
            if (level)
            {
                sum += *level;
                ++count;
            }
        Terrain::Quad& quad = terrain.quads.At(topRow + row, leftColumn + column);
        quad.isWet = count > 0;
        if (count)
            quad.liquidLevel = sum / float(count);
    }
    return true;
}

// An error, or null
static char const* ReadChunk(View chunk, Terrain& terrain, int topRow, int leftColumn)
{
    size_t const headBytes = 0x80;
    if (!chunk.Has(0, headBytes))
        return "is cut off";

    // Not ForChunks(): the sizes cannot be trusted any more once the heights are past.
    View heights = chunk.From(headBytes);
    while (heights.Has(0, 8) && heights.U32(0) != 0x4D435654)   // MCVT
        heights = heights.From(8 + size_t(heights.U32(4)));
    if (!heights.Has(8, 145 * 4) || heights.U32(4) < 145 * 4)
        return "lacks its height map";

    uint32_t const flags = chunk.U32(0);
    uint32_t const holes = chunk.U16(0x3C);
    float const base = chunk.F32(0x70);
    // Nine corners, then the eight centers between them and the next nine
    for (int row = 0; row < 9; ++row)
        for (int column = 0; column < 9; ++column)
        {
            terrain.corners.At(topRow + row, leftColumn + column) = heights.F32(8 + (row * 17 + column) * 4) + base;
            if (row == 8 || column == 8)
                continue;
            Terrain::Quad& quad = terrain.quads.At(topRow + row, leftColumn + column);
            quad.center = heights.F32(8 + (row * 17 + 9 + column) * 4) + base;
            quad.isBlocked = (flags & 0x2) || (holes >> (row / 2 * 4 + column / 2) & 1);
        }

    return ReadLiquid(chunk, flags, terrain, topRow, leftColumn) ? nullptr : "says it has water, but it has no data for it";
}

bool TileFile::Parse(FileStore const& files, std::string const& name, Bytes const& bytes)
{
    std::vector<View> chunks;
    SpawnChunks doodadChunks, buildingChunks;
    bool isGood = ForChunks(bytes, [&](std::string const& chunkName, View chunk)
    {
        if (chunkName == "MCNK")
            chunks.push_back(chunk);
        else if (chunkName == "MMDX")
            doodadChunks.names = chunk;
        else if (chunkName == "MMID")
            doodadChunks.offsets = chunk;
        else if (chunkName == "MDDF")
            doodadChunks.rows = chunk;
        else if (chunkName == "MWMO")
            buildingChunks.names = chunk;
        else if (chunkName == "MWID")
            buildingChunks.offsets = chunk;
        else if (chunkName == "MODF")
            buildingChunks.rows = chunk;
    });
    if (!isGood || chunks.size() != CHUNKS * CHUNKS)
    {
        files.Complain("%s: is damaged, or has the wrong format", name.c_str());
        return false;
    }
    if (!doodadChunks.Read(36, ReadDoodad, doodads) || !buildingChunks.Read(64, ReadBuilding, buildings))
    {
        files.Complain("%s: has an object without a name", name.c_str());
        return false;
    }

    // The position in their own headers is not reliable.
    for (int i = 0; i < CHUNKS * CHUNKS; ++i)
        if (char const* problem = ReadChunk(chunks[i], terrain, i / CHUNKS * 8, i % CHUNKS * 8))
        {
            files.Complain("%s: chunk %d %s", name.c_str(), i, problem);
            return false;
        }

    Checksum sum;
    sum.Add(bytes);
    checksum = sum.Get();
    return true;
}

bool MapFile::Load(FileStore const& files, std::string const& map)
{
    std::string const name = "World\\Maps\\" + map + "\\" + map + ".wdt";
    nonstd::optional<Bytes> const bytes = files.Read(name);
    if (!bytes)
    {
        files.Complain("%s: is missing", name.c_str());
        return false;
    }

    View header, tiles, names, rows;
    bool const endsWell = ForChunks(*bytes, [&](std::string const& chunkName, View chunk)
    {
        if (chunkName == "MPHD")
            header = chunk;
        else if (chunkName == "MAIN")
            tiles = chunk;
        else if (chunkName == "MWMO")
            names = chunk;
        else if (chunkName == "MODF")
            rows = chunk;
    });
    if (!endsWell || !header.Size() || tiles.Size() < TILES * TILES * 8)
    {
        files.Complain("%s: is damaged, or has the wrong format", name.c_str());
        return false;
    }
    for (int y = 0; y < TILES; ++y)
        for (int x = 0; x < TILES; ++x)
            hasTile[y][x] = (tiles.U32(size_t(y * TILES + x) * 8) & 1) != 0;

    if (header.U32(0) & 1)
    {
        building = ReadBuilding(rows);
        building->name = CleanName(names.Text(0));
        if (rows.Size() < 64 || building->name.empty())
        {
            files.Complain("%s: has no building", name.c_str());
            return false;
        }
        // A WDT has its origin in the center, unlike an ADT.
        building->position.x += MAP_MIDDLE;
        building->position.z += MAP_MIDDLE;
    }

    Checksum sum;
    sum.Add(*bytes);
    checksum = sum.Get();
    return true;
}
