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

#ifndef MANGOS_PATH_GRAPH_H
#define MANGOS_PATH_GRAPH_H

#include "Platform/Define.h"
#include "G3D/Vector3.h"

#include <atomic>
#include <limits>
#include "nonstd/shared_mutex.hpp"
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <vector>

// The pathing files of a map (PM4, a tile each) or of a game object's model (PD4), and the searches over them.
//
// A tile has two kinds of nodes. A surface is a flat convex polygon, a floor of a building or another object. A cell is
// a square of the ground, a leaf of the tile's quadtree. Links join surfaces, over an edge or a portal. Squares that
// touch are joined. A contact joins a square to a surface, in one point.
//
// The files do not have the heights of the ground, those come from the grid's map file (TerrainSource).
//
// All positions here are the world's, or the model's own for a game object.
namespace Pathing
{
    using G3D::Vector3;

    // Tile, kind and number of a node, 0 for none
    typedef uint64 NodeRef;

    // Shared by threads that read, each of which has its own part of it: with one lock for all, they wait for each other's
    // cache lines longer than a short search takes. Who changes something takes all parts, that is rare.
    class ReadLock
    {
        public:
            ReadLock() : m_isWanted(false) {}

            std::shared_lock<nonstd::shared_mutex> Share();

            class Alone
            {
                public:
                    explicit Alone(ReadLock& lock);
                    ~Alone();
                    Alone(Alone const&) = delete;
                    Alone& operator=(Alone const&) = delete;

                private:
                    ReadLock& m_lock;
            };

        private:
            static uint32 const PARTS = 16;
            struct Part
            {
                nonstd::shared_mutex mutex;
                char padding[128];                          // no two in a cache line, or in the pair that is fetched at once
            };

            Part m_parts[PARTS];
            std::atomic<bool> m_isWanted;
            std::mutex m_turn;                              // who comes while someone wants it alone waits here, or that one waits forever
    };

    // What a unit may walk or swim on: NavTerrain flags
    struct Filter
    {
        uint32 include = 0xFFFF;
        uint32 exclude = 0;

        bool Passes(uint32 flags) const { return (flags & include) && !(flags & exclude); }
    };

    class TerrainSource
    {
        public:
            virtual ~TerrainSource() {}
            virtual float GetHeight(float x, float y) const = 0;
            // No part of the ground's square that a place is in is steeper, as a tangent. Endless when that is not known.
            virtual float GetSteepest(float /*x*/, float /*y*/) const { return std::numeric_limits<float>::infinity(); }
            // The NavTerrain flag of the liquid that a place is in, 0 without. inObject: a building's counts, not only the
            // ground's
            virtual uint32 GetLiquid(Vector3 const& position, bool inObject) const = 0;
            // Whether there is lava or slime anywhere on the tile's ground
            virtual bool HasBurning() const = 0;
            // ... or in the chunk of it that a place is in
            virtual bool HasBurningAt(float /*x*/, float /*y*/) const { return HasBurning(); }
            // Whether a unit gets from one place to another one right beside it: floor under both, and nothing between
            virtual bool CanStep(Vector3 const& /*from*/, Vector3 const& /*to*/) const { return false; }
    };

    // Where a way enters a node
    struct Waypoint
    {
        NodeRef node;
        Vector3 position;
    };
    typedef std::vector<Waypoint> Way;

    struct Tile;

    struct GraphStats
    {
        uint32 tiles = 0;
        uint32 surfaces = 0;
        uint32 links = 0;
        uint32 cells = 0;
        uint32 contacts = 0;
        size_t memory = 0;
    };

    // Searches may run in many threads at once, also while tiles are added and removed. RemoveTile waits for the searches
    // that are under way. A node of a tile that is gone since is no node: nothing leads from or to it.
    class Graph
    {
        public:
            static int const TILES = 64;

            Graph();
            ~Graph();
            Graph(Graph const&) = delete;
            Graph& operator=(Graph const&) = delete;

