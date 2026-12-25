/*
 * Copyright (C) 2005-2013 MaNGOS <http://getmangos.com/>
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

#include "packet_builder.h"
#include "MoveSpline.h"
#include "Packets/Movement.h"
#include "WorldPacket.h"
#include "World.h"

namespace Movement
{
inline void operator << (ByteBuffer& b, Vector3 const& v)
{
    b << v.x << v.y << v.z;
}

inline void operator >> (ByteBuffer& b, Vector3& v)
{
    b >> v.x >> v.y >> v.z;
}

int PacketBuilder::FillMonsterMove(MoveSpline const& move_spline, WorldPackets::Movement::MonsterMove& packet, int firstPoint)
{
    Spline<int32> const& spline = move_spline.spline;
    MoveSplineFlag splineflags = move_spline.splineflags;

    packet.startPosition = spline.getPoint(spline.first());
    packet.splineId = move_spline.GetId();

    switch (splineflags & MoveSplineFlag::Mask_Final_Facing)
    {
        case MoveSplineFlag::Final_Target:
            packet.moveType = WorldPackets::Movement::MONSTER_MOVE_FACING_TARGET;
            packet.facingTarget = ObjectGuid(move_spline.facing.target);
            break;
        case MoveSplineFlag::Final_Angle:
            packet.moveType = WorldPackets::Movement::MONSTER_MOVE_FACING_ANGLE;
            packet.facingAngle = move_spline.facing.angle;
            break;
        case MoveSplineFlag::Final_Point:
            packet.moveType = WorldPackets::Movement::MONSTER_MOVE_FACING_SPOT;
            packet.facingSpot = Vector3(move_spline.facing.f.x, move_spline.facing.f.y, move_spline.facing.f.z);
            break;
        default:
            packet.moveType = WorldPackets::Movement::MONSTER_MOVE_NORMAL;
            break;
    }

    // add fake Enter_Cycle flag - needed for client-side cyclic movement (client will erase first spline vertex after first cycle done)
    splineflags.enter_cycle = move_spline.isCyclic();
    packet.splineFlags = splineflags & ~MoveSplineFlag::Mask_No_Monster_Move;

    if (splineflags & MoveSplineFlag::Mask_CatmullRom)
    {
        packet.duration = move_spline.Duration();

        uint32 count = spline.getPointCount() - 3;
        uint32 first = 2;
        if (splineflags.cyclic)
        {
            packet.points.push_back(spline.getPoint(1));    // fake point, client will erase it from the spline after first cycle done
            first = 1;
        }

        for (uint32 i = 0; i < count; ++i)
            packet.points.push_back(spline.getPoint(first + i));
        return -1;
    }

    uint32 maxPointsPerPacket = sWorld.getConfig(CONFIG_UINT32_MAX_POINTS_PER_MVT_PACKET);
    uint32 start = firstPoint;
    uint32 last_idx = spline.getPointCount() - 3;
    int32 lastNode = -1;
    if ((last_idx - start) > maxPointsPerPacket)
    {
        last_idx = start + maxPointsPerPacket;
        lastNode = last_idx;
    }

    // point 1 is the start of the path
    for (uint32 i = start; i <= last_idx; ++i)
        packet.points.push_back(spline.getPoint(i + 1));

    uint32 duration = move_spline.Duration(0, lastNode >= 0 ? lastNode : move_spline.CountSplinePoints());
    packet.duration = duration - move_spline.time_passed;
    return lastNode;
}

void PacketBuilder::WriteCreate(MoveSpline const& move_spline, ByteBuffer& data)
{
    // WriteClientStatus(mov,data);
    // data.append<float>(&mov.m_float_values[SpeedWalk], SpeedMaxCount);
    if (move_spline.Initialized())
    {
        MoveSplineFlag splineFlags = move_spline.splineflags;

        data << splineFlags.raw();

        if (splineFlags.final_angle)
            data << move_spline.facing.angle;
        else if (splineFlags.final_target)
            data << move_spline.facing.target;
        else if (splineFlags.final_point)
            data << move_spline.facing.f.x << move_spline.facing.f.y << move_spline.facing.f.z;

        data << move_spline.timePassed();
        data << move_spline.Duration();
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
        data << move_spline.GetId();
#endif

        uint32 nodes = move_spline.getPath().size();
        data << nodes;

        if (!move_spline.isCyclic())
        {
            for (uint32 i = 0; i < move_spline.getPath().size(); ++i)
            {
                float offset = 0.0f;

                // 1.4 client crashes with assert when it gets a zero offset.
                if (i > 0 && (move_spline.getPath()[i - 1] - move_spline.getPath()[i]).isZero())
                {
                    if (i & 1)
                        offset = 0.01f;
                    else
                        offset = 0.02f;
                }
                
                data << float(move_spline.getPath()[i].x);
                data << float(move_spline.getPath()[i].y);
                data << float(move_spline.getPath()[i].z + offset);
            }
        }
        else
            data.append<Vector3>(&move_spline.getPath()[0], nodes);

        data << (move_spline.isCyclic() ? Vector3::zero() : move_spline.FinalDestination());
    }
}
}
