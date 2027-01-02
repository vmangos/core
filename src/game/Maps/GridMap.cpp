/*
 * This file is part of the CMaNGOS Project. See AUTHORS file for Copyright information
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

#include "MapManager.h"
#include "Log.h"
#include "GridStates.h"
#include "CellImpl.h"
#include "Map.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "GridMap.h"
#include "VMapFactory.h"
#include "MoveMap.h"
#include "MoveMapSharedDefines.h"
#include "Utilities/Random.h"
#include "World.h"
#include "Policies/SingletonImp.h"
#include "Util.h"
#include "SQLStorages.h"

#include <algorithm>
#include <cmath>
#include <limits>

char const* MAP_MAGIC         = "MAPS";
char const* MAP_VERSION_MAGIC = "z1.4";
char const* MAP_AREA_MAGIC    = "AREA";
char const* MAP_HEIGHT_MAGIC  = "MHGT";
char const* MAP_LIQUID_MAGIC  = "MLIQ";

static uint16 holetab_h[4] = { 0x1111, 0x2222, 0x4444, 0x8888 };
static uint16 holetab_v[4] = { 0x000F, 0x00F0, 0x0F00, 0xF000 };

GridMap::GridMap(): m_gridIntHeightMultiplier(0)
{
   // m_flags = 0;

    // Area data
    m_gridArea = 0;
    m_area_map = nullptr;

    // Height level data
    m_gridHeight = INVALID_HEIGHT_VALUE;
    m_gridGetHeight = &GridMap::getHeightFromFlat;
    m_V9 = nullptr;
    m_V8 = nullptr;
    memset(m_holes, 0, sizeof(m_holes));

    // Liquid data
    m_liquidGlobalEntry = 0;
    m_liquidGlobalFlags = 0;
    m_liquid_offX   = 0;
    m_liquid_offY   = 0;
    m_liquid_width  = 0;
    m_liquid_height = 0;
    m_liquidLevel = INVALID_HEIGHT_VALUE;
    m_liquidFlags = nullptr;
    m_liquidEntry = nullptr;
    m_liquid_map  = nullptr;
}

GridMap::~GridMap()
{
    unloadData();
}

bool GridMap::loadData(char const* filename)
{
    // Unload old data if exist
    unloadData();

    GridMapFileHeader header;
    // Not return error if file not found
    FILE* in = fopen(filename, "rb");
    if (!in)
        return true;

    IgnoreResult(fread(&header, sizeof(header), 1, in));
    if (header.mapMagic     == *((uint32 const*)(MAP_MAGIC)) &&
            header.versionMagic == *((uint32 const*)(MAP_VERSION_MAGIC)))
    {
        // loadup area data
        if (header.areaMapOffset && !loadAreaData(in, header.areaMapOffset, header.areaMapSize))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Error loading map area data\n");
            fclose(in);
            return false;
        }

        // loadup holes data
        if (header.holesOffset && !loadHolesData(in, header.holesOffset, header.holesSize))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Error loading map holes data\n");
            fclose(in);
            return false;
        }

        // loadup height data
        if (header.heightMapOffset && !loadHeightData(in, header.heightMapOffset, header.heightMapSize))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Error loading map height data\n");
            fclose(in);
            return false;
        }

        // loadup liquid data
        if (header.liquidMapOffset && !loadGridMapLiquidData(in, header.liquidMapOffset, header.liquidMapSize))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Error loading map liquids data\n");
            fclose(in);
            return false;
        }

        fclose(in);
        return true;
    }

    sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Map file '%s' is non-compatible version (outdated?). Please, create new using ad.exe program.", filename);
    fclose(in);
    return false;
}

void GridMap::unloadData()
{
    delete[] m_area_map;
    delete[] m_V9;
    delete[] m_V8;
    delete[] m_liquidEntry;
    delete[] m_liquidFlags;
    delete[] m_liquid_map;

    m_area_map = nullptr;
    m_V9 = nullptr;
    m_V8 = nullptr;
    m_liquidEntry = nullptr;
    m_liquidFlags = nullptr;
    m_liquid_map  = nullptr;
    m_gridGetHeight = &GridMap::getHeightFromFlat;
}

bool GridMap::loadAreaData(FILE* in, uint32 offset, uint32 /*size*/)
{
    GridMapAreaHeader header;
    fseek(in, offset, SEEK_SET);
    IgnoreResult(fread(&header, sizeof(header), 1, in));
    if (header.fourcc != *((uint32 const*)(MAP_AREA_MAGIC)))
        return false;

    m_gridArea = header.gridArea;
    if (!(header.flags & MAP_AREA_NO_AREA))
    {
        m_area_map = new uint16 [16 * 16];
        IgnoreResult(fread(m_area_map, sizeof(uint16), 16 * 16, in));
    }

    return true;
}

bool GridMap::loadHeightData(FILE* in, uint32 offset, uint32 /*size*/)
{
    GridMapHeightHeader header;
    fseek(in, offset, SEEK_SET);
    IgnoreResult(fread(&header, sizeof(header), 1, in));
    if (header.fourcc != *((uint32 const*)(MAP_HEIGHT_MAGIC)))
        return false;

    m_gridHeight = header.gridHeight;
    if (!(header.flags & MAP_HEIGHT_NO_HEIGHT))
    {
        if ((header.flags & MAP_HEIGHT_AS_INT16))
        {
            m_uint16_V9 = new uint16 [129 * 129];
            m_uint16_V8 = new uint16 [128 * 128];
            IgnoreResult(fread(m_uint16_V9, sizeof(uint16), 129 * 129, in));
            IgnoreResult(fread(m_uint16_V8, sizeof(uint16), 128 * 128, in));
            m_gridIntHeightMultiplier = (header.gridMaxHeight - header.gridHeight) / 65535;
            m_gridGetHeight = &GridMap::getHeightFromUint16;
        }
        else if ((header.flags & MAP_HEIGHT_AS_INT8))
        {
            m_uint8_V9 = new uint8 [129 * 129];
            m_uint8_V8 = new uint8 [128 * 128];
            IgnoreResult(fread(m_uint8_V9, sizeof(uint8), 129 * 129, in));
            IgnoreResult(fread(m_uint8_V8, sizeof(uint8), 128 * 128, in));
            m_gridIntHeightMultiplier = (header.gridMaxHeight - header.gridHeight) / 255;
            m_gridGetHeight = &GridMap::getHeightFromUint8;
        }
        else
        {
            m_V9 = new float [129 * 129];
            m_V8 = new float [128 * 128];
            IgnoreResult(fread(m_V9, sizeof(float), 129 * 129, in));
            IgnoreResult(fread(m_V8, sizeof(float), 128 * 128, in));
            m_gridGetHeight = &GridMap::getHeightFromFloat;
        }
    }
    else
        m_gridGetHeight = &GridMap::getHeightFromFlat;

    return true;
}

