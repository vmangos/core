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

#include "MoveMap.h"
#include "Log.h"
#include "World.h"

#include <cstdio>

namespace MMAP
{
static std::unique_ptr<MMapManager> g_MMapManager;

MMapManager* MMapFactory::createOrGetMMapManager()
{
    static std::once_flag once;
    std::call_once(once, []() { g_MMapManager.reset(new MMapManager); });
    return g_MMapManager.get();
}

void MMapFactory::clear()
{
    g_MMapManager.reset();
}

static bool ReadFile(std::string const& name, std::vector<uint8>& data)
{
    FILE* file = fopen(name.c_str(), "rb");
    if (!file)
        return false;
    fseek(file, 0, SEEK_END);
    long const size = ftell(file);
    fseek(file, 0, SEEK_SET);
    data.resize(size > 0 ? size : 0);
    bool const isOk = !data.empty() && fread(data.data(), data.size(), 1, file) == 1;
    fclose(file);
    return isOk;
}

bool MMapManager::loadMap(uint32 mapId, int32 x, int32 y, std::unique_ptr<Pathing::TerrainSource> terrain)
{
    if (!sWorld.getConfig(CONFIG_BOOL_MMAP_ENABLED))
        return false;

    char name[64];
    snprintf(name, sizeof(name), "pathing/%03u_%02d_%02d.pm4", mapId, x, y);
    std::vector<uint8> data;
    if (!ReadFile(sWorld.GetDataPath() + name, data))
    {
        // Not every grid has one.
        sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "MMAP:loadMap: Could not open %s", name);
        return false;
    }

    Pathing::Graph* graph = FindGraph(mapId);
    if (!graph)
    {
        Pathing::ReadLock::Alone const guard(m_lock);
        std::unique_ptr<Pathing::Graph>& entry = m_maps[mapId];
        if (!entry)
            entry.reset(new Pathing::Graph);
        graph = entry.get();
    }

    std::string error;
    if (!graph->AddTile(x, y, data, std::move(terrain), error))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MMAP:loadMap: %s %s", name, error.c_str());
        return false;
    }
    return true;
}

Pathing::Graph* MMapManager::FindGraph(uint32 mapId) const
{
    auto const guard = m_lock.Share();
    auto const itr = m_maps.find(mapId);
    return itr != m_maps.end() ? itr->second.get() : nullptr;
}

bool MMapManager::unloadMap(uint32 mapId, int32 x, int32 y)
{
    Pathing::Graph* graph = FindGraph(mapId);
    return graph && graph->RemoveTile(x, y);
}

bool MMapManager::unloadMap(uint32 mapId)
{
    Pathing::Graph* graph = FindGraph(mapId);
    if (!graph || !graph->GetTileCount())
        return false;
    // The graph itself stays: another thread can have got it already.
    graph->RemoveAllTiles();
    return true;
}

void MMapManager::loadAllGameObjectModels(std::set<uint32> const& displayIds)
{
    for (uint32 displayId : displayIds)
        loadGameObject(displayId);
}

bool MMapManager::loadGameObject(uint32 displayId)
{
    if (!sWorld.getConfig(CONFIG_BOOL_MMAP_ENABLED))
        return false;

    char name[64];
    snprintf(name, sizeof(name), "pathing/go%04u.pd4", displayId);
    std::vector<uint8> data;
    if (!ReadFile(sWorld.GetDataPath() + name, data))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "MMAP:loadGameObject: Could not open %s", name);
        return false;
    }

    std::unique_ptr<Pathing::Graph> graph(new Pathing::Graph);
    std::string error;
    if (!graph->SetModel(data, error))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "MMAP:loadGameObject: %s %s", name, error.c_str());
        return false;
    }
    m_byDisplay[displayId] = std::move(graph);
    return true;
}

Pathing::Graph const* MMapManager::GetGraph(uint32 mapId) const
{
    Pathing::Graph const* graph = FindGraph(mapId);
    return graph && graph->GetTileCount() ? graph : nullptr;
}

Pathing::Graph const* MMapManager::GetModelGraph(uint32 displayId) const
{
    auto const itr = m_byDisplay.find(displayId);
    return itr != m_byDisplay.end() ? itr->second.get() : nullptr;
}

uint32 MMapManager::getLoadedTilesCount() const
{
    auto const guard = m_lock.Share();
    uint32 count = 0;
    for (auto const& itr : m_maps)
        count += itr.second->GetTileCount();
    return count;
}

uint32 MMapManager::getLoadedMapsCount() const
{
    auto const guard = m_lock.Share();
    uint32 count = 0;
    for (auto const& itr : m_maps)
        count += itr.second->GetTileCount() != 0;
    return count;
}
}
