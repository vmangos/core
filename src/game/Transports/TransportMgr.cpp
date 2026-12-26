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

#include "Policies/SingletonImp.h"
#include "TransportMgr.h"
#include "Transport.h"
#include "Geometry.h"
#include "MoveMap.h"
#include "SQLStorages.h"
#include "MoveSplineInitArgs.h"
#include "Map.h"
#include "MapManager.h"
#include "ObjectMgr.h"

#include <algorithm>
#include <cmath>

INSTANTIATE_SINGLETON_1(TransportMgr);

void TransportMgr::LoadTransportAnimationAndRotation()
{
    for (uint32 i = 0; i < sTransportAnimationStore.GetNumRows(); ++i)
        if (TransportAnimationEntry const* anim = sTransportAnimationStore.LookupEntry(i))
            AddPathNodeToTransport(anim->TransportEntry, anim->TimeSeg, anim);
}

TransportTemplate* TransportMgr::GetTransportTemplate(uint32 entry)
{
    auto itr = m_transportTemplates.find(entry);
    if (itr != m_transportTemplates.end())
        return &(*itr).second;

    return nullptr;
}

void TransportMgr::LoadTransportTemplates()
{
    for (auto const& itr : sObjectMgr.GetGameObjectInfoMap())
    {
        uint32 entry = itr.first;
        auto const& data = itr.second;
        if (data && data->type == GAMEOBJECT_TYPE_MO_TRANSPORT)
        {
            TransportTemplate& transportTemplate = m_transportTemplates[entry];
            transportTemplate.entry = entry;
            if (!GenerateWaypoints(data.get(), transportTemplate))
                m_transportTemplates.erase(entry);
        }
    }

    // verify the algorithm matches periods dumped from client memory
    if (std::unique_ptr<QueryResult> result = WorldDatabase.PQuery("SELECT `entry`, `period` FROM `transports` t1 WHERE `build`=(SELECT max(`build`) FROM `transports` t2 WHERE t1.`entry`=t2.`entry` && `build` <= %u)", SUPPORTED_CLIENT_BUILD))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 entry = fields[0].GetUInt32();
            uint32 period = fields[1].GetUInt32();

            if (TransportTemplate* tInfo = GetTransportTemplate(entry))
            {
                if (period && period != tInfo->pathTime)
                    sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Calculated period for transport %u doesn't match db value. (%u vs %u)", entry, tInfo->pathTime, period);
            }
            else
                sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Invalid gameobject %u in transport table.", entry);

        } while (result->NextRow());
    }
}

class SplineRawInitializer
{
public:
    SplineRawInitializer(Movement::PointsArray& points) : _points(points) { }

    void operator()(uint8& mode, bool& cyclic, Movement::PointsArray& points, int& lo, int& hi) const
    {
        mode = Movement::SplineBase::ModeCatmullrom;
        cyclic = false;
        points.assign(_points.begin(), _points.end());
        lo = 1;
        hi = points.size() - 2;
    }

    Movement::PointsArray& _points;
};

// The client measures a segment with 20 chords and keeps its length as a float. The distance of a
// node is the double sum of the lengths before it.
class TransportSegmentLengths
{
public:
    double operator()(TransportSpline const& spline, Movement::SplineBase::index_type index)
    {
        G3D::Vector3 prev, next;
        spline.evaluate_percent(index, 0.0f, prev);
        double length = 0.0;
        for (int32 i = 1; i <= 20; ++i)
        {
            spline.evaluate_percent(index, float(i) / 20.0f, next);
            length += (next - prev).length();
            prev = next;
        }
        m_total += float(length);
        return m_total;
    }

private:
    double m_total = 0.0;
};

// The float/double mix and rounding each span to ms on its own are the client's: the period then
// matches the one the client calculates to the millisecond.
static uint32 GetSpanTime(double dist, float speed, float accel, bool accelerates, bool decelerates)
{
    double const recipAccel = 1.0 / accel;
    float const accelTime = float(recipAccel * speed);
    double const accelDist = speed * 0.5 * accelTime;
    // speeding up or slowing down at one end, cruising for the rest
    auto rampTime = [&](double d)
    {
        return accelDist < d ? (d - float(accelDist)) / speed + accelTime : std::sqrt(2.0 * d * recipAccel);
    };

    double time = dist / speed;
    if (accelerates && decelerates)
    {
        time = 2.0 * rampTime(dist * 0.5);
    }
    else if (accelerates || decelerates)
    {
        time = rampTime(dist);
    }

    return uint32(time * 1000.0 + 0.5);
}