bool GridMap::loadHolesData(FILE* in, uint32 offset, uint32 /*size*/)
{
    if (fseek(in, offset, SEEK_SET) != 0)
        return false;

    if (fread(&m_holes, sizeof(m_holes), 1, in) != 1)
        return false;
    return true;
}

bool GridMap::loadGridMapLiquidData(FILE* in, uint32 offset, uint32 /*size*/)
{
    GridMapLiquidHeader header;
    fseek(in, offset, SEEK_SET);
    IgnoreResult(fread(&header, sizeof(header), 1, in));
    if (header.fourcc != *((uint32 const*)(MAP_LIQUID_MAGIC)))
        return false;

    m_liquidGlobalEntry = header.liquidType;
    m_liquidGlobalFlags = header.liquidFlags;
    m_liquid_offX   = header.offsetX;
    m_liquid_offY   = header.offsetY;
    m_liquid_width  = header.width;
    m_liquid_height = header.height;
    m_liquidLevel   = header.liquidLevel;

    if (!(header.flags & MAP_LIQUID_NO_TYPE))
    {
        m_liquidEntry = new uint16[16 * 16];
        IgnoreResult(fread(m_liquidEntry, sizeof(uint16), 16 * 16, in));

        m_liquidFlags = new uint8[16 * 16];
        IgnoreResult(fread(m_liquidFlags, sizeof(uint8), 16 * 16, in));
    }

    if (!(header.flags & MAP_LIQUID_NO_HEIGHT))
    {
        m_liquid_map = new float [m_liquid_width * m_liquid_height];
        IgnoreResult(fread(m_liquid_map, sizeof(float), m_liquid_width * m_liquid_height, in));
    }

    return true;
}

uint16 GridMap::getArea(float x, float y) const
{
    if (!m_area_map)
        return m_gridArea;

    x = 16 * (32 - x / SIZE_OF_GRIDS);
    y = 16 * (32 - y / SIZE_OF_GRIDS);
    int lx = (int)x & 15;
    int ly = (int)y & 15;
    return m_area_map[lx * 16 + ly];
}

float GridMap::getHeightFromFlat(float /*x*/, float /*y*/) const
{
    return m_gridHeight;
}

bool GridMap::isHole(int row, int col) const
{
    int cellRow = row / 8;     // 8 squares per cell
    int cellCol = col / 8;
    int holeRow = row % 8 / 2;
    int holeCol = (col - (cellCol * 8)) / 2;

    uint16 hole = m_holes[cellRow][cellCol];

    return (hole & holetab_h[holeCol] & holetab_v[holeRow]) != 0;
}

float GridMap::getHeightFromFloat(float x, float y) const
{
    if (!m_V8 || !m_V9)
        return INVALID_HEIGHT_VALUE;

    x = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    y = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

    int x_int = (int)x;
    int y_int = (int)y;
    x -= x_int;
    y -= y_int;
    x_int &= (MAP_RESOLUTION - 1);
    y_int &= (MAP_RESOLUTION - 1);

    if (isHole(x_int, y_int))
        return INVALID_HEIGHT_VALUE;

    // Height stored as: h5 - its v8 grid, h1-h4 - its v9 grid
    // +--------------> X
    // | h1-------h2     Coordinates is:
    // | | \  1  / |     h1 0,0
    // | |  \   /  |     h2 0,1
    // | | 2  h5 3 |     h3 1,0
    // | |  /   \  |     h4 1,1
    // | | /  4  \ |     h5 1/2,1/2
    // | h3-------h4
    // V Y
    // For find height need
    // 1 - detect triangle
    // 2 - solve linear equation from triangle points
    // Calculate coefficients for solve h = a*x + b*y + c

    float a, b, c;
    // Select triangle:
    if (x + y < 1)
    {
        if (x > y)
        {
            // 1 triangle (h1, h2, h5 points)
            float h1 = m_V9[(x_int) * 129 + y_int];
            float h2 = m_V9[(x_int + 1) * 129 + y_int];
            float h5 = 2 * m_V8[x_int * 128 + y_int];
            a = h2 - h1;
            b = h5 - h1 - h2;
            c = h1;
        }
        else
        {
            // 2 triangle (h1, h3, h5 points)
            float h1 = m_V9[x_int * 129 + y_int  ];
            float h3 = m_V9[x_int * 129 + y_int + 1];
            float h5 = 2 * m_V8[x_int * 128 + y_int];
            a = h5 - h1 - h3;
            b = h3 - h1;
            c = h1;
        }
    }
    else
    {
        if (x > y)
        {
            // 3 triangle (h2, h4, h5 points)
            float h2 = m_V9[(x_int + 1) * 129 + y_int  ];
            float h4 = m_V9[(x_int + 1) * 129 + y_int + 1];
            float h5 = 2 * m_V8[x_int * 128 + y_int];
            a = h2 + h4 - h5;
            b = h4 - h2;
            c = h5 - h4;
        }
        else
        {
            // 4 triangle (h3, h4, h5 points)
            float h3 = m_V9[(x_int) * 129 + y_int + 1];
            float h4 = m_V9[(x_int + 1) * 129 + y_int + 1];
            float h5 = 2 * m_V8[x_int * 128 + y_int];
            a = h4 - h3;
            b = h3 + h4 - h5;
            c = h5 - h4;
        }
    }
    // Calculate height
    return a * x + b * y + c;
}

float GridMap::getHeightFromUint8(float x, float y) const
{
    if (!m_uint8_V8 || !m_uint8_V9)
        return m_gridHeight;

    x = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    y = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

    int x_int = (int)x;
    int y_int = (int)y;
    x -= x_int;
    y -= y_int;
    x_int &= (MAP_RESOLUTION - 1);
    y_int &= (MAP_RESOLUTION - 1);

    int32 a, b, c;
    uint8* V9_h1_ptr = &m_uint8_V9[x_int * 128 + x_int + y_int];
    if (x + y < 1)
    {
        if (x > y)
        {
            // 1 triangle (h1, h2, h5 points)
            int32 h1 = V9_h1_ptr[  0];
            int32 h2 = V9_h1_ptr[129];
            int32 h5 = 2 * m_uint8_V8[x_int * 128 + y_int];
            a = h2 - h1;
            b = h5 - h1 - h2;
            c = h1;
        }
        else
        {
            // 2 triangle (h1, h3, h5 points)
            int32 h1 = V9_h1_ptr[0];
            int32 h3 = V9_h1_ptr[1];
            int32 h5 = 2 * m_uint8_V8[x_int * 128 + y_int];
            a = h5 - h1 - h3;
            b = h3 - h1;
            c = h1;
        }
    }
    else
    {
        if (x > y)
        {
            // 3 triangle (h2, h4, h5 points)
            int32 h2 = V9_h1_ptr[129];
            int32 h4 = V9_h1_ptr[130];
            int32 h5 = 2 * m_uint8_V8[x_int * 128 + y_int];
            a = h2 + h4 - h5;
            b = h4 - h2;
            c = h5 - h4;
        }
        else
        {
            // 4 triangle (h3, h4, h5 points)
            int32 h3 = V9_h1_ptr[  1];
            int32 h4 = V9_h1_ptr[130];
            int32 h5 = 2 * m_uint8_V8[x_int * 128 + y_int];
            a = h4 - h3;
            b = h3 + h4 - h5;
            c = h5 - h4;
        }
    }

    // Calculate height
    return (float)((a * x) + (b * y) + c) * m_gridIntHeightMultiplier + m_gridHeight;
}

