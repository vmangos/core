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

#include "Output.h"
#include <map>
#include "Limits.h"
#include "Links.h"

using namespace Pathing;

static uint32_t const VERSION_TILE = 0x3010;
static uint32_t const VERSION_MODEL = 0x30;
static size_t const MOST_LINKS = 255;                       // of a floor, whose row has a byte for that

uint32_t Pathing::PackTile(int x, int y)
{
    return 0xFFFF0000 | uint32_t(y) << 8 | uint32_t(x);
}

// 8 bytes: the tile, 30 bits for the number of a floor, 2 bits that are always 2
static void WriteTarget(Writer& out, uint32_t tile, uint32_t floor)
{
    out.U32(tile);
    out.U32(floor | 2u << 30);
}

static void WriteVectors(Writer& out, std::vector<Vec3> const& vectors)
{
    for (Vec3 const& v : vectors)
        out.Vector(v);
}

static void WriteNumbers(Writer& out, std::vector<uint32_t> const& numbers)
{
    for (uint32_t number : numbers)
        out.U32(number);
}

// Of the liquid, or else of the building itself
static float HeightInFile(Floor const& floor)
{
    if (floor.IsSubmerged())
        return floor.source.liquidLevel;
    Object const* const object = floor.source.object;
    return object && object->building ? object->place.GetPosition().z : 0.0f;
}

// The chunks that both kinds have
static void WriteFloors(Writer& out, FloorSet& set, Box const& area)
{
    struct IsBefore
    {
        bool operator()(Vec3 const& a, Vec3 const& b) const { return std::tie(a.x, a.y, a.z) < std::tie(b.x, b.y, b.z); }
    };
    std::map<Vec3, uint32_t, IsBefore> known;
    std::vector<Vec3> corners;
    std::vector<uint32_t> cornerNumbers, openingNumbers;
    PointNumbers openings(set.Index()), crossings(set.Index());
    Writer links, floors;                                   // for now only to collect them
    uint32_t linkTotal = 0;

    for (Floor const& floor : set.All())
    {
        uint32_t const linksWritten = uint32_t(std::min<size_t>(floor.links.size(), MOST_LINKS));
        floors.U8(floor.source.traits);
        floors.U8(uint32_t(floor.result.corners.size()));
        floors.U8(linksWritten);
        floors.U8(0);
        floors.Vector(floor.result.plane.normal);
        floors.F32(floor.result.plane.offset);
        floors.U32(uint32_t(cornerNumbers.size()));
        floors.U32(linkTotal);
        floors.F32(HeightInFile(floor));

        for (Vec3 const& corner : floor.result.corners)
        {
            auto const entry = known.emplace(corner, uint32_t(corners.size()));
            if (entry.second)
                corners.push_back(corner);
            cornerNumbers.push_back(entry.first->second);
        }

        std::vector<Vec3> ways, frames;
        for (uint32_t i = 0; i < linksWritten; ++i)
        {
            FloorLink const& link = floor.links[i];
            ways.push_back(CrossingPoint(floor, link));
            frames.insert(frames.end(), link.opening.begin(), link.opening.end());
        }
        std::vector<uint32_t> const& wayNumbers = crossings.Of(floor, ways);
        size_t nextOpening = openingNumbers.size();
        std::vector<uint32_t> const& frameNumbers = openings.Of(floor, frames);
        openingNumbers.insert(openingNumbers.end(), frameNumbers.begin(), frameNumbers.end());
        for (uint32_t i = 0; i < linksWritten; ++i)
        {
            FloorLink const& link = floor.links[i];
            size_t const size = link.opening.size();
            links.U8(link.kind | (link.isStepped ? LINK_STEPPED : 0));
            links.U8(uint32_t(link.edge));
            links.U16(0);
            links.U32(wayNumbers[i]);
            links.U32((uint32_t(size ? nextOpening : 0xFFFFFF) & 0xFFFFFF) | uint32_t(size) << 24);
            WriteTarget(links, link.to->source.tile, link.to->result.number);
            nextOpening += size;
        }
        linkTotal += linksWritten;
    }

    // How large it is, in whole yards, with the height in the second place
    out.Chunk("MSHD", [&]
    {
        Vec3 const size = area.high - area.low;
        for (float side : { size.y, size.z, size.x })
            out.U32(uint32_t(int32_t(side) + 1));
        for (int i = 0; i < 5; ++i)
            out.U32(0);
    });
    out.Chunk("MSPV", [&] { WriteVectors(out, openings.Places()); });
    out.Chunk("MSPI", [&] { WriteNumbers(out, openingNumbers); });
    // The middle of each floor, then where the links cross
    out.Chunk("MSCN", [&]
    {
        for (Floor const& floor : set.All())
            out.Vector(floor.result.middle);
        WriteVectors(out, crossings.Places());
    });
    out.Chunk("MSLK", [&] { out.Raw(links.GetBytes()); });
    out.Chunk("MSVT", [&] { WriteVectors(out, corners); });
    out.Chunk("MSVI", [&] { WriteNumbers(out, cornerNumbers); });
    out.Chunk("MSUR", [&] { out.Raw(floors.GetBytes()); });
}

