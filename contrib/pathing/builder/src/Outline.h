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

// Flat convex polygons, as rings of corners
#ifndef PATHING_OUTLINE_H
#define PATHING_OUTLINE_H

#include <vector>
#include "nonstd/optional.hpp"
#include "Geometry.h"

namespace Pathing
{
    typedef std::vector<Vec3> Outline;

    template <class Ring>
    auto& After(Ring& ring, size_t i) { return ring[i + 1 < ring.size() ? i + 1 : 0]; }
    template <class Ring>
    auto& Before(Ring& ring, size_t i) { return ring[i ? i - 1 : ring.size() - 1]; }

    // The normal, with a length of two areas
    Vec3 AreaVector(Outline const& polygon);
    float Area(Outline const& polygon);
    // The z of the normal
    float Steepness(Outline const& polygon);

    // isWorked: cutting or joining made the polygon. Then every part has its share in the result, weighted by area.
    // Otherwise it is a model's triangle, perhaps trimmed at a tile's border, and three corners are enough.
    // Offset: the order of the sum for a triangle's offset. Nothing without an area
    template <Axis Offset>
    nonstd::optional<Plane> PlaneOf(Outline const& polygon, bool isWorked);
    nonstd::optional<Vec3> MiddleOf(Outline const& polygon, bool isWorked);

    // Upright planes through the edges, facing in. An edge that goes straight up, or nowhere, has none: an invalid one.
    // isSecondRaised: the plane is made with the edge's second end instead of its first, which rounds otherwise.
    void WallsAround(Outline const& polygon, std::vector<Plane>& planes, bool isSecondRaised = false);

    // A polygon and a plane through it. Corners closer to the plane than the thickness are on it, and belong to both parts.
    class Slicer
    {
        public:
            void Lay(Outline const& polygon, Plane const& plane, float thickness)
            {
                Measure(polygon, [&](Vec3 const& corner) { return plane.DistanceTo(corner); }, thickness);
            }

            // For any other way to tell how far a corner is in front
            template <class Distance>
            void Measure(Outline const& polygon, Distance distanceTo, float thickness)
            {
                m_source = &polygon;
                if (polygon.size() > FEW)
                    m_many.resize(polygon.size());
                float* const distances = Distances();
                m_lowest = m_highest = 0.0f;
                for (size_t i = 0; i < polygon.size(); ++i)
                {
                    float const distance = distanceTo(polygon[i]);
                    distances[i] = std::fabs(distance) < thickness ? 0.0f : distance;
                    m_lowest = std::min(m_lowest, distances[i]);
                    m_highest = std::max(m_highest, distances[i]);
                }
            }

            bool HasFront() const { return m_highest > 0.0f; }
            bool HasBack() const { return m_lowest < 0.0f; }

            // Each half keeps the order of the corners. False when it is flat or empty
            bool Front(Outline& part) const { return Part(1.0f, part); }
            bool Back(Outline& part) const { return Part(-1.0f, part); }

            // side: 1 or -1. Where an edge changes sides, meet(corner, distance, next corner, distance) gives the new corner.
            template <class Meet>
            void Collect(float side, Outline& part, Meet meet) const
            {
                Outline const& source = *m_source;
                size_t const count = source.size();
                float const* const distances = Distances();
                part.clear();
                part.reserve(count + 2);
                for (size_t i = 0; i < count; ++i)
                {
                    size_t const next = i + 1 < count ? i + 1 : 0;
                    float const here = distances[i] * side, there = distances[next] * side;
                    if (here >= 0.0f)
                        part.push_back(source[i]);
                    if (here * there < 0.0f)
                        part.push_back(meet(source[i], here, source[next], there));
                }
            }

            bool IsLastEdgeCut() const { return Distances()[0] * Distances()[m_source->size() - 1] < 0.0f; }

        private:
            static size_t const FEW = 16;                   // that need no memory of their own

            Outline const* m_source = nullptr;
            float m_few[FEW];
            std::vector<float> m_many;
            float m_lowest = 0.0f, m_highest = 0.0f;

            float* Distances() { return m_source->size() > FEW ? m_many.data() : m_few; }
            float const* Distances() const { return m_source->size() > FEW ? m_many.data() : m_few; }
            bool Part(float side, Outline& part) const;
    };

    // Cuts away the back. False when nothing remains
    bool KeepFront(Outline& polygon, Plane const& plane, float thickness, bool isFlatKept);
    // Leaves only what is in a box, whose sides can be endless
    bool KeepInside(Outline& polygon, Box const& box);
    // For openings between floors, which start at another corner and may be of any size
    bool ClipOpening(Outline& opening, Plane const& plane);

    bool IsCrowded(Vec3 const& a, Vec3 const& b);
    // Leaves out corners that are too close to the last one that stays. The ring is not closed.
    Outline WithoutCrowding(Outline const& polygon);
    // Merges corners that nearly coincide, and says whether the polygon is still large enough to keep. isScrap: for a fresh
    // cutting, whose area is taken before that.
    bool Tidy(Outline& polygon, bool isScrap);
}

#endif