float GridMap::getHeightFromUint16(float x, float y) const
{
    if (!m_uint16_V8 || !m_uint16_V9)
        return m_gridHeight;

    x = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    y = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

    int x_int = (int)x;
    int y_int = (int)y;
    x -= x_int;
    y -= y_int;
    x_int &= (MAP_RESOLUTION - 1);
    y_int &= (MAP_RESOLUTION - 1);

    int32 a, b, c;
    uint16* V9_h1_ptr = &m_uint16_V9[x_int * 128 + x_int + y_int];
    if (x + y < 1)
    {
        if (x > y)
        {
            // 1 triangle (h1, h2, h5 points)
            int32 h1 = V9_h1_ptr[  0];
            int32 h2 = V9_h1_ptr[129];
            int32 h5 = 2 * m_uint16_V8[x_int * 128 + y_int];
            a = h2 - h1;
            b = h5 - h1 - h2;
            c = h1;
        }
        else
        {
            // 2 triangle (h1, h3, h5 points)
            int32 h1 = V9_h1_ptr[0];
            int32 h3 = V9_h1_ptr[1];
            int32 h5 = 2 * m_uint16_V8[x_int * 128 + y_int];
            a = h5 - h1 - h3;
            b = h3 - h1;
            c = h1;
        }
    }
    else
    {
        if (x > y)
        {
            // 3 triangle (h2, h4, h5 points)
            int32 h2 = V9_h1_ptr[129];
            int32 h4 = V9_h1_ptr[130];
            int32 h5 = 2 * m_uint16_V8[x_int * 128 + y_int];
            a = h2 + h4 - h5;
            b = h4 - h2;
            c = h5 - h4;
        }
        else
        {
            // 4 triangle (h3, h4, h5 points)
            int32 h3 = V9_h1_ptr[  1];
            int32 h4 = V9_h1_ptr[130];
            int32 h5 = 2 * m_uint16_V8[x_int * 128 + y_int];
            a = h4 - h3;
            b = h3 + h4 - h5;
            c = h5 - h4;
        }
    }

    // Calculate height
    return (float)((a * x) + (b * y) + c) * m_gridIntHeightMultiplier + m_gridHeight;
}

float GridMap::getSteepest(float x, float y) const
{
    if (m_gridGetHeight == &GridMap::getHeightFromFlat)
        return 0.0f;
    if (!m_V8 || !m_V9)
        return std::numeric_limits<float>::infinity();

    int const row = int(MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS)) & (MAP_RESOLUTION - 1);
    int const column = int(MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS)) & (MAP_RESOLUTION - 1);
    if (isHole(row, column))
        return std::numeric_limits<float>::infinity();

    auto steepest = [&](auto const* corners, auto const* middles)
    {
        // The corners as getHeightFromFloat has them, and twice the middle
        float const h1 = corners[row * 129 + column], h2 = corners[(row + 1) * 129 + column];
        float const h3 = corners[row * 129 + column + 1], h4 = corners[(row + 1) * 129 + column + 1];
        float const h5 = 2.0f * middles[row * 128 + column];
        // Of the four triangles
        float const slopes[4][2] = { { h2 - h1, h5 - h1 - h2 }, { h5 - h1 - h3, h3 - h1 }, { h2 + h4 - h5, h4 - h2 }, { h4 - h3, h3 + h4 - h5 } };
        float most = 0.0f;
        for (auto const& slope : slopes)
            most = std::max(most, slope[0] * slope[0] + slope[1] * slope[1]);
        return std::sqrt(most) * (MAP_RESOLUTION / SIZE_OF_GRIDS);
    };
    if (m_gridGetHeight == &GridMap::getHeightFromUint8)
        return steepest(m_uint8_V9, m_uint8_V8) * m_gridIntHeightMultiplier;
    if (m_gridGetHeight == &GridMap::getHeightFromUint16)
        return steepest(m_uint16_V9, m_uint16_V8) * m_gridIntHeightMultiplier;
    return steepest(m_V9, m_V8);
}

float GridMap::getLiquidLevel(float x, float y) const
{
    if (!m_liquid_map)
        return m_liquidLevel;

    x = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    y = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

    int cx_int = ((int)x & (MAP_RESOLUTION - 1)) - m_liquid_offY;
    int cy_int = ((int)y & (MAP_RESOLUTION - 1)) - m_liquid_offX;

    if (cx_int < 0 || cx_int >= m_liquid_height)
        return INVALID_HEIGHT_VALUE;

    if (cy_int < 0 || cy_int >= m_liquid_width)
        return INVALID_HEIGHT_VALUE;

    return m_liquid_map[cx_int * m_liquid_width + cy_int];
}

uint8 GridMap::getTerrainType(float x, float y) const
{
    if (!m_liquidFlags)
        return (uint8)m_liquidGlobalFlags;

    x = 16 * (32 - x / SIZE_OF_GRIDS);
    y = 16 * (32 - y / SIZE_OF_GRIDS);
    int lx = (int)x & 15;
    int ly = (int)y & 15;
    return m_liquidFlags[lx * 16 + ly];
}

uint8 GridMap::GetLiquidType(int idx, float x, float y, uint32& entry) const
{
    uint8 type = m_liquidFlags ? m_liquidFlags[idx] : m_liquidGlobalFlags;
    entry = m_liquidEntry ? m_liquidEntry[idx] : m_liquidGlobalEntry;
    if (LiquidTypeEntry const* liquidEntry = sTerrainMgr.GetLiquidType(entry))
    {
        entry = liquidEntry->Id;
        type &= MAP_LIQUID_TYPE_DEEP_WATER;
        uint32 liqTypeIdx = liquidEntry->Type;
        if (entry < 21)
        {
            if (const auto *areaEntry = AreaEntry::GetById(getArea(x, y)))
            {
                uint32 overrideLiquid = areaEntry->LiquidTypeId;
                if (!overrideLiquid && !areaEntry->IsZone())
                {
                    areaEntry = AreaEntry::GetById(areaEntry->ZoneId);
                    if (areaEntry)
                        overrideLiquid = areaEntry->LiquidTypeId;
                }

                if (LiquidTypeEntry const* liq = sTerrainMgr.GetLiquidType(overrideLiquid))
                {
                    entry = overrideLiquid;
                    liqTypeIdx = liq->Type;
                }
            }
        }

        type |= (1 << liqTypeIdx) | (type & MAP_LIQUID_TYPE_DEEP_WATER);
    }
    return type;
}

