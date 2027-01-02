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

// A map's tiles as the 1.12 client has them: the WDT and the ADTs
#ifndef PATHING_MAP_FILES_H
#define PATHING_MAP_FILES_H

#include <array>
#include "Files.h"

namespace Pathing
{
    constexpr int TILES = 64;                               // a side of the map
    constexpr int CHUNKS = 16;                              // a side of a tile
    constexpr int QUADS = CHUNKS * 8;                       // a side of a tile: squares of the height map
    constexpr float TILE_YARDS = 533.33331f;
    constexpr float QUAD_YARDS = 4.1666665f;
    constexpr float MAP_MIDDLE = 17066.666f;

    // y goes to the east on a map, as the first number of a row; rows are [x] of a position, columns [y].
    template <class T, int Side>
    class Grid
    {
        public:
            T& At(int row, int column) { return m_values[size_t(row) * Side + column]; }
            T const& At(int row, int column) const { return m_values[size_t(row) * Side + column]; }

        private:
            std::vector<T> m_values = std::vector<T>(size_t(Side) * Side);
    };

    struct Terrain
    {
        struct Quad
        {
            float center = 0.0f;
            bool isBlocked = false;                         // a hole, or marked as impassable
            bool isWet = false;
            float liquidLevel = 0.0f;
        };

        Grid<float, QUADS + 1> corners;
        Grid<Quad, QUADS> quads;
    };

    // An object as the file has it
    struct Spawn
    {
        std::string name;                                   // .m2 or .wmo
        uint32_t id = 0;
        Vec3 position;
        Vec3 rotation;
        uint16_t scale = 1024;                              // doodads
        Box extents;                                        // buildings, in the order of positions in a PM4
    };

    struct TileFile
    {
        uint32_t checksum = 0;
        std::vector<Spawn> doodads;
        std::vector<Spawn> buildings;
        Terrain terrain;

        // Complains and returns false if it makes no sense
        bool Parse(FileStore const& files, std::string const& name, Bytes const& bytes);
    };

    struct MapFile
    {
        uint32_t checksum = 0;
        std::array<std::array<bool, TILES>, TILES> hasTile = {};    // [y][x]
        nonstd::optional<Spawn> building;                      // the whole map is this one

        bool Load(FileStore const& files, std::string const& map);
    };

    std::string TilePath(std::string const& map, int x, int y, char const* extension, int digits);
}

#endif
