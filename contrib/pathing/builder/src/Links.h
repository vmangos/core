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

// The ways between floors
#ifndef PATHING_LINKS_H
#define PATHING_LINKS_H

#include "Floors.h"
#include "Objects.h"

namespace Pathing
{
    // guests: floors of other tiles, close by. Links may lead there, but none are made for them: those go into another file.
    void LinkFloors(FloorSet& set, std::vector<Floor*> const& guests, Sight const& isHidden);

    // Where a unit crosses over
    Vec3 CrossingPoint(Floor const& floor, FloorLink const& link);
}

#endif