bool GridMap::HasLiquid(uint8 types, int gridX, int gridY) const
{
    if (!m_liquidFlags && !m_liquidGlobalFlags)
        return false;
    for (int i = 0; i < 16; ++i)
        for (int j = 0; j < 16; ++j)
            if (HasLiquidAt(types, (32 - gridY - (i + 0.5f) / 16) * SIZE_OF_GRIDS, (32 - gridX - (j + 0.5f) / 16) * SIZE_OF_GRIDS))
                return true;
    return false;
}

bool GridMap::HasLiquidAt(uint8 types, float x, float y) const
{
    if (!m_liquidFlags && !m_liquidGlobalFlags)
        return false;
    // The type is the same all over a chunk.
    int const row = int(16 * (32 - x / SIZE_OF_GRIDS)) & 15, column = int(16 * (32 - y / SIZE_OF_GRIDS)) & 15;
    uint32 entry;
    return (GetLiquidType(row * 16 + column, x, y, entry) & types) != 0;
}

// Get water state on map
GridMapLiquidStatus GridMap::getLiquidStatus(float x, float y, float z, uint8 ReqLiquidType, GridMapLiquidData* data)
{
    // Check water type (if no water return)
    if (!m_liquidFlags && !m_liquidGlobalFlags)
        return LIQUID_MAP_NO_WATER;

    // Get cell
    float cx = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    float cy = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

    int x_int = (int)cx & (MAP_RESOLUTION - 1);
    int y_int = (int)cy & (MAP_RESOLUTION - 1);

    // Check water type in cell
    int idx = (x_int >> 3) * 16 + (y_int >> 3);
    uint32 entry;
    uint8 const type = GetLiquidType(idx, x, y, entry);

    if (type == 0)
        return LIQUID_MAP_NO_WATER;

    // Check req liquid type mask
    if (ReqLiquidType && !(ReqLiquidType & type))
        return LIQUID_MAP_NO_WATER;

    // Check water level:
    // Check water height map
    int lx_int = x_int - m_liquid_offY;
    if (lx_int < 0 || lx_int >= m_liquid_height)
        return LIQUID_MAP_NO_WATER;

    int ly_int = y_int - m_liquid_offX;
    if (ly_int < 0 || ly_int >= m_liquid_width)
        return LIQUID_MAP_NO_WATER;

    // Get water level
    float liquid_level = m_liquid_map ? m_liquid_map[lx_int * m_liquid_width + ly_int] : m_liquidLevel;

    // Get ground level (sub 0.2 for fix some errors)
    float ground_level = getHeight(x, y);

    // Check water level and ground level
    if (liquid_level < ground_level || z < ground_level - 2)
        return LIQUID_MAP_NO_WATER;

    // All ok in water -> store data
    if (data)
    {
        data->entry = entry;
        data->type_flags = type;
        data->level = liquid_level;
        data->depth_level = ground_level;
    }

    // For speed check as int values
    int delta = int((liquid_level - z) * 10);

    // Get position delta
    if (delta > 20)                                         // Under water
        return LIQUID_MAP_UNDER_WATER;

    if (delta > 0)                                          // In water
        return LIQUID_MAP_IN_WATER;

    if (delta > -1)                                         // Walk on water
        return LIQUID_MAP_WATER_WALK;
    // Above water
    return LIQUID_MAP_ABOVE_WATER;
}

bool GridMap::ExistMap(uint32 mapid, int gx, int gy)
{
    int len = sWorld.GetDataPath().length() + strlen("maps/%03u%02u%02u.map") + 1;
    char* tmp = new char[len];
    snprintf(tmp, len, (char*)(sWorld.GetDataPath() + "maps/%03u%02u%02u.map").c_str(), mapid, gy, gx);

    FILE* pf = fopen(tmp, "rb");

    if (!pf)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Check existing of map file '%s': not exist!", tmp);
        delete[] tmp;
        return false;
    }

    GridMapFileHeader header;
    IgnoreResult(fread(&header, sizeof(header), 1, pf));
    if (header.mapMagic     != *((uint32 const*)(MAP_MAGIC)) ||
            header.versionMagic != *((uint32 const*)(MAP_VERSION_MAGIC)))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Map file '%s' is non-compatible version (outdated?). Please, create new using ad.exe program.", tmp);
        delete[] tmp;
        fclose(pf);                                         // close file before return
        return false;
    }

    delete[] tmp;
    fclose(pf);
    return true;
}

bool GridMap::ExistVMap(uint32 mapid, int gx, int gy)
{
    if (VMAP::IVMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager())
    {
        if (vmgr->isMapLoadingEnabled())
        {
            // x and y are swapped !! => fixed now
            bool exists = vmgr->existsMap((sWorld.GetDataPath() + "vmaps").c_str(),  mapid, gx, gy);
            if (!exists)
            {
                std::string name = vmgr->getDirFileName(mapid, gx, gy);
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "VMap file '%s' is missing or point to wrong version vmap file, redo vmaps with latest vmap_assembler.exe program", (sWorld.GetDataPath() + "vmaps/" + name).c_str());
                return false;
            }
        }
    }

    return true;
}

//////////////////////////////////////////////////////////////////////////
TerrainInfo::TerrainInfo(uint32 mapid) : m_mapId(mapid)
{
    for (int k = 0; k < MAX_NUMBER_OF_GRIDS; ++k)
    {
        for (int i = 0; i < MAX_NUMBER_OF_GRIDS; ++i)
        {
            m_GridMaps[i][k] = nullptr;
            m_GridRef[i][k] = 0;
        }
    }

    // clean up GridMap objects every minute
    uint32 const iCleanUpInterval = 60;
    // schedule start randlomly
    uint32 const iRandomStart = urand(20, 40);

    i_timer.SetInterval(iCleanUpInterval * 1000);
    i_timer.SetCurrent(iRandomStart * 1000);
}

void TerrainInfo::LoadAll()
{
    for (int k = 0; k < MAX_NUMBER_OF_GRIDS; ++k)
        for (int i = 0; i < MAX_NUMBER_OF_GRIDS; ++i)
            Load(i, k);
}

TerrainInfo::~TerrainInfo()
{
    MMAP::MMapFactory::createOrGetMMapManager()->unloadMap(m_mapId);

    for (int k = 0; k < MAX_NUMBER_OF_GRIDS; ++k)
        for (const auto& itr : m_GridMaps)
            delete itr[k];

    VMAP::VMapFactory::createOrGetVMapManager()->unloadMap(m_mapId);
}

