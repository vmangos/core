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

// From single triangles to floors: joining, cutting, straightening
#ifndef PATHING_FLOORS_H
#define PATHING_FLOORS_H

#include <list>
#include "FloorIndex.h"
#include "Outline.h"

namespace Pathing
{
    struct Object;

    enum FloorTraits : uint8_t                              // as in the file
    {
        FLOOR_MOUNTS = 0x01,                                // one may mount there
        FLOOR_OUTDOOR = 0x02,
        FLOOR_SUBMERGED = 0x04,                             // in its building's own liquid
        FLOOR_OF_BUILDING = 0x10,
    };

    enum LinkTraits : uint8_t                               // as in the file
    {
        LINK_EDGE = 0x01,                                   // they have an edge in common
        LINK_LINE = 0x02,                                   // their edges lie in one line
        LINK_LEAP = 0x04,                                   // there is a gap between them
        LINK_STEPPED = 0x08,                                // one is higher than the other
    };

    struct Floor;

    struct FloorLink
    {
        Floor const* to;
        LinkTraits kind;                                    // one of the first three
        bool isStepped;
        size_t edge;
        Outline opening;                                    // none for LINK_EDGE, where it is as wide as the edge
    };

    // Where a floor comes from. What is made of it later keeps this.
    struct FloorSource
    {
        Object const* object = nullptr;                     // in the world. None while a building is made
        uint32_t tile = 0xFFFFFFFF;                         // the same
        uint8_t traits = 0;
        float liquidLevel = 0.0f;                           // for FLOOR_SUBMERGED
    };

    // What the file says about a floor once all floors have their shape
    struct FloorResult
    {
        uint32_t number = 0;
        Outline corners;                                    // where others have theirs, if those are close
        Vec3 middle;
        Plane plane;
    };

    struct Floor
    {
        FloorSource source;
        Outline shape;
        bool isWorked = false;                              // cut or joined, and no triangle of a model any more
        bool isToCut = true;                                // something new may be in the way over it
        std::vector<FloorLink> links;
        FloorResult result;

        // Kept by its set
        std::list<Floor>::iterator spot;
        uint32_t id = 0;                                    // in the index
        Box bounds;

        bool IsSubmerged() const { return (source.traits & FLOOR_SUBMERGED) != 0; }
        bool IsFlatEnough() const;
        bool LeadsTo(Floor const* other) const;
        // Where its headroom ends, as a plane that looks down
        Plane Lid(Vec3 const& normal) const;
    };

    Plane LidOver(Vec3 const& corner, Vec3 const& normal);

    class FloorSet
    {
        public:
            // mustShare: floors that differ in one of these FloorTraits are never joined
            FloorSet(FloorIndex::Use use, Box const& area, uint8_t mustShare) : m_index(use, area), m_mustShare(mustShare) { }

            std::list<Floor>& All() { return m_set; }
            std::list<Floor> const& All() const { return m_set; }
            FloorIndex& Index() { return m_index; }

            void Add(Floor&& floor) { Put(m_set.end(), std::move(floor)); }
            std::list<Floor>::iterator Remove(std::list<Floor>::iterator floor);

            void Shape();
            // The last step: outlines and indices. Floors that end up without an outline go, with the links to them.
            void Number();

        private:
            typedef std::list<Floor>::iterator Spot;

            std::list<Floor> m_set;
            FloorIndex m_index;
            uint8_t const m_mustShare;
            std::vector<FloorIndex::Hit> m_hits, m_touched;

            Spot Put(Spot before, Floor&& floor);
            void JoinAll();
            bool Join(Spot& floor);
            void CutAll();
            bool Cut(Spot floor);
            void Settle();
    };

    constexpr uint32_t NO_NUMBER = 0xFFFFFFFF;

    // Numbers the points of a file, floor by floor. A point at the place of an older one takes over its number, if the index
    // finds the older one's floor from here. Where several are close, the floor found first counts.
    class PointNumbers
    {
        public:
            explicit PointNumbers(FloorIndex& index) : m_index(index) { }

            // All that a floor has, so once for each
            std::vector<uint32_t> const& Of(Floor const& floor, std::vector<Vec3> const& points);
            // By number
            std::vector<Vec3> const& Places() const { return m_places; }

        private:
            struct Known
            {
                uint32_t floor;
                uint32_t number;
                Vec3 position;                              // its own, not that of the number
                uint32_t next;                              // the one before it in its chain
            };
            typedef std::pair<uint32_t, uint32_t> Match;    // a point of the floor, and a known one

            FloorIndex& m_index;
            std::vector<Vec3> m_places;
            std::vector<Known> m_known;
            std::vector<uint32_t> m_chains;                 // by hash: the newest known one in cells with that, or NO_NUMBER
            std::vector<uint32_t> m_numbers;
            std::vector<Match> m_matches;
            std::vector<FloorIndex::Hit> m_hits;

            template <class Use>
            void ForChains(Vec3 const& p, double around, Use use);
    };
}

#endif
