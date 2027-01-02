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

// Where one can step from the ground onto a floor
#ifndef PATHING_FOOTHOLDS_H
#define PATHING_FOOTHOLDS_H

#include "Floors.h"
#include "Ground.h"

namespace Pathing
{
    // Once a tile is finished, this is all of its ground that is still of use: one height after the other along its four
    // sides, where steps from the next tile can end.
    class SideHeights
    {
        public:
            explicit SideHeights(CellHeights const& heights);
            // For a cell at a side
            float At(int row, int column) const { return m_heights[PlaceOf(row, column)]; }

        private:
            std::vector<float> m_heights;

            static size_t PlaceOf(int row, int column);
    };

    // The ground as far as steps go: a tile, and one cell more on each side
    struct GroundAround
    {
        CellHeights const& own;
        SideHeights const* sides[9];                        // of the tiles from north-west to south-east, if the map has them

        float At(int row, int column) const;
    };

    // A place where the ground and a floor meet
    struct Foothold
    {
        Vec3 position;
        Floor const* onto;
        nonstd::optional<uint32_t> edge;                               // of the floor, if one steps over it there
        uint32_t node;                                      // of the tree, a leaf
    };

    // Leaf by leaf, those of one leaf by the numbers of their floors
    std::vector<Foothold> FindFootholds(int x, int y, GroundTree const& tree, GroundAround const& ground, FloorSet const& floors, Sight const& isHidden);
}

#endif