GridMap* TerrainInfo::Load(uint32 const x, uint32 const y)
{
    MANGOS_ASSERT(x < MAX_NUMBER_OF_GRIDS);
    MANGOS_ASSERT(y < MAX_NUMBER_OF_GRIDS);

    // reference grid as a first step
    RefGrid(x, y);

    // quick check if GridMap already loaded
    GridMap* pMap = m_GridMaps[x][y];
    if (!pMap)
        pMap = LoadMapAndVMap(x, y);

    return pMap;
}

// schedule lazy GridMap object cleanup
void TerrainInfo::Unload(uint32 const x, uint32 const y)
{
    MANGOS_ASSERT(x < MAX_NUMBER_OF_GRIDS);
    MANGOS_ASSERT(y < MAX_NUMBER_OF_GRIDS);

    if (m_GridMaps[x][y])
    {
        // decrease grid reference count...
        if (UnrefGrid(x, y) == 0)
        {
            // TODO: add your additional logic here
        }
    }
}

// call this method only
void TerrainInfo::CleanUpGrids(uint32 const diff)
{
    i_timer.Update(diff);
    if (!i_timer.Passed())
        return;

    for (int y = 0; y < MAX_NUMBER_OF_GRIDS; ++y)
    {
        for (int x = 0; x < MAX_NUMBER_OF_GRIDS; ++x)
        {
            int16 const& iRef = m_GridRef[x][y];
            GridMap* pMap = m_GridMaps[x][y];

            // delete those GridMap objects which have refcount = 0
            if (pMap && iRef == 0)
            {
                m_GridMaps[x][y] = nullptr;
                // unload the path graph's tile, before the grid that it has its heights from
                MMAP::MMapFactory::createOrGetMMapManager()->unloadMap(m_mapId, x, y);

                // delete grid data if reference count == 0
                pMap->unloadData();
                delete pMap;

                // unload VMAPS...
                VMAP::VMapFactory::createOrGetVMapManager()->unloadMap(m_mapId, x, y);
            }
        }
    }

    i_timer.Reset();
}

int TerrainInfo::RefGrid(uint32 const& x, uint32 const& y)
{
    MANGOS_ASSERT(x < MAX_NUMBER_OF_GRIDS);
    MANGOS_ASSERT(y < MAX_NUMBER_OF_GRIDS);

    LOCK_GUARD _lock(m_refMutex);
    return (m_GridRef[x][y] += 1);
}

int TerrainInfo::UnrefGrid(uint32 const& x, uint32 const& y)
{
    MANGOS_ASSERT(x < MAX_NUMBER_OF_GRIDS);
    MANGOS_ASSERT(y < MAX_NUMBER_OF_GRIDS);

    int16& iRef = m_GridRef[x][y];

    LOCK_GUARD _lock(m_refMutex);
    if (iRef > 0)
        return (iRef -= 1);

    return 0;
}

float TerrainInfo::GetHeightStatic(float x, float y, float z, bool useVmaps/*=true*/, float maxSearchDist/*=DEFAULT_HEIGHT_SEARCH*/) const
{
    float mapHeight = VMAP_INVALID_HEIGHT_VALUE;            // Store Height obtained by maps
    float vmapHeight = VMAP_INVALID_HEIGHT_VALUE;           // Store Height obtained by vmaps (in "corridor" of z (or slightly above z)

    float z2 = z;
    if (maxSearchDist != MAX_FALL_DISTANCE) // do not search up for falling case
        z2 += 2.0f;

    // find raw .map surface under Z coordinates (or well-defined above)
    if (GridMap* gmap = const_cast<TerrainInfo*>(this)->GetGrid(x, y))
        mapHeight = gmap->getHeight(x, y);

    if (useVmaps)
    {
        VMAP::IVMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager();
        if (vmgr->isHeightCalcEnabled())
        {
            // if mapHeight has been found search vmap height at least until mapHeight point
            // this prevent case when original Z "too high above ground and vmap height search fail"
            // this will not affect most normal cases (no map in instance, or stay at ground at continent)
            if (mapHeight > INVALID_HEIGHT && z2 - mapHeight > maxSearchDist)
                maxSearchDist = z2 - mapHeight + 1.0f;      // 1.0 make sure that we not fail for case when map height near but above for vamp height

            // look from a bit higher pos to find the floor
            vmapHeight = vmgr->getHeight(GetMapId(), x, y, z2, maxSearchDist);

            // if not found in expected range, look for infinity range (case of far above floor, but below terrain-height)
            // Not from above the terrain: the search went down to it, and a floor under it is not taken below.
            bool const isAboveTerrain = mapHeight > INVALID_HEIGHT && mapHeight <= z2 && mapHeight <= z + 1.0f;
            if (vmapHeight <= INVALID_HEIGHT && !isAboveTerrain)
                vmapHeight = vmgr->getHeight(GetMapId(), x, y, z2, 10000.0f);

            // look upwards
            if (vmapHeight <= INVALID_HEIGHT && mapHeight > z2 && std::abs(z2 - mapHeight) > 30.f)
                vmapHeight = vmgr->getHeight(GetMapId(), x, y, z2, -maxSearchDist);

            // still not found, look near terrain height
            if (vmapHeight <= INVALID_HEIGHT && mapHeight > INVALID_HEIGHT && z2 < mapHeight)
                vmapHeight = vmgr->getHeight(GetMapId(), x, y, mapHeight + 2.0f, DEFAULT_HEIGHT_SEARCH);
        }
    }

    // mapHeight set for any above raw ground Z or <= INVALID_HEIGHT
    // vmapheight set for any under Z value or <= INVALID_HEIGHT
    if (vmapHeight > INVALID_HEIGHT)
    {
        if (mapHeight > INVALID_HEIGHT)
        {
            // we have mapheight and vmapheight and must select more appropriate

            // we are already under the surface or vmap height above map height
            if (z + 1.0f  < mapHeight || vmapHeight > mapHeight)
                return vmapHeight;
            return mapHeight;                               // better use .map surface height
        }
        else
            return vmapHeight;                              // we have only vmapHeight (if have)
    }

    return mapHeight;
}


inline bool IsOutdoorWMO(uint32 mogpFlags)
{
    return (mogpFlags & 0x8000) != 0;
}

bool TerrainInfo::IsOutdoors(float x, float y, float z) const
{
    uint32 mogpFlags;
    int32 adtId, rootId, groupId;

    // no wmo found? -> outside by default
    if (!GetAreaInfo(x, y, z, mogpFlags, adtId, rootId, groupId))
        return true;

    return IsOutdoorWMO(mogpFlags);
}

