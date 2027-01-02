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

// Divides the terrain into cells and says where one can walk or swim
#ifndef PATHING_GROUND_H
#define PATHING_GROUND_H

#include <memory>
#include <utility>
#include "MapFiles.h"
#include "Objects.h"

namespace Pathing
{
    constexpr int CELLS_PER_QUAD = 4;
    constexpr int CELLS_PER_CHUNK = 8 * CELLS_PER_QUAD;
    constexpr int CELL_SIDE = QUADS * CELLS_PER_QUAD;       // a side of a tile
    constexpr float CELL_YARDS = TILE_YARDS / CELL_SIDE;

    typedef Grid<float, CELL_SIDE> CellHeights;

    enum CellTraits : uint8_t                               // as in the file
    {
        CELL_LEAF = 0x01,                                   // all of them: 0 is a branch
        CELL_WALK = 0x02,
        CELL_TOO_STEEP = 0x04,
        CELL_SWIM = 0x08,
        CELL_CLOSED = 0x10,
        CELL_BESIDE_DOODAD = 0x20,                          // in the water, where one can still go
    };

    // Where a tile begins and ends. The end can differ from the beginning of the next one in the last bit.
    std::pair<float, float> TileEnds(int tile);

    // A square in the quadtree
    struct GroundNode
    {
        uint8_t traits = 0;                                 // 0 if it is divided
        uint16_t size = 0;                                  // in cells
        uint16_t row = 0, column = 0;
        float liquidLevel = 0.0f;                           // for CELL_SWIM
        uint32_t children[4] = {};                          // clockwise, seen in the file
        uint32_t contactsFrom = 0, contacts = 0;
    };

    struct GroundTree
    {
        std::vector<GroundNode> nodes;                      // those of the 256 chunks first
        std::vector<uint32_t> leaves;                       // the undivided ones, in the order in which they are found
    };

    // Where a square of cells is
    std::pair<float, float> CellSpan(int tile, int first, int size);

    std::unique_ptr<CellHeights> MakeCellHeights(Terrain const& terrain);
    GroundTree MakeGroundTree(int x, int y, Terrain const& terrain, CellHeights const& heights, std::vector<Object> const& objects);
    // Of a tile that has none: closed all over
    GroundTree MakeEmptyTree();
}

#endif
