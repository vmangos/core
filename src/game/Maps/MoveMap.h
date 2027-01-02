/*
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 *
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

#ifndef _MOVE_MAP_H
#define _MOVE_MAP_H

#include "Platform/Define.h"
#include "PathGraph.h"

#include <memory>
#include <set>
#include <unordered_map>

namespace MMAP
{
    // Holds the path graphs of all maps and of the game objects that units ride on. Their files are in the data
    // directory's "pathing", contrib/pathing makes them.
    class MMapManager
    {
        public:
            // x and y are the grid's, and the numbers in the file's name.
            bool loadMap(uint32 mapId, int32 x, int32 y, std::unique_ptr<Pathing::TerrainSource> terrain);
            bool unloadMap(uint32 mapId, int32 x, int32 y);
            bool unloadMap(uint32 mapId);
            void loadAllGameObjectModels(std::set<uint32> const& displayIds);

            // Null for a map or model without files. Graphs may be used by all threads.
            Pathing::Graph const* GetGraph(uint32 mapId) const;
            Pathing::Graph const* GetModelGraph(uint32 displayId) const;

            uint32 getLoadedTilesCount() const;
            uint32 getLoadedMapsCount() const;

        private:
            typedef std::unordered_map<uint32, std::unique_ptr<Pathing::Graph>> GraphMap;

            bool loadGameObject(uint32 displayId);
            // Graphs stay until the end: what it returns can be used without the lock.
            Pathing::Graph* FindGraph(uint32 mapId) const;

            GraphMap m_maps;
            GraphMap m_byDisplay;                              // filled at startup only
            mutable Pathing::ReadLock m_lock;               // of m_maps, not of what is in it
    };

    class MMapFactory
    {
        public:
            static MMapManager* createOrGetMMapManager();
            static void clear();
    };
}

#endif  // _MOVE_MAP_H
