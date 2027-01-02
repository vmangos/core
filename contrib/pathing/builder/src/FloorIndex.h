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


// Finds floors by where they are. Space is halved again and again at whole yards, always across its longest side. Places
// are numbered as they get their first floor, and a table has the numbers of each one's halves. Where a place lies is not
// kept: that follows from the way to it.
// What is found comes in the order of space, the low half first. The files depend on that order.
#ifndef PATHING_FLOOR_INDEX_H
#define PATHING_FLOOR_INDEX_H

#include <array>
#include <vector>
#include "Geometry.h"

namespace Pathing
{
    struct Floor;

    class FloorIndex
    {
        public:
            enum class Use { Model, Tile };                 // how fine it is

            struct Hit
            {
                uint32_t id;
                Floor* floor;
            };

            static constexpr uint32_t MOST_HITS = 4096;

            FloorIndex(Use use, Box const& area);

            // Ids count up from 0 and are not used again.
            uint32_t Insert(Floor* floor, Box const& box);
            void Erase(uint32_t id);
            // Gives a floor another box.
            void Update(uint32_t id, Box const& box);
            // Takes out this id and all later ones.
            void EraseFrom(uint32_t id);
            uint32_t NextId() const { return uint32_t(m_entries.size()); }

            // At most MOST_HITS. False when it found that many
            bool Search(Box const& box, std::vector<Hit>& hits);
            // Whether Search() might have to leave something out there
            bool IsCrowded(Box const& box);
            // All floors whose boxes touch this one, in any order. Faster than Search()
            void FindTouching(Box const& box, std::vector<Hit>& hits);
            // Leaves of these floors those that Search() would find, in its order and each one once. Not for a crowded place
            void Arrange(Box const& box, std::vector<Hit>& hits);
            // Whether a search ever had to leave something out
            bool WasOverrun() const { return m_wasOverrun; }

        private:
            // Yards. high is the last one that belongs to it.
            struct Range
            {
                int low[3], high[3];
                explicit Range(Box const& box);
            };

            struct Entry
            {
                Floor* floor;
                Range range;
                Box box;
                bool isListed;                              // by the search that is going on
            };

            struct Place
            {
                uint32_t number, depth;
                Range space;
            };

            Use const m_use;
            Range const m_area;
            std::vector<Entry> m_entries;
            // By place, the whole area first: its low and high half, 0 for one that nothing is in. For an undivided place
            // the first is its list instead.
            std::vector<std::array<uint32_t, 2>> m_halves;
            std::vector<uint32_t> m_counts;                 // by place: the floors in it
            std::vector<std::vector<uint32_t>> m_lists;     // rising ids. The first one is for nobody.
            std::vector<Place> m_ahead;
            bool m_wasOverrun = false;

            static Range Around(Box const& box);
            bool IsUndivided(Place const& place, int longest) const;
            bool IsIn(Range const& range, Range const& space) const;
            template <class Enter, class Use_>
            void ForPlaces(Range const& range, bool canAdd, Enter canEnter, Use_ use);
            void List(uint32_t id);
            void Unlist(uint32_t id);
    };
}

#endif
