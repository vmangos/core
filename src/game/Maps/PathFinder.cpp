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
#include "GridMap.h"
#include "Creature.h"
#include "PathFinder.h"
#include "Log.h"
#include "Map.h"
#include "Transport.h"
#include "Geometry.h"

////////////////// PathInfo //////////////////
PathInfo::PathInfo(Unit const* owner) :
    m_type(PATHFIND_BLANK), m_useStraightPath(false), m_forceDestination(false),
    m_pathLengthLimit(0.0f), m_transport(nullptr), m_sourceUnit(owner), m_targetAllowedFlags(0)
{
    //DEBUG_FILTER_LOG(LOG_FILTER_PATHFINDING, "++ PathFinder::PathInfo for %u \n", m_sourceUnit->GetGUIDLow());
    createFilter();
}

PathInfo::~PathInfo()
{
    //DEBUG_FILTER_LOG(LOG_FILTER_PATHFINDING, "++ PathInfo::~PathInfo() for %u \n", m_sourceUnit->GetGUID());
}

void PathInfo::setPathLengthLimit(float dist)
{
    m_pathLengthLimit = dist;
}

bool PathInfo::calculate(float destX, float destY, float destZ, bool forceDest, bool offsets)
{
    float x, y, z;
    m_sourceUnit->GetSafePosition(x, y, z, m_transport);

    return calculate(Vector3(x, y, z), Vector3(destX, destY, destZ), forceDest, offsets);
}

bool PathInfo::calculate(Vector3 const& start, Vector3 dest, bool forceDest, bool offsets)
{
    m_pathPoints.clear();
    m_forceDestination = forceDest;
    m_type = PATHFIND_BLANK;

    setEndPosition(dest);
    setStartPosition(start);

    MMAP::MMapManager* mmap = MMAP::MMapFactory::createOrGetMMapManager();
    Pathing::Graph const* graph;
    if (m_transport)
    {
        if (!offsets)
        {
            m_transport->CalculatePassengerOffset(dest.x, dest.y, dest.z);
            setEndPosition(dest);
        }
        graph = mmap->GetModelGraph(m_transport->GetDisplayId());
    }
    else if (!(graph = mmap->GetGraph(m_sourceUnit->GetMapId())))
    {
        BuildPathWithoutMMaps(start, dest);
        return true;
    }

    //DEBUG_FILTER_LOG(LOG_FILTER_PATHFINDING, "++ PathFinder::calculate() for %u \n", m_sourceUnit->GetGUIDLow());

    // we can run on map w/o pathing files, or where this tile has none (can we pass via not loaded tile on the way?)
    if (!graph || m_sourceUnit->HasUnitState(UNIT_STATE_IGNORE_PATHFINDING) ||
        !graph->HasTileAt(start.x, start.y) || !graph->HasTileAt(dest.x, dest.y))
    {
        BuildShortcut();
        m_type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);
        return true;
    }

    BuildGraphPath(*graph, start, dest);
    return true;
}

Pathing::NodeRef PathInfo::FindWalkNode(Pathing::Graph const& graph, Vector3 const& point, Pathing::Filter const& filter, Vector3& closestPoint, float zSearchDist)
{
    Pathing::NodeRef const node = graph.FindNode(point, filter, 5.0f, zSearchDist, closestPoint);
    // Do not select points over player pos
    if (node && closestPoint.z > point.z + 3.0f && !(graph.GetFlags(node) & (NAV_WATER | NAV_MAGMA | NAV_SLIME)))
        return 0;
    return node;
}