bool TerrainInfo::GetAreaInfo(float x, float y, float z, uint32& flags, int32& adtId, int32& rootId, int32& groupId) const
{
    // We build a ray decreasing z and finding the first floor.
    // We need to increase z a bit, if we are slightly undermap
    z += 1.0f;
    float vmap_z = z;
    VMAP::IVMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager();
    if (vmgr->getAreaInfo(GetMapId(), x, y, vmap_z, flags, adtId, rootId, groupId))
    {
        // check if there's terrain between player height and object height
        if (GridMap* gmap = const_cast<TerrainInfo*>(this)->GetGrid(x, y))
        {
            float _mapheight = gmap->getHeight(x, y);
            // z + 2.0f condition taken from GetHeightStatic(), not sure if it's such a great choice...
            if (z + 2.0f > _mapheight &&  _mapheight > vmap_z)
                return false;
        }
        return true;
    }
    return false;
}

uint16 TerrainInfo::GetAreaFlag(float x, float y, float z, bool* isOutdoors) const
{
    uint32 mogpFlags = 0;
    int32 adtId, rootId, groupId;
    WMOAreaTableEntry const* wmoEntry = nullptr;
    AreaEntry const* atEntry = nullptr;
    bool haveAreaInfo = false;

    if (GetAreaInfo(x, y, z, mogpFlags, adtId, rootId, groupId))
    {
        haveAreaInfo = true;
        wmoEntry = GetWMOAreaTableEntryByTripple(rootId, adtId, groupId);
        if (wmoEntry)
            atEntry = AreaEntry::GetById(wmoEntry->areaId);
    }

    uint16 areaflag;
    if (atEntry)
        areaflag = atEntry->ExploreFlag;
    else
    {
        if (GridMap* gmap = const_cast<TerrainInfo*>(this)->GetGrid(x, y))
            areaflag = gmap->getArea(x, y);
        // this used while not all *.map files generated (instances)
        else
            areaflag = AreaEntry::GetFlagByMapId(GetMapId());
    }

    if (isOutdoors)
    {
        if (haveAreaInfo)
            *isOutdoors = IsOutdoorWMO(mogpFlags);
        else
            *isOutdoors = true;
    }
    return areaflag;
}

uint8 TerrainInfo::GetTerrainType(float x, float y) const
{
    if (GridMap* gmap = const_cast<TerrainInfo*>(this)->GetGrid(x, y))
        return gmap->getTerrainType(x, y);
    return 0;
}

uint32 TerrainInfo::GetAreaId(float x, float y, float z) const
{
    return TerrainManager::GetAreaIdByAreaFlag(GetAreaFlag(x, y, z), m_mapId);
}

uint32 TerrainInfo::GetZoneId(float x, float y, float z) const
{
    return TerrainManager::GetZoneIdByAreaFlag(GetAreaFlag(x, y, z), m_mapId);
}

void TerrainInfo::GetZoneAndAreaId(uint32& zoneid, uint32& areaid, float x, float y, float z) const
{
    TerrainManager::GetZoneAndAreaIdByAreaFlag(zoneid, areaid, GetAreaFlag(x, y, z), m_mapId);
}

GridMapLiquidStatus TerrainInfo::getLiquidStatus(float x, float y, float z, uint8 ReqLiquidType, GridMapLiquidData* data) const
{
    GridMapLiquidStatus result = LIQUID_MAP_NO_WATER;
    VMAP::IVMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager();
    uint32 liquid_type = 0;
    float liquid_level = INVALID_HEIGHT_VALUE;
    // The floor of the building that the place is in. Without one it takes a search, which is only made for water.
    float const unknown = -std::numeric_limits<float>::max();
    float ground_level = unknown;

    if (vmgr->GetLiquidLevel(GetMapId(), x, y, z, ReqLiquidType, liquid_level, ground_level, liquid_type))
    {
        //sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "getLiquidStatus(): vmap liquid level: %f ground: %f type: %u", liquid_level, ground_level, liquid_type);
        // Check water level and ground level
        if (liquid_level > ground_level && z > ground_level - 2)
        {
            // All ok in water -> store data
            if (data)
            {
                uint32 liquidFlagType = 0;
                if (LiquidTypeEntry const* liq = sTerrainMgr.GetLiquidType(liquid_type))
                    liquidFlagType = liq->Type;

                if (liquid_type && liquid_type < 21)
                {
                    if (AreaEntry const* area = AreaEntry::GetByAreaFlagAndMap(GetAreaFlag(x, y, z), GetMapId()))
                    {
                        uint32 overrideLiquid = area->LiquidTypeId;
                        if (!overrideLiquid && area->ZoneId)
                        {
                            area = AreaEntry::GetById(area->ZoneId);
                            if (area)
                                overrideLiquid = area->LiquidTypeId;
                        }

                        if (LiquidTypeEntry const* liq = sTerrainMgr.GetLiquidType(overrideLiquid))
                        {
                            liquid_type = overrideLiquid;
                            liquidFlagType = liq->Type;
                        }
                    }
                }

                data->level = liquid_level;
                data->depth_level = ground_level;

                data->entry = liquid_type;
                data->type_flags = 1 << liquidFlagType;
            }

            // For speed check as int values
            int delta = int((liquid_level - z) * 10);

            // Get position delta
            if (delta > 20)                   // Under water
                return LIQUID_MAP_UNDER_WATER;
            if (delta > 0)                    // In water
                return LIQUID_MAP_IN_WATER;
            if (delta > -1)                   // Walk on water
                return LIQUID_MAP_WATER_WALK;
            result = LIQUID_MAP_ABOVE_WATER;
        }
    }
    else if (GridMap* gmap = const_cast<TerrainInfo*>(this)->GetGrid(x, y))
    {
        GridMapLiquidData map_data{};
        GridMapLiquidStatus map_result = gmap->getLiquidStatus(x, y, z, ReqLiquidType, &map_data);
        // Not override LIQUID_MAP_ABOVE_WATER with LIQUID_MAP_NO_WATER:
        if (map_result != LIQUID_MAP_NO_WATER && ground_level == unknown)
            ground_level = GetHeightStatic(x, y, z, true, DEFAULT_WATER_SEARCH);
        if (map_result != LIQUID_MAP_NO_WATER && (map_data.level > ground_level))
        {
            if (data)
                *data = map_data;

            return map_result;
        }
    }
    return result;
}

#define JUMP_HEIGHT 0.6f

// check if creature is in water and have enough space to swim
bool TerrainInfo::IsSwimmable(float x, float y, float z, float radius /*= 1.5f*/, GridMapLiquidData* data /*= 0*/) const
{
    // Check surface in x, y point for liquid
    if (const_cast<TerrainInfo*>(this)->GetGrid(x, y))
    {
        GridMapLiquidData liquid_status;
        GridMapLiquidData* liquid_ptr = data ? data : &liquid_status;
        auto const status = getLiquidStatus(x, y, z, MAP_ALL_LIQUIDS, liquid_ptr);
        if (status == LIQUID_MAP_IN_WATER || status == LIQUID_MAP_UNDER_WATER || status == LIQUID_MAP_WATER_WALK ||
           ((status == LIQUID_MAP_ABOVE_WATER) && (liquid_ptr->level + JUMP_HEIGHT >= z)))
        {
            if (liquid_ptr->level - liquid_ptr->depth_level > radius) // is unit have enough space to swim
                return true;
        }
    }
    return false;
}