nonstd::optional<Bytes> Pathing::WriteTileFile(int x, int y, FloorSet& floors, Box const& area, GroundTree& tree, std::vector<Foothold> const& footholds)
{
    if (footholds.size() > 0xFFFF)                          // a cell has 16 bits for the first one of its own
        return nonstd::nullopt;

    Writer out;
    out.Chunk("MVER", [&] { out.U32(VERSION_TILE); });
    out.Chunk("MPRL", [&]
    {
        uint32_t written = 0;
        for (Foothold const& foothold : footholds)
        {
            GroundNode& node = tree.nodes[foothold.node];
            if (!node.contacts)
                node.contactsFrom = written;
            if (node.contacts == 0xFF)
                continue;
            ++node.contacts;
            ++written;
            WriteTarget(out, PackTile(x, y), foothold.onto->result.number);
            out.Vector({ foothold.position.y, foothold.position.z, foothold.position.x });
            out.U32(foothold.edge ? *foothold.edge : 0x3FFFFFFF);
        }
    });
    out.Chunk("MPRR", [&]
    {
        for (GroundNode const& node : tree.nodes)
        {
            if (!node.traits)
            {
                for (uint32_t child : node.children)
                    out.U32(child);
                continue;
            }
            out.U16(node.contactsFrom);
            out.U8(node.contacts);
            out.U8(node.traits);
            // In quarters of a yard, or none
            out.U16(uint16_t(node.traits & CELL_SWIM ? int32_t(node.liquidLevel * 4.0f) : -1));
            out.U16(0);
            out.U16(node.column);
            out.U16(node.row);
            out.U16(node.column + node.size - 1u);
            out.U16(node.row + node.size - 1u);
        }
    });
    // Buildings that can be destroyed came after 1.12. What is left of them is their number, and a state for "none".
    out.Chunk("MDBH", [&] { out.U32(0); });
    WriteFloors(out, floors, area);
    out.Chunk("MDOS", [&] { out.U32(0); out.U32(0); });
    out.Chunk("MDSF", [] { });
    return out.GetBytes();
}

Bytes Pathing::WriteModelFile(FloorSet& floors, Box const& area, uint32_t stamp)
{
    Writer out;
    out.Chunk("MVER", [&] { out.U32(VERSION_MODEL); });
    out.Chunk("MCRC", [&] { out.U32(stamp); });
    WriteFloors(out, floors, area);
    return out.GetBytes();
}

nonstd::optional<std::vector<ModelFloor>> Pathing::ReadModelFile(Bytes const& bytes, uint32_t stamp)
{
    View version, mark, corners, numbers, rows;
    if (!ForChunks(bytes, [&](std::string const& name, View chunk)
        {
            if (name == "MVER")
                version = chunk;
            else if (name == "MCRC")
                mark = chunk;
            else if (name == "MSVT")
                corners = chunk;
            else if (name == "MSVI")
                numbers = chunk;
            else if (name == "MSUR")
                rows = chunk;
        }))
        return nonstd::nullopt;
    if (version.U32(0) != VERSION_MODEL || mark.Size() != 4 || mark.U32(0) != stamp)
        return nonstd::nullopt;

    std::vector<ModelFloor> floors;
    for (size_t at = 0; at < rows.Size(); at += 32)
    {
        View const row = rows.From(at);
        size_t const first = row.U32(20), count = row.U8(1);
        if (!row.Has(0, 32) || !numbers.Has(first * 4, count * 4))
            return nonstd::nullopt;
        ModelFloor floor = { row.U8(0), row.F32(28), {} };
        for (size_t i = first; i < first + count; ++i)
        {
            size_t const corner = size_t(numbers.U32(i * 4)) * 12;
            if (!corners.Has(corner, 12))
                return nonstd::nullopt;
            floor.corners.push_back(corners.Vector(corner));
        }
        floors.push_back(std::move(floor));
    }
    return floors;
}