void PathInfo::BuildGraphPath(Pathing::Graph const& graph, Vector3 const& startPos, Vector3 const& endPos)
{
    bool const canSwimToDestination = m_sourceUnit->CanSwim() && (!m_sourceUnit->IsCreature() || m_sourceUnit->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_USE_SWIM_ANIMATION)) &&
                                      m_sourceUnit->CanSwimAtPosition(startPos) &&
                                      m_sourceUnit->CanSwimAtPosition(endPos);

    // First case : easy flying / swimming
    if (canSwimToDestination || m_sourceUnit->CanFly())
    {
        if (!m_sourceUnit->GetMap()->FindCollisionModel(startPos.x, startPos.y, startPos.z, endPos.x, endPos.y, endPos.z))
        {
            if (canSwimToDestination)
                BuildUnderwaterPath();
            else
            {
                BuildShortcut();
                m_type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH | PATHFIND_FLYPATH);
            }
            return;
        }
        else if (m_sourceUnit->CanFly())
            m_forceDestination = true;
    }

    // The target can stand where we may not go.
    Pathing::Filter startFilter, endFilter;
    startFilter.include = m_filter.include;
    endFilter.include = m_filter.include | m_targetAllowedFlags;

    Vector3 startPoint, endPoint;
    Pathing::NodeRef const startNode = FindWalkNode(graph, startPos, startFilter, startPoint);
    Pathing::NodeRef const endNode = FindWalkNode(graph, endPos, endFilter, endPoint);

    // there is nothing to walk on
    // make shortcut path and mark it as NOPATH ( with flying exception )
    // its up to caller how he will use this info
    if (!startNode || !endNode)
    {
        BuildShortcut();
        // Check for swimming or flying shortcut
        if ((!startNode && m_sourceUnit->GetTerrain()->IsSwimmable(startPos.x, startPos.y, startPos.z)) ||
            (!endNode && m_sourceUnit->GetTerrain()->IsSwimmable(endPos.x, endPos.y, endPos.z)))
            m_type = m_sourceUnit->CanSwim() ? PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH) : PATHFIND_NOPATH;
        else
            m_type = (m_sourceUnit->GetTypeId() == TYPEID_UNIT && ((Creature*)m_sourceUnit)->CanFly())
                     ? PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH | PATHFIND_FLYPATH) : PATHFIND_NOPATH;
        return;
    }

    // we may need a better number here
    if ((startPoint - startPos).length() > 7.0f || (endPoint - endPos).length() > 7.0f)
    {
        if (canSwimToDestination)
        {
            BuildUnderwaterPath();
            return;
        }

        if (m_sourceUnit->CanFly())
        {
            BuildShortcut();
            m_type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);
            return;
        }

        setActualEndPosition(endPoint);
        if (!(m_sourceUnit->CanSwim() && m_sourceUnit->CanSwimAtPosition(m_actualEndPosition)))
            m_type = PATHFIND_INCOMPLETE;
    }

    std::vector<Vector3> points;
    bool isComplete;
    if (!graph.FindPath(startNode, startPoint, endNode, endPoint, m_filter, m_useStraightPath, points, isComplete))
    {
        BuildShortcut();
        m_type = PATHFIND_NOPATH;
        return;
    }

    m_pathPoints.assign(points.begin(), points.end());
    SetPathPoints(isComplete);
}

void PathInfo::SetPathPoints(bool isComplete)
{
    // by now we know what type of path we can get
    m_type = isComplete && !(m_type & (PATHFIND_INCOMPLETE | PATHFIND_NOPATH)) ? PATHFIND_NORMAL : PATHFIND_INCOMPLETE;

    if (m_pathLengthLimit > 0.0f)
    {
        float length = 0.0f;
        for (size_t i = 1; i < m_pathPoints.size(); ++i)
        {
            float const step = (m_pathPoints[i] - m_pathPoints[i - 1]).length();
            if (length + step > m_pathLengthLimit)
            {
                m_pathPoints[i] = m_pathPoints[i - 1] + (m_pathPoints[i] - m_pathPoints[i - 1]) * ((m_pathLengthLimit - length) / step);
                m_pathPoints.resize(i + 1);
                break;
            }
            length += step;
        }
    }

    // already there, or no nearer to be had: a path always has two points
    if (m_pathPoints.size() == 1)
        m_pathPoints.push_back(m_pathPoints[0]);

    for (Vector3& point : m_pathPoints)
        m_sourceUnit->UpdateAllowedPositionZ(point.x, point.y, point.z);

    // first point is always our current location - we need the next one
    setActualEndPosition(m_pathPoints.back());

    // force the given destination, if needed
    bool forceDestination = (m_forceDestination && (!(m_type & PATHFIND_NORMAL) || !inRange(getEndPosition(), getActualEndPosition(), 1.0f, 1.0f)));
    if (forceDestination)
    {
        // we may want to keep partial subpath
        if (dist3DSqr(getActualEndPosition(), getEndPosition()) <
                0.3f * dist3DSqr(getStartPosition(), getEndPosition()))
        {
            setActualEndPosition(getEndPosition());
            m_pathPoints[m_pathPoints.size() - 1] = getEndPosition();
        }
        else
        {
            setActualEndPosition(getEndPosition());
            BuildShortcut();
        }

        m_type |= PATHFIND_DEST_FORCED;
        if (m_sourceUnit->CanFly())
            m_type |= PATHFIND_FLYPATH;
    }
}