bool TerrainInfo::IsInWater(float x, float y, float z, GridMapLiquidData* data) const
{
    // Check surface in x, y point for liquid
    ASSERT(MaNGOS::IsValidMapCoord(x, y, z));
    if (const_cast<TerrainInfo*>(this)->GetGrid(x, y))
    {
        GridMapLiquidData liquid_status;
        GridMapLiquidData* liquid_ptr = data ? data : &liquid_status;
        auto const status = getLiquidStatus(x, y, z, MAP_ALL_LIQUIDS, liquid_ptr);
        if (status == LIQUID_MAP_IN_WATER || status == LIQUID_MAP_UNDER_WATER)
            return true;
    }
    return false;
}

bool TerrainInfo::IsUnderWater(float x, float y, float z) const
{
    ASSERT(MaNGOS::IsValidMapCoord(x, y, z));
    if (const_cast<TerrainInfo*>(this)->GetGrid(x, y))
    {
        if (getLiquidStatus(x, y, z, MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN)&LIQUID_MAP_UNDER_WATER)
            return true;
    }
    return false;
}

/**
 * Function find higher form water or ground height for current floor
 *
 * @param x, y, z    Coordinates original point at floor level
 *
 * @param pGround    optional arg for retrun calculated by function work ground height, it let avoid in caller code recalculate height for point if it need
 *
 * @param swim       z coordinate can be calculated for select above/at or under z coordinate (for fly or swim/walking by bottom)
 *                   in last cases for in water returned under water height for avoid client set swimming unit as saty at water.
 *
 * @return           calculated z coordinate
 */
float TerrainInfo::GetWaterOrGroundLevel(Position const& position, float* pGround, bool swim) const
{
    return GetWaterOrGroundLevel(position.x, position.y, position.z, pGround, swim);
}
float TerrainInfo::GetWaterOrGroundLevel(float x, float y, float z, float* pGround /*= nullptr*/, bool swim /*= false*/) const
{
    if (const_cast<TerrainInfo*>(this)->GetGrid(x, y))
    {
        // we need ground level (including grid height version) for proper return water level in point
        float ground_z = GetHeightStatic(x, y, z, true, DEFAULT_WATER_SEARCH);
        if (pGround)
            *pGround = ground_z;

        GridMapLiquidData liquid_status;

        GridMapLiquidStatus res = getLiquidStatus(x, y, ground_z, MAP_ALL_LIQUIDS, &liquid_status);
        return std::max(res ? (swim ? liquid_status.level - 2.0f : liquid_status.level) : ground_z, ground_z);
    }

    return VMAP_INVALID_HEIGHT_VALUE;
}

GridMap* TerrainInfo::GetGrid(float const x, float const y)
{
    // Giperion Elysium: It's reversed. That's ok
    int gx = (int)(32 - y / SIZE_OF_GRIDS);                 // grid x
    int gy = (int)(32 - x / SIZE_OF_GRIDS);                 // grid y

    // quick check if GridMap already loaded
    GridMap* pMap = m_GridMaps[gx][gy];
    if (!pMap)
        pMap = LoadMapAndVMap(gx, gy);

    return pMap;
}

// What a tile of the path graph asks its grid
class GridTerrain : public Pathing::TerrainSource
{
    public:
        GridTerrain(TerrainInfo const& terrain, GridMap& grid, int x, int y) : m_owner(terrain), m_grid(grid), m_x(x), m_y(y) {}

        float GetHeight(float x, float y) const override { return m_grid.getHeight(x, y); }
        float GetSteepest(float x, float y) const override { return m_grid.getSteepest(x, y); }

        uint32 GetLiquid(Vector3 const& place, bool inObject) const override
        {
            Vector3 position = place;
            if (!MoveInside(position))
                return 0;

            GridMapLiquidData data;
            GridMapLiquidStatus const status = inObject ? m_owner.getLiquidStatus(position.x, position.y, position.z, MAP_ALL_LIQUIDS, &data) :
                m_grid.getLiquidStatus(position.x, position.y, position.z, MAP_ALL_LIQUIDS, &data);
            if (status == LIQUID_MAP_NO_WATER || status == LIQUID_MAP_ABOVE_WATER)
                return 0;
            if (data.type_flags & MAP_LIQUID_TYPE_MAGMA)
                return NAV_MAGMA;
            if (data.type_flags & MAP_LIQUID_TYPE_SLIME)
                return NAV_SLIME;
            return NAV_WATER;
        }

        bool HasBurning() const override { return m_grid.HasLiquid(MAP_LIQUID_TYPE_MAGMA | MAP_LIQUID_TYPE_SLIME, m_x, m_y); }
        bool HasBurningAt(float x, float y) const override { return m_grid.HasLiquidAt(MAP_LIQUID_TYPE_MAGMA | MAP_LIQUID_TYPE_SLIME, x, y); }

        bool CanStep(Vector3 const& from, Vector3 const& to) const override
        {
            static constexpr float FLOOR_TOLERANCE = 0.8f;
            Vector3 places[] = { from, to };
            for (Vector3& place : places)
            {
                if (!MoveInside(place))
                    return false;
                float const floor = m_owner.GetHeightStatic(place.x, place.y, place.z + 0.3f);
                if (std::fabs(floor - place.z) > FLOOR_TOLERANCE)
                    return false;
                place.z = floor;
            }

            // Over the edge of a step, and both ways: objects are only there from the outside.
            places[0].z = places[1].z = std::max(places[0].z, places[1].z);
            VMAP::IVMapManager* vmap = VMAP::VMapFactory::createOrGetVMapManager();
            for (float height : { 0.6f, 1.0f, 1.5f, 2.0f })
                for (int i = 0; i < 2; ++i)
                    if (vmap->FindCollisionModel(m_owner.GetMapId(), places[i].x, places[i].y, places[i].z + height,
                        places[1 - i].x, places[1 - i].y, places[1 - i].z + height))
                        return false;
            return true;
        }

    private:
        // False for a place in another grid. This one is asked while it loads, and holds the lock for that: when another one
        // is loaded for it, it waits for itself forever. On the border it is down to rounding which one a place is in, so it
        // is moved off there.
        bool MoveInside(Vector3& place) const
        {
            static constexpr float MARGIN = 0.05f;
            int x, y;
            Pathing::Graph::GetTileAt(place.x, place.y, x, y);
            if (x != m_x || y != m_y)
                return false;
            float const highX = (32 - m_y) * SIZE_OF_GRIDS, highY = (32 - m_x) * SIZE_OF_GRIDS;
            place.x = std::min(std::max(place.x, highX - SIZE_OF_GRIDS + MARGIN), highX - MARGIN);
            place.y = std::min(std::max(place.y, highY - SIZE_OF_GRIDS + MARGIN), highY - MARGIN);
            return true;
        }

