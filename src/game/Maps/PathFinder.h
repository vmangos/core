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

#ifndef MANGOS_PATH_FINDER_H
#define MANGOS_PATH_FINDER_H

#include "Path.h"
#include "MoveMapSharedDefines.h"
#include "PathGraph.h"
#include "MoveSplineInitArgs.h"


using Movement::Vector3;
using Movement::PointsArray;

class Unit;
class GenericTransport;
struct GridMapLiquidData;

enum PathType
{
    PATHFIND_BLANK          = 0x0000,   // path not built yet
    PATHFIND_NORMAL         = 0x0001,   // normal path
    PATHFIND_SHORTCUT       = 0x0002,   // travel through obstacles, terrain, air, etc (old behavior)
    PATHFIND_INCOMPLETE     = 0x0004,   // we have partial path to follow - getting closer to target
    PATHFIND_NOPATH         = 0x0008,   // no valid path at all or error in generating one
    PATHFIND_NOT_USING_PATH = 0x0010,   // used when we are either flying/swiming or on map w/o mmaps
    PATHFIND_DEST_FORCED    = 0x0020,   // NOSTALRIUS: forced destination
    PATHFIND_FLYPATH        = 0x0040,
    PATHFIND_UNDERWATER     = 0x0080,
    PATHFIND_CASTER         = 0x0100,
};

class PathInfo
{
    public:
        PathInfo(Unit const* owner);
        ~PathInfo();

        // return value : true if new path was calculated
        bool calculate(float destX, float destY, float destZ, bool forceDest = false, bool offsets = false);
        bool calculate(Vector3 const& start, Vector3 dest, bool forceDest = false, bool offsets = false);

        void setUseStrightPath(bool useStraightPath) { m_useStraightPath = useStraightPath; };
        void setPathLengthLimit(float distance);

        inline void getStartPosition(float &x, float &y, float &z) { x = m_startPosition.x; y = m_startPosition.y; z = m_startPosition.z; }
        inline void getEndPosition(float &x, float &y, float &z) { x = m_endPosition.x; y = m_endPosition.y; z = m_endPosition.z; }
        inline void getActualEndPosition(float &x, float &y, float &z) { x = m_actualEndPosition.x; y = m_actualEndPosition.y; z = m_actualEndPosition.z; }

        inline Vector3 getStartPosition() const { return m_startPosition; }
        inline Vector3 getEndPosition() const { return m_endPosition; }
        inline Vector3 getActualEndPosition() const { return m_actualEndPosition; }

        inline PointsArray& getFullPath() { return m_pathPoints; }
        inline PointsArray const& getPath() const { return m_pathPoints; }
        inline PathType getPathType() const { return PathType(m_type); }
        // Nostalrius
        bool UpdateForCaster(Unit* pTarget, float castRange);
        bool UpdateForMelee(Unit* pTarget, float meleeReach);
        void CutPathWithDynamicLoS();
        float Length() const;
        void ExcludeSteepSlopes() { m_filter.exclude = NAV_STEEP_SLOPES; }
        // The node that a unit at this place stands on
        static Pathing::NodeRef FindWalkNode(Pathing::Graph const& graph, Vector3 const& point, Pathing::Filter const& filter, Vector3& closestPoint, float zSearchDist = 10.0f);
        void SetTransport(GenericTransport* t) { m_transport = t; }
        GenericTransport* GetTransport() const { return m_transport; }
        void FillTargetAllowedFlags(Unit* target);
    private:

        PointsArray     m_pathPoints;       // our actual (x,y,z) path to the target
        uint32          m_type;             // tells what kind of path this is

        bool           m_useStraightPath;  // type of path will be generated
        bool           m_forceDestination; // when set, we will always arrive at given point
        float          m_pathLengthLimit;  // the path is cut at this length, 0 for none

        Vector3        m_startPosition;    // {x, y, z} of current location
        Vector3        m_endPosition;      // {x, y, z} of the destination
        Vector3        m_actualEndPosition;  // {x, y, z} of the closest possible point to given destination
        GenericTransport*       m_transport;
        Unit const* const       m_sourceUnit;       // the unit that is moving
        uint32          m_targetAllowedFlags;

        Pathing::Filter m_filter;           // use single filter for all movements, update it when needed

        inline void setStartPosition(Vector3 const& point) { m_startPosition = point; }
        inline void setEndPosition(Vector3 const& point) { m_actualEndPosition = point; m_endPosition = point; }
        inline void setActualEndPosition(Vector3 const& point) { m_actualEndPosition = point; }

        inline void clear() { m_pathPoints.clear(); }
        static bool inRange(Vector3 const& p1, Vector3 const& p2, float r, float h);
        static float dist3DSqr(Vector3 const& p1, Vector3 const& p2);

        void BuildGraphPath(Pathing::Graph const& graph, Vector3 const& startPos, Vector3 const& dest);
        bool FindBottom(Vector3& point) const;
        void WalkOnBottom();
        void SwimAtDepth(bool fromStart, bool toEnd);
        void SetPathPoints(bool isComplete);
        void BuildShortcut();
        void BuildUnderwaterPath();
        void BuildPathWithoutMMaps(Vector3 const& start, Vector3 const& dest); // build path using only maps following terrain (no vmap or mmap)

        void createFilter();
};

typedef PathInfo PathFinder;

#endif