void PathInfo::BuildShortcut()
{
    clear();

    // make two point path, our curr pos is the start, and dest is the end
    m_pathPoints.resize(2);

    // set start and a default next position
    m_pathPoints[0] = getStartPosition();
    m_pathPoints[1] = getActualEndPosition();

    m_type = PATHFIND_SHORTCUT;
    if (m_sourceUnit->CanFly())
        m_type |= PATHFIND_FLYPATH | PATHFIND_NORMAL;
}

void PathInfo::BuildUnderwaterPath()
{
    clear();

    // make two point path, our curr pos is the start, and dest is the end
    m_pathPoints.resize(2);

    // set start and a default next position
    m_pathPoints[0] = getStartPosition();
    m_pathPoints[1] = getActualEndPosition();

    GridMapLiquidData liquidData;
    uint32 liquidStatus = m_sourceUnit->GetTerrain()->getLiquidStatus(getActualEndPosition().x, getActualEndPosition().y, getActualEndPosition().z, MAP_ALL_LIQUIDS, &liquidData);
    // No water here ...
    if (liquidStatus == LIQUID_MAP_NO_WATER)
    {
        m_type = PATHFIND_SHORTCUT;
        if (m_sourceUnit->CanWalk())
        {
            // Find real height
            m_type |= PATHFIND_NORMAL;
            m_sourceUnit->UpdateGroundPositionZ(m_pathPoints[1].x, m_pathPoints[1].y, m_pathPoints[1].z);
        }
        else
        {
            m_type |= PATHFIND_INCOMPLETE;
            m_pathPoints[1] = getStartPosition();
        }
        return;
    }
    m_type = PATHFIND_BLANK;
    if (m_pathPoints[1].z > liquidData.level)
    {
        if (!m_sourceUnit->CanFly())
        {
            m_pathPoints[1].z = liquidData.level;
            if (m_pathPoints[1].z > (liquidData.level + 2))
                m_type |= PATHFIND_INCOMPLETE;
        }
    }
    if (!(m_type & PATHFIND_INCOMPLETE))
        m_type |= PATHFIND_NORMAL;
    m_type |= PATHFIND_UNDERWATER;
}

static constexpr float ORIENTATION_OFFSETS[] =
{
    0,
    (M_PI_F / 6.0f) * 1,
    (M_PI_F / 6.0f) * 11,
    (M_PI_F / 6.0f) * 2,
    (M_PI_F / 6.0f) * 10,
    (M_PI_F / 6.0f) * 3,
    (M_PI_F / 6.0f) * 9,
    (M_PI_F / 6.0f) * 4,
    (M_PI_F / 6.0f) * 8,
    (M_PI_F / 6.0f) * 5,
    (M_PI_F / 6.0f) * 7,
    (M_PI_F / 6.0f) * 6,
};

static constexpr float STEP_SIZE = 3.0f;

bool BuildPathStep(Vector3 const& currentPos, Vector3 const& targetPos, Map const* pMap, std::vector<Vector3>& fullPath, std::vector<Vector3>& checkedPositions, uint32& stepsRemaining, float angle)
{
    float const currentDistance = Geometry::GetDistance3D(targetPos, currentPos);
    if (currentDistance < (STEP_SIZE + 1))
        return true;

    if (!stepsRemaining)
        return false;

    stepsRemaining--;

    for (int i = 0; i < 12; i++)
    {
        Vector3 newPos;
        Geometry::GetNearPoint2DAroundPosition(currentPos.x, currentPos.y, newPos.x, newPos.y, STEP_SIZE, Geometry::NormalizeOrientation(angle + ORIENTATION_OFFSETS[i]));
        newPos.z = pMap->GetHeight(newPos.x, newPos.y, currentPos.z + 0.1f, true);

        float const zdiff = newPos.z - currentPos.z;
        if (((zdiff < -0.0f) ? (-zdiff > STEP_SIZE) : (zdiff > STEP_SIZE * 0.9f)))
            continue;

        bool skip = false;
        for (auto const& checkedPos : checkedPositions)
        {
            if (Geometry::GetDistance3D(checkedPos, newPos) < STEP_SIZE * 0.5f)
            {
                skip = true;
                break;
            }
        }

        if (skip)
            continue;

        checkedPositions.push_back(newPos);
        if (BuildPathStep(newPos, targetPos, pMap, fullPath, checkedPositions, stepsRemaining, Geometry::GetAngle(targetPos, newPos)))
        {
            fullPath.push_back(newPos);
            return true;
        }
    }


    return false;
}

