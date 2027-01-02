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

// Models that stand in the world, and whether they are in the way
#ifndef PATHING_OBJECTS_H
#define PATHING_OBJECTS_H

#include <functional>
#include "Models.h"

namespace Pathing
{
    // All positions are in the frame of a PM4: the origin is a corner of the map, x leads south, y east, z up.
    struct Object
    {
        Placement place;
        uint32_t id = 0;                                    // the same where it reaches into another tile
        Box solid;                                          // round its solid triangles
        Box drawn;
        Doodad const* doodad = nullptr;                     // null for a building
        Building const* building = nullptr;                 // null for a doodad

        Object(Building const* source, Placement const& where, Box const& extents, uint32_t number);
        Object(Doodad const* source, Placement const& where, uint32_t number);
    };

    // Says of a line whether something solid is in the way. For one thread at a time
    typedef std::function<bool(Vec3 const& from, Vec3 const& to)> Sight;

    // By the walls of a building, for its own floors
    Sight SightInside(Building const& building);
    // By objects, each of them once
    Sight SightAmong(std::vector<Object const*> const& objects);
}

#endif
