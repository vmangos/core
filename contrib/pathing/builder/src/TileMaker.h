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

// Puts the parts together, for a building and for a tile
#ifndef PATHING_TILE_MAKER_H
#define PATHING_TILE_MAKER_H

#include "Footholds.h"
#include "Ground.h"
#include "MapFiles.h"
#include "Objects.h"

namespace Pathing
{
    // Fills in a building's floors: those in its PD4, if its stamp is right, else it makes them and the file.
    // steepest: for a triangle of the building
    void MakeBuildingFloors(Building& building, FileStore& files, float steepest);

    // The constructor makes the floors, alone. Finish() needs the floors of the neighbors, for the links across the border.
    class TileMaker
    {
        public:
            // The tile of an ADT
            TileMaker(int x, int y, TileFile&& file, ModelStore& models);
            // Where the map is a single building
            TileMaker(int x, int y, Object const& building);
            TileMaker(TileMaker const&) = delete;

            typedef std::array<TileMaker const*, 9> Around;  // north-west to south-east, this one in the middle; the map may lack some
            // Nothing when there is more in it than the file can hold
            nonstd::optional<Bytes> Finish(Around const& around);

            size_t CountFloors() const { return m_set->All().size(); }
            bool IsOverfull() const { return m_set->Index().WasOverrun(); }

        private:
            int const m_tileX, m_tileY;
            std::vector<Object> m_standing;
            Box m_area;
            std::unique_ptr<FloorSet> m_set;
            std::unique_ptr<Terrain> m_relief;
            std::unique_ptr<CellHeights> m_heights;
            std::unique_ptr<SideHeights> m_sides;

            void BuildFloors();
            void Accept(Floor&& floor);
            void AcceptAllOf(Object const& object);
            bool CutToTile(Outline& polygon) const;
    };

    Placement PlaceOf(Spawn const& spawn);
}

#endif