void PathInfo::BuildPathWithoutMMaps(Vector3 const& start, Vector3 const& dest)
{
    bool const destInWater = m_sourceUnit->CanSwimAtPosition(dest);

    if (!m_sourceUnit->CanSwim() && destInWater)
    {
        BuildShortcut();
        m_type = PathType(PATHFIND_NOPATH);
        return;
    }

    if (m_sourceUnit->CanFly())
    {
        BuildShortcut();
        return;
    }

    if (!m_sourceUnit->CanWalk() && !destInWater)
    {
        BuildShortcut();
        m_type = PathType(PATHFIND_NOPATH);
        return;
    }

    float totalDistance = Geometry::GetDistance3D(start, dest);
    if (totalDistance <= STEP_SIZE ||
        (m_sourceUnit->CanSwim() && destInWater && m_sourceUnit->CanSwimAtPosition(start)))
    {
        BuildShortcut();
        m_type |= PATHFIND_NORMAL;
        return;
    }

    uint32 maxSteps = (totalDistance / STEP_SIZE) + 3;
    std::vector<Vector3> checkedPositions; // positions we've already been to
    checkedPositions.reserve(maxSteps);
    
    clear();
    m_pathPoints.reserve(maxSteps);
    m_pathPoints.push_back(start);

    maxSteps *= 2;

    if (BuildPathStep(dest, start, m_sourceUnit->FindMap(), m_pathPoints, checkedPositions, maxSteps, Geometry::GetAngle(start, dest)))
    {
        m_pathPoints.push_back(dest);
        m_type = PathType(PATHFIND_NORMAL);
    }
    else
    {
        BuildShortcut();
        m_type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);
    }
}

void PathInfo::createFilter()
{
    unsigned short includeFlags = 0x0;

    if (m_sourceUnit->CanWalk())
        includeFlags |= NAV_GROUND;          // walk

    if (m_sourceUnit->CanSwim())
    {
        if (m_sourceUnit->GetTypeId() == TYPEID_PLAYER)
            includeFlags |= NAV_WATER;
        else // creatures don't take environmental damage
            includeFlags |= (NAV_WATER | NAV_MAGMA | NAV_SLIME);
    }

    m_filter.include = includeFlags;
}

void PathInfo::FillTargetAllowedFlags(Unit* target)
{
    m_targetAllowedFlags = 0;
    if (target->CanSwim())
        m_targetAllowedFlags |= NAV_WATER | NAV_SLIME | NAV_MAGMA;
    if (target->CanWalk())
        m_targetAllowedFlags |= NAV_GROUND;
    if (!target->IsPlayer())
        m_targetAllowedFlags |= NAV_STEEP_SLOPES;
}

// Nostalrius
bool PathInfo::UpdateForCaster(Unit* pTarget, float castRange)
{
    // If already in range and LOS
    if (pTarget->IsWithinDist3d(m_sourceUnit->GetPositionX(), m_sourceUnit->GetPositionY(), m_sourceUnit->GetPositionZ(), castRange) &&
            pTarget->IsWithinLOS(m_sourceUnit->GetPositionX(), m_sourceUnit->GetPositionY(), m_sourceUnit->GetPositionZ()))
    {
        clear();
        m_type = PathType(PATHFIND_SHORTCUT | PATHFIND_NORMAL | PATHFIND_CASTER);
        m_pathPoints.resize(2);
        m_pathPoints[0] = getStartPosition();
        m_pathPoints[1] = getStartPosition();
        return true;
    }
    uint32 maxIndex = m_pathPoints.size() - 1;
    // We have always keep at least 2 points (else, there is no mvt !)
    for (uint32 i = 1; i <= maxIndex; ++i)
    {
        if (pTarget->IsWithinDist3d(m_pathPoints[i].x, m_pathPoints[i].y, m_pathPoints[i].z, castRange) &&
                pTarget->IsWithinLOS(m_pathPoints[i].x, m_pathPoints[i].y, m_pathPoints[i].z))
        {
            Vector3 startPoint = m_pathPoints[i - 1];
            Vector3 endPoint = m_pathPoints[i];
            Vector3 dirVect = endPoint - startPoint;
            float targetDist1 = pTarget->GetDistance(m_pathPoints[i].x, m_pathPoints[i].y, m_pathPoints[i].z);
            float targetDist2 = pTarget->GetDistance(m_pathPoints[i - 1].x, m_pathPoints[i - 1].y, m_pathPoints[i - 1].z);
            if ((targetDist2 > targetDist1) && (targetDist2 > castRange))
            {
                float nonInRangeDist = (targetDist2 - castRange / targetDist2 - targetDist1);
                float directionLength = sqrt(dirVect.squaredLength());
                // Thales not applicable but still a valid start point due to conditions.
                startPoint += dirVect * nonInRangeDist / directionLength;
            }

            if (pTarget->IsWithinDist3d(startPoint.x, startPoint.y, startPoint.z, castRange) &&
                    pTarget->IsWithinLOS(startPoint.x, startPoint.y, startPoint.z))
                m_pathPoints[i] = startPoint;
            m_pathPoints.resize(i + 1);

            return false;
        }
    }
    return false;
}


