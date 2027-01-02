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

// What the client's models have to walk on and to bump into
#ifndef PATHING_MODELS_H
#define PATHING_MODELS_H

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include "Files.h"
#include "Outline.h"

namespace Pathing
{
    struct Triangle
    {
        uint16_t corners[3];
    };

    // A part of a building. Only its solid triangles can be asked for.
    class Room
    {
        public:
            bool isOutdoor = false;
            bool allowsMounts = false;
            Box bounds;                                     // as the file says
            std::vector<Vec3> points;
            std::vector<Triangle> triangles;
            std::vector<uint16_t> solid;                    // sorted as in the WMO

            // An error, or null
            char const* Parse(Bytes const& file);

            Vec3 const& Corner(uint32_t triangle, int which) const { return points[triangles[triangle].corners[which]]; }
            // The solid triangles that a line may meet, by the file's tree, nearer ones first. One can come more than once.
            void Query(Vec3 const& from, Vec3 const& to, std::vector<uint16_t>& found) const;
            // The surface of the liquid that a polygon is under, deep enough to swim
            nonstd::optional<float> SurfaceOver(Outline const& polygon) const;

        private:
            nonstd::optional<float> LiquidAt(Vec3 const& p) const;
            struct Node
            {
                int axis;                                   // -1: a leaf
                uint16_t below, above;
                uint32_t first, count;                      // of m_leafTriangles
                float middle;
            };

            std::vector<bool> m_isSolid;
            std::vector<Node> m_branches;
            std::vector<uint16_t> m_leafTriangles;
            uint32_t m_liquidColumns = 0, m_liquidRows = 0;
            Vec3 m_poolOrigin;
            std::vector<float> m_liquidLevels;              // at the corners of the tiles
            std::vector<bool> m_isWet;                      // tiles

            bool ParseLiquid(View chunk);
            char const* Validate(View nodes);
            void Descend(uint32_t node, Vec3 const& from, Vec3 const& to, std::vector<uint16_t>& found) const;
    };

    // Finds the rooms of a building that are near a line
    class RoomMap
    {
        public:
            // One box for each room, empty ones are never found
            void Draw(std::vector<Box> const& bounds);
            // Those whose boxes the line meets, in rising order
            void Find(Vec3 const& from, Vec3 const& to, std::vector<uint16_t>& found) const;

        private:
            static int const MOST_SQUARES = 64;             // a side

            struct Squares                                  // both ends included
            {
                int left, top, right, bottom;
            };

            std::vector<Box> m_bounds;
            std::vector<Squares> m_spans;                   // of the rooms
            std::vector<std::vector<uint16_t>> m_squares;
            Box m_area;
            float m_yards = 0.0f;                           // a side of a square
            int m_columns = 0, m_rows = 0;

            Squares SquaresOf(Box const& box) const;
    };

    // What a tile takes over from a building, not yet moved to its place
    struct ModelFloor
    {
        uint8_t traits;                                     // FloorTraits
        float level;                                        // of the liquid over it
        Outline corners;
    };

    struct Building
    {
        std::string name;
        uint32_t checksum = 0;                              // of its files and the rules
        Box bounds;
        std::vector<Room> rooms;
        RoomMap roomMap;                                    // by the boxes that the files say
        bool isMade = false;                                // its floors were, and not read
        std::vector<ModelFloor> floors;
    };

    struct Doodad
    {
        uint32_t checksum = 0;
        Box drawn;                                          // round all that is ever seen of it
        Box solid;
        std::vector<Vec3> points;
        std::vector<Triangle> triangles;

        bool IsSlim() const;                                // too narrow to stand on
    };

    // Loads each model once, for all threads. Those that are missing or broken are null, and are complained about once.
    class ModelStore
    {
        public:
            ModelStore(FileStore& files, float steepest) : m_files(files), m_steepest(steepest) { }

            Building const* LoadedBuilding(std::string const& name);
            Doodad const* LoadedDoodad(std::string const& name);
            // For a building that has just been loaded: to fill its floors
            std::function<void(Building&)> buildFloors;

            uint32_t CountBad() const { return CountIf<Building>(m_loadedBuildings, [](Building const* b) { return !b; }) + CountIf<Doodad>(m_doodads, [](Doodad const* d) { return !d; }); }
            uint32_t CountBuildings(bool isMade) const { return CountIf<Building>(m_loadedBuildings, [=](Building const* b) { return b && b->isMade == isMade; }); }

        private:
            template <class T>
            struct Slot
            {
                std::once_flag once;
                std::unique_ptr<T> model;
            };
            template <class T>
            using Shelf = std::unordered_map<std::string, Slot<T>>;

            FileStore& m_files;
            float const m_steepest;
            mutable std::mutex m_mutex;
            Shelf<Building> m_loadedBuildings;
            Shelf<Doodad> m_doodads;

            std::unique_ptr<Building> LoadBuilding(std::string const& name);
            std::unique_ptr<Doodad> LoadDoodad(std::string const& name);

            template <class T, class Test>
            uint32_t CountIf(Shelf<T> const& shelf, Test test) const
            {
                std::lock_guard<std::mutex> guard(m_mutex);
                uint32_t n = 0;
                for (auto const& slot : shelf)
                    n += test(slot.second.model.get());
                return n;
            }
            template <class T, class Load>
            T const* Get(Shelf<T>& shelf, std::string const& name, Load load);
    };
}

#endif