        TerrainInfo const& m_owner;
        GridMap& m_grid;
        int m_x, m_y;
};

bool TerrainInfo::LoadPathing(uint32 const x, uint32 const y)
{
    if (x >= MAX_NUMBER_OF_GRIDS || y >= MAX_NUMBER_OF_GRIDS || !m_GridMaps[x][y])
        return false;
    return MMAP::MMapFactory::createOrGetMMapManager()->loadMap(m_mapId, x, y,
        std::unique_ptr<Pathing::TerrainSource>(new GridTerrain(*this, *m_GridMaps[x][y], x, y)));
}

GridMap* TerrainInfo::LoadMapAndVMap(uint32 const x, uint32 const y)
{
    // double checked lock pattern
    if (!m_GridMaps[x][y])
    {
        LOCK_GUARD lock(m_mutex);

        if (!m_GridMaps[x][y])
        {
            GridMap* map = new GridMap();

            // map file name
            int len = sWorld.GetDataPath().length() + strlen("maps/%03u%02u%02u.map") + 1;
            char* tmp = new char[len];
            snprintf(tmp, len, (char*)(sWorld.GetDataPath() + "maps/%03u%02u%02u.map").c_str(), m_mapId, y, x);

            if (!map->loadData(tmp))
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Error load map file: \n %s\n", tmp);
                // ASSERT(false);
            }

            delete[] tmp;
            m_GridMaps[x][y] = map;

            // load VMAPs for current map/grid...
            MapEntry const* mapEntry = sMapStorage.LookupEntry<MapEntry>(m_mapId);
            char const* mapName = mapEntry ? mapEntry->name : "UNNAMEDMAP\x0";

            int vmapLoadResult = VMAP::VMapFactory::createOrGetVMapManager()->loadMap((sWorld.GetDataPath() + "vmaps").c_str(),  m_mapId, x, y);
            switch (vmapLoadResult)
            {
                case VMAP::VMAP_LOAD_RESULT_OK:
                    break;
                case VMAP::VMAP_LOAD_RESULT_ERROR:
                    sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Could not load VMAP name:%s, id:%d, x:%d, y:%d (vmap rep.: x:%d, y:%d)", mapName, m_mapId, x, y, x, y);
                    break;
                case VMAP::VMAP_LOAD_RESULT_IGNORED:
                    sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Ignored VMAP name:%s, id:%d, x:%d, y:%d (vmap rep.: x:%d, y:%d)", mapName, m_mapId, x, y, x, y);
                    break;
            }

            LoadPathing(x, y);
        }
    }

    return  m_GridMaps[x][y];
}

float TerrainInfo::GetWaterLevel(float x, float y, float z, float* pGround /*= nullptr*/) const
{
    if (const_cast<TerrainInfo*>(this)->GetGrid(x, y))
    {
        // we need ground level (including grid height version) for proper return water level in point
        float ground_z = GetHeightStatic(x, y, z, true, DEFAULT_WATER_SEARCH);
        if (pGround)
            *pGround = ground_z;

        GridMapLiquidData liquid_status;

        GridMapLiquidStatus res = getLiquidStatus(x, y, ground_z, MAP_ALL_LIQUIDS, &liquid_status);
        if (!res)
            return VMAP_INVALID_HEIGHT_VALUE;

        return liquid_status.level;
    }

    return VMAP_INVALID_HEIGHT_VALUE;
}

//////////////////////////////////////////////////////////////////////////
typedef MaNGOS::ClassLevelLockable<TerrainManager, std::mutex> TerrainManagerLock;
INSTANTIATE_SINGLETON_2(TerrainManager, TerrainManagerLock);
INSTANTIATE_CLASS_MUTEX(TerrainManager, std::mutex);

TerrainManager::TerrainManager()
{
    mLiquidTypes.resize(22);
    mLiquidTypes[1] = std::make_unique<LiquidTypeEntry>(1, 1, 3, 0);
    mLiquidTypes[2] = std::make_unique<LiquidTypeEntry>(2, 7, 3, 0);
    mLiquidTypes[3] = std::make_unique<LiquidTypeEntry>(3, 13, 0, 0);
    mLiquidTypes[4] = std::make_unique<LiquidTypeEntry>(4, 19, 2, 0);
    mLiquidTypes[21] = std::make_unique<LiquidTypeEntry>(21, 25, 2, 28801);
}

TerrainManager::~TerrainManager()
{
    for (auto& it : i_TerrainMap)
        delete it.second;
}

TerrainInfo* TerrainManager::LoadTerrain(uint32 const mapId)
{
    Guard _guard(*this);

    TerrainInfo* ptr = nullptr;
    TerrainDataMap::const_iterator iter = i_TerrainMap.find(mapId);
    if (iter == i_TerrainMap.end())
    {
        ptr = new TerrainInfo(mapId);
        i_TerrainMap[mapId] = ptr;
    }
    else
        ptr = (*iter).second;

    return ptr;
}

void TerrainManager::UnloadTerrain(uint32 const mapId)
{
    if (sWorld.getConfig(CONFIG_BOOL_GRID_UNLOAD) == 0)
        return;

    Guard _guard(*this);

    TerrainDataMap::iterator iter = i_TerrainMap.find(mapId);
    if (iter != i_TerrainMap.end())
    {
        TerrainInfo* ptr = (*iter).second;
        // lets check if this object can be actually freed
        if (!ptr->IsReferenced())
        {
            i_TerrainMap.erase(iter);
            delete ptr;
        }
    }
}

void TerrainManager::Update(uint32 const diff)
{
    // global garbage collection for GridMap objects and VMaps
    for (auto& iter : i_TerrainMap)
        iter.second->CleanUpGrids(diff);
}

void TerrainManager::UnloadAll()
{
    for (auto& it : i_TerrainMap)
        delete it.second;

    i_TerrainMap.clear();
}

uint32 TerrainManager::GetAreaIdByAreaFlag(uint16 areaflag, uint32 map_id)
{
    const auto *entry = AreaEntry::GetByAreaFlagAndMap(areaflag, map_id);

    if (entry)
        return entry->Id;
    return 0;
}

uint32 TerrainManager::GetZoneIdByAreaFlag(uint16 areaflag, uint32 map_id)
{
    const auto *entry = AreaEntry::GetByAreaFlagAndMap(areaflag, map_id);

    if (entry)
        return !entry->IsZone() ? entry->ZoneId : entry->Id;
    return 0;
}

void TerrainManager::GetZoneAndAreaIdByAreaFlag(uint32& zoneid, uint32& areaid, uint16 areaflag, uint32 map_id)
{
    const auto *entry = AreaEntry::GetByAreaFlagAndMap(areaflag, map_id);

    areaid = entry ? entry->Id : 0;
    zoneid = entry ? (!entry->IsZone() ? entry->ZoneId : entry->Id) : 0;
}