bool PathInfo::UpdateForMelee(Unit* pTarget, float meleeReach)
{
    // If already within melee range, all good.
    if (m_sourceUnit->CanReachWithMeleeAutoAttack(pTarget))
    {
        clear();
        m_type = PathType(PATHFIND_SHORTCUT | PATHFIND_NORMAL | PATHFIND_CASTER);
        m_pathPoints.resize(2);
        m_pathPoints[0] = getStartPosition();
        m_pathPoints[1] = getStartPosition();
        return true;
    }

    uint32 maxIndex = m_pathPoints.size() - 1;
    // We have always keep at least 2 points (else, there is no mvt !)
    for (uint32 i = 1; i <= maxIndex; ++i)
    {
        if (pTarget->IsWithinDist3d(m_pathPoints[i].x, m_pathPoints[i].y, m_pathPoints[i].z, meleeReach, SizeFactor::None))
        {
            Vector3 dirVect;
            pTarget->GetPosition(dirVect.x, dirVect.y, dirVect.z);
            dirVect -= m_pathPoints[i - 1];
            float targetDist = pTarget->GetDistance(m_pathPoints[i - 1].x, m_pathPoints[i - 1].y, m_pathPoints[i - 1].z, SizeFactor::None);
            targetDist -= meleeReach;
            float directionLength = sqrt(dirVect.squaredLength());
            m_pathPoints[i] = m_pathPoints[i - 1] + dirVect * targetDist / directionLength;
            m_pathPoints.resize(i + 1);
            return false;
        }
    }
    return false;
}


void PathInfo::CutPathWithDynamicLoS()
{
    uint32 maxIndex = m_pathPoints.size() - 1;
    Vector3 out;
    // We have always keep at least 2 points (else, there is no mvt !)
    for (uint32 i = 1; i <= maxIndex; ++i)
    {
        Vector3 start = m_pathPoints[i - 1];
        Vector3 end = m_pathPoints[i];
        start.z += 1.0f;
        end.z += 1.0f;

        if (m_sourceUnit->GetMap()->GetDynamicObjectHitPos(start, end, out, -0.1f))
        {
            out.z -= 1.0f;
            m_pathPoints[i] = out;
            m_pathPoints.resize(i + 1);
            break;
        }
    }
}

float PathInfo::Length() const
{
    ASSERT(m_pathPoints.size());
    float length = 0.0f;
    uint32 maxIndex = m_pathPoints.size() - 1;
    for (uint32 i = 1; i <= maxIndex; ++i)
        length += (m_pathPoints[i - 1] - m_pathPoints[i]).length();
    return length;
}

bool PathInfo::inRange(Vector3 const& p1, Vector3 const& p2, float r, float h)
{
    Vector3 d = p1 - p2;
    return (d.x * d.x + d.y * d.y) < r * r && fabsf(d.z) < h;
}

float PathInfo::dist3DSqr(Vector3 const& p1, Vector3 const& p2)
{
    return (p1 - p2).squaredLength();
}

bool WorldObject::HasMMapsForCurrentMap() const
{
    MMAP::MMapManager* mmap = MMAP::MMapFactory::createOrGetMMapManager();
    return (GetTransport() ? mmap->GetModelGraph(GetTransport()->GetDisplayId()) : mmap->GetGraph(GetMapId())) != nullptr;
}
