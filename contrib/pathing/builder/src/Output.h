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

// The files that are made: a PM4 for a tile, a PD4 for a building. They are chunks like the client's files; what is in
// each is written down in Output.cpp.
#ifndef PATHING_OUTPUT_H
#define PATHING_OUTPUT_H

#include "Floors.h"
#include "Footholds.h"
#include "Ground.h"

namespace Pathing
{
    // tree: gets the footholds that go with its leaves
    nonstd::optional<Bytes> WriteTileFile(int x, int y, FloorSet& floors, Box const& area, GroundTree& tree, std::vector<Foothold> const& footholds);

    // stamp: says what it was made from
    Bytes WriteModelFile(FloorSet& floors, Box const& area, uint32_t stamp);
    // The floors, when it is whole and has the stamp
    nonstd::optional<std::vector<ModelFloor>> ReadModelFile(Bytes const& bytes, uint32_t stamp);

    // How links name a tile
    uint32_t PackTile(int x, int y);
}

#endif