// The client's speed curve. A span too short to reach full speed brakes at its middle (both ends)
// or starts slower (slowing down only).
float TransportSpan::GetDistance(uint32 elapsed, float speed, float accel) const
{
    float const t = elapsed * 0.001f;
    float const duration = Duration * 0.001f;
    float const accelTime = speed / accel;
    auto run = [&](float time)
    {
        if (!Accelerates)
        {
            return time * speed;
        }
        return time <= accelTime ? 0.5f * accel * time * time : (time - accelTime) * speed + 0.5f * speed * accelTime;
    };

    float const ramp = std::min(Accelerates ? duration * 0.5f : duration, accelTime);
    float const brakeStart = duration - ramp;
    if (!Decelerates || t <= brakeStart)
    {
        return run(t);
    }

    float const d = t - brakeStart;
    return run(brakeStart) + (ramp * accel - 0.5f * accel * d) * d;
}

bool TransportMgr::GenerateWaypoints(GameObjectInfo const* goinfo, TransportTemplate& transportTemplate)
{
    uint32 const pathId = goinfo->moTransport.taxiPathId;
    if (pathId >= sTaxiPathNodesByPath.size() || sTaxiPathNodesByPath[pathId].empty())
    {
        return false;
    }

    if (!goinfo->moTransport.moveSpeed || !goinfo->moTransport.accelRate)
    {
        sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Transport %u has no speed or acceleration.", goinfo->id);
        return false;
    }

    float const speed = float(goinfo->moTransport.moveSpeed);
    float const accel = float(goinfo->moTransport.accelRate);
    transportTemplate.speed = speed;
    transportTemplate.accel = accel;

    TaxiPathNodeList const& path = sTaxiPathNodesByPath[pathId];
    std::vector<KeyFrame>& keyFrames = transportTemplate.keyFrames;
    uint32 time = 0;
    uint32 prevLegWaits = 0;
    size_t legBegin = 0;
    for (size_t legEnd = 1; legEnd <= path.size(); ++legEnd)
    {
        // A leg ends at a map change and after a node with flag 0x1. The transport runs from the leg's
        // second node to its second to last, the first and last only shape the curve.
        if (legEnd < path.size() && path[legEnd].mapid == path[legEnd - 1].mapid && !(path[legEnd - 1].actionFlag & 1))
        {
            continue;
        }

        if (legEnd - legBegin < 4)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Transport %u: a leg of TaxiPath %u has %u nodes, it needs at least 4.", goinfo->id, pathId, uint32(legEnd - legBegin));
            return false;
        }

        Movement::PointsArray points;
        for (size_t i = legBegin; i < legEnd; ++i)
            points.push_back(G3D::Vector3(path[i].x, path[i].y, path[i].z));

        TransportSpline* spline = new TransportSpline();
        SplineRawInitializer initer(points);
        spline->init_spline_custom(initer);
        TransportSegmentLengths lengths;
        spline->initLengths(lengths);

        size_t const legFirstFrame = keyFrames.size();
        for (int32 i = spline->first(); i <= spline->last(); ++i)
        {
            KeyFrame k(path[legBegin + i]);
            k.Spline = spline;
            G3D::Vector3 dir;
            bool const legEndNode = i == spline->last();
            spline->evaluate_derivative(legEndNode ? i - 1 : i, legEndNode ? 1.0f : 0.0f, dir);
            k.InitialOrientation = Geometry::NormalizeOrientation(atan2(dir.y, dir.x) + M_PI);

            keyFrames.push_back(k);
            transportTemplate.mapsUsed.insert(k.Node->mapid);
        }
        keyFrames.back().Teleport = true;
        keyFrames[legFirstFrame].ArriveTime = keyFrames[legFirstFrame].DepartureTime = time;

        auto nodeDist = [&](size_t f) { return spline->length(int32(f - legFirstFrame) + spline->first()); };
        TransportSpan span;
        span.Start = time;
        size_t spanFirstFrame = legFirstFrame;
        auto finishSpan = [&](size_t endFrame, double endDist, bool endsAtStop)
        {
            span.Decelerates = endsAtStop;
            span.Duration = GetSpanTime(endDist - span.StartDist, speed, accel, span.Accelerates, span.Decelerates);
            keyFrames[spanFirstFrame].Span = span;
            for (size_t f = spanFirstFrame + 1; f < endFrame; ++f)
            {
                // the first ms the transport is at the node
                float const dist = float(nodeDist(f));
                uint32 lo = 0;
                uint32 hi = span.Duration;
                while (lo < hi)
                {
                    uint32 const mid = (lo + hi) / 2;
                    if (span.StartDist + span.GetDistance(mid, speed, accel) < dist)
                    {
                        lo = mid + 1;
                    }
                    else
                    {
                        hi = mid;
                    }
                }
                keyFrames[f].ArriveTime = keyFrames[f].DepartureTime = span.Start + lo;
                keyFrames[f].Span = span;
            }
            if (endFrame != spanFirstFrame)
            {
                keyFrames[endFrame].ArriveTime = keyFrames[endFrame].DepartureTime = span.Start + span.Duration;
            }
        };

        uint32 waits = 0;
        for (size_t f = legFirstFrame; f < keyFrames.size(); ++f)
        {
            KeyFrame& frame = keyFrames[f];
            if (!frame.IsStopFrame())
            {
                continue;
            }

            double const stopDist = nodeDist(f);
            finishSpan(f, stopDist, true);
            frame.DepartureTime = frame.ArriveTime + frame.Node->delay * IN_MILLISECONDS;
            waits += frame.Node->delay * IN_MILLISECONDS;

            span = TransportSpan();
            span.Start = frame.DepartureTime;
            span.StartDist = float(stopDist);
            span.Accelerates = true;
            spanFirstFrame = f;
        }
        finishSpan(keyFrames.size() - 1, float(spline->length()), false);

        // The client gives every leg the waits of the last one, its timetable differs from ours otherwise.
        if (legBegin && waits != prevLegWaits)
        {
            sLog.Out(LOG_DBERROR, LOG_LVL_ERROR, "Transport %u: the legs of TaxiPath %u wait %u and %u ms, the client gives every leg the waits of the last one.",
                goinfo->id, pathId, prevLegWaits, waits);
        }

        time = span.Start + span.Duration;
        prevLegWaits = waits;
        legBegin = legEnd;
    }

    for (size_t i = 0; i + 1 < keyFrames.size(); ++i)
        keyFrames[i].NextArriveTime = keyFrames[i + 1].ArriveTime;
    keyFrames.back().NextArriveTime = keyFrames.back().DepartureTime;

    if (transportTemplate.mapsUsed.size() > 1)
    {
        for (const auto itr : transportTemplate.mapsUsed)
            MANGOS_ASSERT(!sMapStorage.LookupEntry<MapEntry>(itr)->Instanceable());

        transportTemplate.inInstance = false;
    }
    else
        transportTemplate.inInstance = sMapStorage.LookupEntry<MapEntry>(*transportTemplate.mapsUsed.begin())->Instanceable();

    // the client destroys a transport by itself after a while, refresh is needed mid course
    // Feathermoon 303 & Teldrassil 293 ferries
    if (pathId == 303 || pathId == 293)
        keyFrames[12].Update = true;
    transportTemplate.pathTime = time;

    return true;
}