            // x and y are the file's: x grows as the world's y falls. False with a reason when the file is broken.
            bool AddTile(int x, int y, std::vector<uint8> const& file, std::unique_ptr<TerrainSource> terrain, std::string& error);
            bool SetModel(std::vector<uint8> const& file, std::string& error);
            // False when there was none
            bool RemoveTile(int x, int y);
            void RemoveAllTiles();
            uint32 GetTileCount() const { return m_tileCount.load(std::memory_order_relaxed); }
            bool HasTile(int x, int y) const;
            bool HasTileAt(float x, float y) const;
            static void GetTileAt(float x, float y, int& tileX, int& tileY);
            GraphStats GetStats() const;

            // The nearest node, no further than radius to the side and height up or down
            NodeRef FindNode(Vector3 const& position, Filter const& filter, float radius, float height, Vector3& closest) const;
            uint32 GetFlags(NodeRef node) const;
            // For messages: "surface 12 of tile 32_48"
            std::string Describe(NodeRef node) const;

            // Straight over the ground from a node. True when the way gets to the place seen from above; the end is where
            // it stopped or arrived. way has every node on it.
            bool Walk(NodeRef node, Vector3 const& from, Vector3 const& to, Filter const& filter, Waypoint& end, Way* way = nullptr) const;

            // False without any way. isComplete: it leads to the end, otherwise as near as was found. cornersOnly: without
            // the points between that follow the ground. hasLiquid: some of it is on water, magma or slime.
            bool FindPath(NodeRef start, Vector3 const& from, NodeRef end, Vector3 const& to, Filter const& filter, bool cornersOnly,
                std::vector<Vector3>& points, bool& isComplete, bool& hasLiquid) const;

        private:
            struct Portal
            {
                NodeRef target;
                Vector3 left;
                Vector3 right;
            };

            struct Search;
            static Search& GetSearch();                     // the thread's own

            // What the regions tell about a way
            enum Outlook { OUTLOOK_NONE, OUTLOOK_UNKNOWN, OUTLOOK_CUT_OFF, OUTLOOK_GUIDED };

            std::shared_lock<nonstd::shared_mutex> LockForSearch() const { return m_lock.Share(); }
            // These are for who holds m_lock
            bool WalkFrom(NodeRef node, Vector3 const& from, Vector3 const& to, Filter const& filter, Waypoint& end, Way* way, bool isForWhole) const;
            Tile const* GetTile(int x, int y) const;
            Tile const* GetTile(NodeRef node) const;
            // The square at a place of the map's grid of cells, 0 under objects and where no tile is
            NodeRef FindCellAt(int column, int row) const;
            NodeRef GetCellAt(float x, float y) const;
            uint32 GetNodeFlags(NodeRef node) const;
            float GetHeight(NodeRef node, float x, float y) const;
            uint32 GetOutline(NodeRef node, Vector3 const*& corners, Vector3 (&square)[4]) const;
            template <class Visit>
            void ForCellsOutside(NodeRef node, Visit visit) const;
            template <class Visit>
            void ForNeighbors(NodeRef node, Filter const& filter, Visit visit) const;
            Portal GetPortal(Tile const& tile, NodeRef node, uint32 by, Tile const& targetTile, NodeRef target) const;
            NodeRef Cross(NodeRef node, NodeRef previous, uint32 edge, Vector3 const& from, Vector3 const& direction, float& t, Filter const& filter) const;
            bool FindCorridor(NodeRef start, Vector3 const& from, NodeRef end, Vector3 const& to, Filter const& filter, std::vector<Portal>& corridor, bool mayGuide) const;
            bool IsIsland(NodeRef start, NodeRef end, Filter const& filter) const;
            Outlook MakeGuide(NodeRef start, Vector3 const& from, NodeRef end, Vector3 const& to, Filter const& filter) const;
            void PullString(NodeRef start, Vector3 const& from, Vector3 const& to, std::vector<Portal> const& corridor, std::vector<Waypoint>& corners, Way& way) const;

            std::atomic<Tile*> m_grid[TILES][TILES];
            std::atomic<uint32> m_tileCount;
            Tile* m_model;
            mutable ReadLock m_lock;                        // shared by searches, alone to remove tiles
    };
}

#endif