void TransportMgr::AddPathNodeToTransport(uint32 transportEntry, uint32 timeSeg, TransportAnimationEntry const* node)
{
    TransportAnimation& animNode = m_transportAnimations[transportEntry];
    if (animNode.TotalTime < timeSeg)
        animNode.TotalTime = timeSeg;

    animNode.Path[timeSeg] = node;
}

TransportAnimationEntry const* TransportAnimation::GetPrevAnimNode(uint32 time) const
{
    auto itr = Path.lower_bound(time);
    if (itr != Path.end() && itr != Path.begin())
    {
        --itr;
        return itr->second;
    }

    return nullptr;
}

TransportAnimationEntry const* TransportAnimation::GetNextAnimNode(uint32 time) const
{
    auto itr = Path.lower_bound(time);
    if (itr != Path.end())
        return itr->second;

    return nullptr;
}

ShipTransport* TransportMgr::CreateTransport(uint32 entry, Map* map)
{
    MANGOS_ASSERT(map);
    TransportTemplate const* tInfo = GetTransportTemplate(entry);
    MANGOS_ASSERT(tInfo);

    // find when transport is on this map
    KeyFrameVec::const_iterator frameItr;
    for (frameItr = tInfo->keyFrames.cbegin(); frameItr != tInfo->keyFrames.cend(); ++frameItr)
    {
        if ((*frameItr).Node->mapid == map->GetId())
            break;
    }
    MANGOS_ASSERT(frameItr != tInfo->keyFrames.cend());

    // ...at first waypoint
    TaxiPathNodeEntry const* startNode = frameItr->Node;
    uint32 mapId = startNode->mapid;
    float x = startNode->x;
    float y = startNode->y;
    float z = startNode->z;
    float o = frameItr->InitialOrientation;

    // do not create it on the wrong continent instance
    uint32 instanceId = sMapMgr.GetContinentInstanceId(mapId, x, y);
    if (map->IsContinent() && instanceId != map->GetInstanceId())
        return nullptr;

    if (map->Instanceable() != tInfo->inInstance)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Transport %u attempted creation in instance map (id: %u) but it is not an instanced transport!", entry, mapId);
        return nullptr;
    }

    // create transport...
    ShipTransport* trans = new ShipTransport(*tInfo);
    if (!trans->Create(entry, frameItr))
    {
        delete trans;
        return nullptr;
    }

    trans->SetLocationInstanceId(instanceId);
    trans->SetMap(map);
    trans->GetMap()->Add<ShipTransport>(trans);

    sLog.Out(LOG_BASIC, LOG_LVL_DETAIL, "Created transport %u on map %u.", entry, mapId);

    return trans;
}

void TransportMgr::SpawnTransportsOnMap(Map* map)
{
    for (auto& itr : m_transportTemplates)
    {
        // only spawn continent transports once
        if (itr.second.spawned && !itr.second.inInstance)
            continue;

        if (itr.second.mapsUsed.find(map->GetId()) != itr.second.mapsUsed.end())
            if (CreateTransport(itr.first, map))
                itr.second.spawned = true;
    }
}
