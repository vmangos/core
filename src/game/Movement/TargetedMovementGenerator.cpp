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

#include "ByteBuffer.h"
#include "TargetedMovementGenerator.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "Player.h"
#include "Map.h"
#include "World.h"
#include "MoveSplineInit.h"
#include "MoveSpline.h"
#include "Anticheat.h"
#include "Transport.h"
#include "TemporarySummon.h"
#include "GameObjectAI.h"
#include "Geometry.h"
#include "Utilities/Random.h"

//-----------------------------------------------//
template<class T, typename D>
bool TargetedMovementGeneratorMedium<T, D>::IsFarEnoughToMoveStationaryFollower(T &owner) const
{
    return !i_target->IsWithinDist(&owner, 1.4f * m_fOffset);
}

template<>
void TargetedMovementGeneratorMedium<Player, ChaseMovementGenerator<Player> >::UpdateFinalDistance(float /*fDistance*/)
{
    // nothing to do for Player
}

template<>
void TargetedMovementGeneratorMedium<Player, FollowMovementGenerator<Player> >::UpdateFinalDistance(float /*fDistance*/)
{
    // nothing to do for Player
}

template<>
void TargetedMovementGeneratorMedium<Creature, ChaseMovementGenerator<Creature> >::UpdateFinalDistance(float fDistance)
{
    m_fOffset = fDistance;
    m_bRecalculateTravel = true;
}

template<>
void TargetedMovementGeneratorMedium<Creature, FollowMovementGenerator<Creature> >::UpdateFinalDistance(float fDistance)
{
    m_fOffset = fDistance;
    m_bRecalculateTravel = true;
}

template<class T, typename D>
void TargetedMovementGeneratorMedium<T, D>::UpdateAsync(T &owner, uint32 /*diff*/)
{
    if (!m_bRecalculateTravel)
        return;
    // All these cases will be handled at next sync update
    if (!i_target.isValid() || !i_target->IsInWorld() || !owner.IsAlive() || owner.HasUnitState(UNIT_STATE_CAN_NOT_MOVE | UNIT_STATE_POSSESSED)
            || static_cast<D*>(this)->_lostTarget(owner)
            || owner.IsNoMovementSpellCasted())
        return;

    // Lock async updates for safety, see Unit::asyncMovesplineLock doc
    std::unique_lock<std::mutex> guard(owner.asyncMovesplineLock);
    _setTargetLocation(owner);
}

//-----------------------------------------------//

template<class T>
void ChaseMovementGenerator<T>::_setTargetLocation(T &owner)
{
    // Note: Any method that accesses the target's movespline here must be
    // internally locked by the target's spline lock
    if (!i_target.isValid() || !i_target->IsInWorld())
        return;

    if (owner.HasUnitState(UNIT_STATE_CAN_NOT_MOVE | UNIT_STATE_POSSESSED))
        return;

    float x, y, z;
    bool losChecked = false;
    bool losResult = false;

    GenericTransport* transport = owner.GetTransport();

    m_bTargetOnTransport = i_target.getTarget()->GetTransport();
    i_target->GetPosition(m_fTargetLastX, m_fTargetLastY, m_fTargetLastZ, i_target.getTarget()->GetTransport());

    // Can't path to target if transports are different.
    if (owner.GetTransport() != i_target.getTarget()->GetTransport())
    {
        m_bReachable = false;
        return;
    }

    if (!m_fOffset)
    {
        if (owner.CanReachWithMeleeAutoAttack(i_target.getTarget()))
        {
            bool futureOkay = true;

            if (i_target->IsMoving())
            {
                Position futurePos;
                if (i_target->ExtrapolateMovement(i_target->m_movementInfo, 200, futurePos.x, futurePos.y, futurePos.z, futurePos.o))
                    if (!i_target->CanReachWithMeleeAutoAttackAtPosition(&owner, futurePos.x, futurePos.y, futurePos.z))
                        futureOkay = false;
            }

            if (futureOkay)
            {
                losResult = owner.IsWithinLOSInMap(i_target.getTarget());
                losChecked = true;
                if (losResult)
                    return;
            }
        }

        // Avoid collisions between mobs.
        // This function takes on a random angle.
        if (!i_target->GetRandomAttackPoint(&owner, x, y, z))
        {
            m_bReachable = false;
            return;
        }
    }
    // prevent redundant micro-movement for pets, other followers.
    else if (!i_target->IsMoving() && owner.movespline->Finalized() && !this->IsFarEnoughToMoveStationaryFollower(owner))
    {
        return;
    }
    else
    {
        // to at m_fOffset distance from target and m_fAngle from target facing
        float srcX, srcY, srcZ;
        i_target->GetSafePosition(srcX, srcY, srcZ, transport);
        if (transport)
            transport->CalculatePassengerPosition(srcX, srcY, srcZ);

        // TRANSPORT_VMAPS
        if (transport)
        {
            i_target->GetNearPoint2D(x, y, m_fOffset, m_fAngle + i_target->GetOrientation());
            z = srcZ;
        }
        else
        {
            float o;
            if (!(sWorld.getConfig(CONFIG_BOOL_ENABLE_MOVEMENT_EXTRAPOLATION_PET) &&
                i_target->ExtrapolateMovement(i_target->m_movementInfo, (WorldTimer::getMSTime() - i_target->m_movementInfo.stime) + 500, x, y, z, o)))
            {
                i_target->GetPosition(x, y, z);
                o = i_target->GetOrientation();
            }

            i_target->GetNearPointAroundPosition(&owner, x, y, z, owner.GetObjectBoundingRadius(), m_fOffset, o + m_fAngle);
        }

        if (!i_target->m_movementInfo.HasMovementFlag(MOVEFLAG_SWIMMING) && !i_target->IsInWater())
            if (!owner.GetMap()->GetWalkHitPosition(transport, srcX, srcY, srcZ, x, y, z))
                i_target->GetSafePosition(x, y, z);
    }

    Movement::MoveSplineInit init(owner, "ChaseMovementGenerator<T>::_setTargetLocation");
    PathFinder path(&owner);
    path.SetTransport(transport);
    path.calculate(x, y, z, false);

    PathType pathType = path.getPathType();
    m_bReachable = pathType & (PATHFIND_NORMAL | PATHFIND_DEST_FORCED);

    if (pathType == PATHFIND_NOPATH)
        return;

    if (owner.IsPet())
    {
        // prevent pets from going through closed doors
        path.CutPathWithDynamicLoS();
        if (path.getPath().size() == 2 && path.Length() < 0.1f)
        {
            m_bReachable = false;
            return;
        }
    }

    if (!m_bReachable && !!(pathType & PATHFIND_INCOMPLETE) && owner.HasUnitState(UNIT_STATE_ALLOW_INCOMPLETE_PATH))
        m_bReachable = true;

    // The target stands where no path leads, like between things on the ground, but can be hit from where this one ends.
    bool const endsInReach = !m_bReachable && !transport && !m_fOffset && EndsInReach(owner, path);
    if (endsInReach)
        m_bReachable = true;

    m_bRecalculateTravel = false;
    if (!transport && owner.HasDistanceCasterMovement() &&
        path.UpdateForCaster(i_target.getTarget(), owner.GetMinChaseDistance()))
    {
        if (!owner.movespline->Finalized())
            owner.StopMoving();
        return;
    }

    // It is right under the target, which swims too high above the bottom that it walks on.
    if (!m_fOffset && !transport && owner.WalksUnderWater() && i_target->IsInWater() &&
        !owner.CanReachWithMeleeAutoAttack(i_target.getTarget()) &&
        owner.CanReachWithMeleeAutoAttackAtPosition(i_target.getTarget(), owner.GetPositionX(), owner.GetPositionY(), i_target->GetPositionZ()) &&
        !owner.CanReachWithMeleeAutoAttackAtPosition(i_target.getTarget(), path.getActualEndPosition().x, path.getActualEndPosition().y, path.getActualEndPosition().z))
    {
        // Let it get down first
        float bottom = owner.GetPositionZ();
        owner.UpdateGroundPositionZ(owner.GetPositionX(), owner.GetPositionY(), bottom);
        if (owner.GetPositionZ() < bottom + 1.0f)
        {
            m_bReachable = false;
            if (!owner.movespline->Finalized())
                owner.StopMoving();
            return;
        }
    }

    // Prevent redundant moves
    if ((path.Length() < 4.0f && (i_target->GetPositionZ() - owner.GetPositionZ()) > 10.0f) || // He is flying too high for me. Moving a few meters wont change anything.
        (pathType & PATHFIND_NOPATH) ||
        (pathType & PATHFIND_INCOMPLETE && !endsInReach && !owner.HasUnitState(UNIT_STATE_ALLOW_INCOMPLETE_PATH)) ||
        !m_bReachable)
    {
        if (!losChecked)
            losResult = owner.IsWithinLOSInMap(i_target.getTarget());
        if (losResult)
        {
            if (!owner.movespline->Finalized())
                owner.StopMoving();
            return;
        }
    }

    _addUnitStateMove(owner);
    m_bTargetReached = false;

    init.Move(&path);
    init.SetWalk(EnableWalking());

    // Make player face target he is chasing (player does not automatically face target like creature).
    if (owner.IsPlayer())
        init.SetFacingGUID(i_target->GetGUID());

    init.Launch();
    m_checkDistanceTimer.Reset(500);

    // Fly-hack
    if (Player* player = i_target->ToPlayer())
    {
        float allowed_dist = owner.GetCombatReach(false) + i_target->GetCombatReach(false) + 5.0f;
        G3D::Vector3 dest = owner.movespline->FinalDestination();
        if ((player->GetPositionZ() - allowed_dist - 5.0f) > dest.z)
            player->GetCheatData()->OnUnreachable(&owner);
    }
}

template<class T>
bool ChaseMovementGenerator<T>::EndsInReach(T &owner, PathFinder const& path) const
{
    if (!(path.getPathType() & PATHFIND_INCOMPLETE))
        return false;

    Movement::PointsArray const& points = path.getPath();
    G3D::Vector3 const end = points.back();
    if (!owner.CanReachWithMeleeAutoAttackAtPosition(i_target.getTarget(), end.x, end.y, end.z))
        return false;

    // At an edge the last step can be one down to the floor below.
    G3D::Vector3 const lastStep = end - points[points.size() - 2];
    int const samples = int(lastStep.length()) + 1;
    for (int i = 1; i < samples; ++i)
    {
        G3D::Vector3 const point = end - lastStep * (float(i) / samples);
        if (point.z > owner.GetMap()->GetHeight(point.x, point.y, point.z + 0.5f) + 1.5f)
            return false;
    }

    float x, y, z;
    i_target->GetLosCheckPosition(x, y, z);
    return owner.IsWithinLOSAtPosition(end.x, end.y, end.z, x, y, z, true, 0.0f);
}

template<class T>
bool ChaseMovementGenerator<T>::Update(T &owner, uint32 const&  time_diff)
{
    if (!i_target.isValid() || !i_target->IsInWorld())
        return false;

    if (!owner.IsAlive())
        return true;

    if (owner.movespline->IsUninterruptible() && !owner.movespline->Finalized())
        return true;

    if (owner.HasUnitState(UNIT_STATE_CAN_NOT_MOVE | UNIT_STATE_POSSESSED))
    {
        _clearUnitStateMove(owner);
        return true;
    }

    // prevent movement while casting spells with cast time or channel time
    // don't stop creature movement for spells without interrupt movement flags
    if (owner.IsNoMovementSpellCasted())
    {
        if (!owner.IsStopped())
            owner.StopMoving();
        return true;
    }

    // prevent crash after creature killed pet
    if (_lostTarget(owner))
    {
        _clearUnitStateMove(owner);
        return true;
    }

    bool interrupted = false;
    m_checkDistanceTimer.Update(time_diff);
    if (m_checkDistanceTimer.Passed())
    {
        m_checkDistanceTimer.Reset(100);
        if (m_bIsSpreading)
        {
            if (!owner.movespline->Finalized() && !owner.CanReachWithMeleeAutoAttack(i_target.getTarget()))
            {
                owner.movespline->_Interrupt();
                interrupted = true;
            }
        }
        else
        {
            //More distance let have better performance, less distance let have more sensitive reaction at target move.
            if (!owner.movespline->Finalized() && i_target->IsWithinDist(&owner, 0.0f) && !m_fOffset)
            {
                owner.movespline->_Interrupt();
                interrupted = true;
            }
            else
            {
                float allowed_dist = owner.GetMaxChaseDistance(i_target.getTarget());
                bool targetMoved = false;
                G3D::Vector3 dest(m_fTargetLastX, m_fTargetLastY, m_fTargetLastZ);
                if (GenericTransport* ownerTransport = owner.GetTransport())
                {
                    if (m_bTargetOnTransport)
                        ownerTransport->CalculatePassengerPosition(dest.x, dest.y, dest.z);
                    else
                        targetMoved = true;
                }
                else if (m_bTargetOnTransport)
                    targetMoved = true;

                if (!targetMoved)
                    targetMoved = (dest.x != i_target->GetPositionX() || dest.y != i_target->GetPositionY() || dest.z != i_target->GetPositionZ());

                // Chase movement may be interrupted
                if (!targetMoved)
                    if (owner.movespline->Finalized())
                        targetMoved = !owner.IsWithinDist3d(dest.x, dest.y, dest.z, allowed_dist, SizeFactor::None);

                if (targetMoved)
                {
                    m_bRecalculateTravel = true;
                    owner.GetMotionMaster()->SetNeedAsyncUpdate();
                }
                else
                {
                    // Fly-hack
                    if (Player* player = i_target->ToPlayer())
                        if ((player->GetPositionZ() - allowed_dist - 5.0f) > dest.z)
                            player->GetCheatData()->OnUnreachable(&owner);
                }
            }
        }
    }

    if (owner.movespline->Finalized())
    {
        if (owner.IsCreature() && !owner.HasInArc(i_target.getTarget(), 0.01f))
            owner.SetInFront(i_target.getTarget());

        if (m_bIsSpreading)
            m_bIsSpreading = false;
        else
        {
            MovementInform(owner);

            if (!m_bTargetReached)
            {
                m_uiSpreadAttempts = 0;
                m_bCanSpread = true;
                m_bTargetReached = true;
                _reachTarget(owner);
            }
        }

        if (interrupted)
            owner.StopMoving();

        if (interrupted || owner.IsPlayer() && !owner.HasInArc(i_target.getTarget(), M_PI_F / 2.0f))
            owner.SetFacingTo(owner.GetAngle(i_target.getTarget()));

        m_spreadTimer.Update(time_diff);
        if (m_spreadTimer.Passed())
        {
            m_spreadTimer.Reset(urand(2500, 3500));
            if (Creature* creature = owner.ToCreature())
            {
                if (!creature->HasExtraFlag(CREATURE_FLAG_EXTRA_CHASE_GEN_NO_BACKING) && !creature->IsPet() && !i_target.getTarget()->IsMoving())
                {
                    if (m_bRecalculateTravel && TargetDeepInBounds(owner, i_target.getTarget()))
                        DoBackMovement(owner, i_target.getTarget());
                    else if (m_bCanSpread)
                        DoSpreadIfNeeded(owner, i_target.getTarget());
                }
            }
        }

        // Mobs should chase you infinitely if you stop and wait every few seconds.
        m_leashExtensionTimer.Update(time_diff);
        if (m_leashExtensionTimer.Passed())
        {
            m_leashExtensionTimer.Reset(5000);
            if (Creature* creature = owner.ToCreature())
                creature->UpdateLeashExtensionTime();
        }
    }
    else if (m_bRecalculateTravel)
    {
        m_leashExtensionTimer.Reset(5000);
        owner.GetMotionMaster()->SetNeedAsyncUpdate();
    }

    return true;
}

template<class T>
bool ChaseMovementGenerator<T>::TargetDeepInBounds(T &owner, Unit* target) const
{
    return TargetWithinBoundsPercentDistance(owner, target, 0.5f);
}

template<class T>
bool ChaseMovementGenerator<T>::TargetWithinBoundsPercentDistance(T &owner, Unit* target, float pct) const
{
    float radius = std::min(target->GetObjectBoundingRadius(), owner.GetObjectBoundingRadius());

    radius *= pct;

    return owner.GetDistanceSqr(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()) < radius;
}

// A few steps beside the target. False when there is no short way: who reaches the target from a floor above it would walk
// down through the air.
template<class T>
bool ChaseMovementGenerator<T>::MoveBeside(T &owner, float x, float y, float z)
{
    Movement::MoveSplineInit init(owner, "ChaseMovementGenerator<T>::MoveBeside");
    PathFinder path(&owner);
    path.SetTransport(owner.GetTransport());
    path.calculate(x, y, z, false);
    if (!(path.getPathType() & PATHFIND_NORMAL) || path.Length() > owner.GetDistance(x, y, z, SizeFactor::None) * 1.5f + 1.0f)
        return false;

    m_bIsSpreading = true;
    init.Move(&path);
    init.SetWalk(true);
    init.Launch();
    return true;
}

template<class T>
void ChaseMovementGenerator<T>::DoBackMovement(T &owner, Unit* target)
{
    float x, y, z;
    target->GetClosePoint(x, y, z, target->GetObjectBoundingRadius() + owner.GetObjectBoundingRadius(), 1.0f, m_fAngle, &owner);

    // Don't move beyond attack range.
    if (!owner.CanReachWithMeleeAutoAttackAtPosition(target, x, y, z, 0.0f))
        return;

    MoveBeside(owner, x, y, z);
}

#define MAX_SPREAD_ATTEMPTS 3

template<class T>
void ChaseMovementGenerator<T>::DoSpreadIfNeeded(T &owner, Unit* target)
{
    // Move away from any NPC deep in our bounding box. There's no limit to the
    // angle moved; NPCs will eventually start spreading behind the target if
    // there's enough of them.
    Unit* pSpreadingTarget = nullptr;

    for (auto& attacker : target->GetAttackers())
    {
        if (attacker->IsCreature() && (attacker != &owner) &&
            (owner.GetObjectBoundingRadius() - 2.0f < attacker->GetObjectBoundingRadius()) &&
            !attacker->IsMoving() &&
            (owner.GetDistanceSqr(attacker->GetPositionX(), attacker->GetPositionY(), attacker->GetPositionZ()) < std::min(std::max(owner.GetObjectBoundingRadius(), attacker->GetObjectBoundingRadius()), 0.25f)))
        {
            pSpreadingTarget = attacker;
            break;
        }
    }

    if (!pSpreadingTarget)
    {
        m_bCanSpread = false;
        return;
    }

    float const my_angle = target->GetAngle(&owner);
    float const his_angle = target->GetAngle(pSpreadingTarget);
    float const new_angle = (his_angle > my_angle) ? my_angle - frand(0.4f, 1.0f) : my_angle + frand(0.4f, 1.0f);

    float x, y, z;
    target->GetNearPoint(&owner, x, y, z, owner.GetObjectBoundingRadius(), frand(0.8f, (target->GetAttackers().size() > 5 ? 4.0f : 2.0f)), new_angle);

    // Don't move beyond attack range.
    if (!owner.CanReachWithMeleeAutoAttackAtPosition(target, x, y, z, 0.0f))
        return;

    m_uiSpreadAttempts++;

    // Don't circle target infinitely if too many attackers.
    if (m_uiSpreadAttempts >= MAX_SPREAD_ATTEMPTS)
        m_bCanSpread = false;

    MoveBeside(owner, x, y, z);
}

//-----------------------------------------------//
template<class T>
void ChaseMovementGenerator<T>::_reachTarget(T &owner)
{
    if (owner.CanReachWithMeleeAutoAttack(this->i_target.getTarget()))
        owner.Attack(this->i_target.getTarget(), true);
}

template<>
void ChaseMovementGenerator<Player>::Initialize(Player &owner)
{
    owner.AddUnitState(UNIT_STATE_CHASE | UNIT_STATE_CHASE_MOVE);
    m_bRecalculateTravel = true;
    owner.GetMotionMaster()->SetNeedAsyncUpdate();
}

template<>
void ChaseMovementGenerator<Creature>::Initialize(Creature &owner)
{
    owner.SetWalk(false, false);
    owner.AddUnitState(UNIT_STATE_CHASE | UNIT_STATE_CHASE_MOVE);
    m_bRecalculateTravel = true;
    owner.GetMotionMaster()->SetNeedAsyncUpdate();
}

template<class T>
void ChaseMovementGenerator<T>::Finalize(T &owner)
{
    owner.ClearUnitState(UNIT_STATE_CHASE | UNIT_STATE_CHASE_MOVE);
    //MovementInform(owner);
}

template<class T>
void ChaseMovementGenerator<T>::Interrupt(T &owner)
{
    owner.ClearUnitState(UNIT_STATE_CHASE | UNIT_STATE_CHASE_MOVE);
}

template<class T>
void ChaseMovementGenerator<T>::Reset(T &owner)
{
    Initialize(owner);
}

template<class T>
void ChaseMovementGenerator<T>::MovementInform(T& /*unit*/)
{
}

template<>
void ChaseMovementGenerator<Creature>::MovementInform(Creature& unit)
{
    if (!unit.IsAlive())
        return;

    // Pass back the GUIDLow of the target. If it is pet's owner then PetAI will handle
    if (unit.AI())
        unit.AI()->MovementInform(CHASE_MOTION_TYPE, i_target.getTarget()->GetGUIDLow());

    if (unit.IsTemporarySummon())
    {
        TemporarySummon* pSummon = (TemporarySummon*)(&unit);
        if (pSummon->GetSummonerGuid().IsCreature())
        {
            if (Creature* pSummoner = unit.GetMap()->GetCreature(pSummon->GetSummonerGuid()))
                if (pSummoner->AI())
                    pSummoner->AI()->SummonedMovementInform(&unit, CHASE_MOTION_TYPE, i_target.getTarget()->GetGUIDLow());
        }
        else
        {
            if (GameObject* pSummoner = unit.GetMap()->GetGameObject(pSummon->GetSummonerGuid()))
                if (pSummoner->AI())
                    pSummoner->AI()->SummonedMovementInform(&unit, CHASE_MOTION_TYPE, i_target.getTarget()->GetGUIDLow());
        }
    }
}

//-----------------------------------------------//

template<class T>
void FollowMovementGenerator<T>::_setTargetLocation(T &owner)
{
    // Note: Any method that accesses the target's movespline here must be
    // internally locked by the target's spline lock
    if (!i_target.isValid() || !i_target->IsInWorld())
        return;

    if (owner.HasUnitState(UNIT_STATE_CAN_NOT_MOVE | UNIT_STATE_POSSESSED))
        return;

    float x, y, z;

    // Can switch transports during follow movement.
    GenericTransport* transport = i_target.getTarget()->GetTransport();
    if (transport != owner.GetTransport())
    {
        if (owner.GetTransport())
            owner.GetTransport()->RemoveFollowerFromTransport(i_target.getTarget(), &owner);

        if (transport)
            transport->AddFollowerToTransport(i_target.getTarget(), &owner);
    }

    m_bTargetOnTransport = i_target.getTarget()->GetTransport();
    i_target->GetPosition(m_fTargetLastX, m_fTargetLastY, m_fTargetLastZ, i_target.getTarget()->GetTransport());

    // Can't path to target if transports are still different.
    if (owner.GetTransport() != i_target.getTarget()->GetTransport())
    {
        m_bReachable = false;
        return;
    }


    // prevent redundant micro-movement for pets, other followers.
    if (!i_target->IsMoving() && owner.movespline->Finalized() && !this->IsFarEnoughToMoveStationaryFollower(owner))
        return;

    // to at m_fOffset distance from target and m_fAngle from target facing
    float srcX, srcY, srcZ;
    i_target->GetSafePosition(srcX, srcY, srcZ, transport);
    if (transport)
        transport->CalculatePassengerPosition(srcX, srcY, srcZ);

    // TRANSPORT_VMAPS
    if (transport)
    {
        i_target->GetNearPoint2D(x, y, m_fOffset, m_fAngle + i_target->GetOrientation());
        z = srcZ;
    }
    else
    {
        float o;
        if (!(sWorld.getConfig(CONFIG_BOOL_ENABLE_MOVEMENT_EXTRAPOLATION_PET) &&
            i_target->ExtrapolateMovement(i_target->m_movementInfo, (WorldTimer::getMSTime() - i_target->m_movementInfo.stime) + 500, x, y, z, o)))
        {
            i_target->GetPosition(x, y, z);
            o = i_target->GetOrientation();
        }

        i_target->GetNearPointAroundPosition(&owner, x, y, z, owner.GetObjectBoundingRadius(), m_fOffset, o + m_fAngle);
    }

    if (!i_target->m_movementInfo.HasMovementFlag(MOVEFLAG_SWIMMING) && !i_target->IsInWater())
        if (!owner.GetMap()->GetWalkHitPosition(transport, srcX, srcY, srcZ, x, y, z))
            i_target->GetSafePosition(x, y, z);

    PathFinder path(&owner);

    // allow pets following their master to cheat while generating paths
    Movement::MoveSplineInit init(owner, "FollowMovementGenerator<T>::_setTargetLocation");
    path.SetTransport(transport);
    path.calculate(x, y, z, true);

    PathType pathType = path.getPathType();
    m_bReachable = pathType & (PATHFIND_NORMAL | PATHFIND_DEST_FORCED);

    if (!m_bReachable && !!(pathType & PATHFIND_INCOMPLETE) && owner.HasUnitState(UNIT_STATE_ALLOW_INCOMPLETE_PATH))
        m_bReachable = true;

    m_bRecalculateTravel = false;

    // Prevent redundant moves
    // He is flying too high for me. Moving a few meters wont change anything.
    if (path.Length() < 4.0f && (i_target->GetPositionZ() - owner.GetPositionZ()) > 10.0f)
    {
        if (owner.IsWithinLOSInMap(i_target.getTarget()))
        {
            if (!owner.movespline->Finalized())
                owner.StopMoving();
            return;
        }
    }

    _addUnitStateMove(owner);
    m_bTargetReached = false;
    init.Move(&path);

    float const dist = path.Length();
    if (owner.GetCharmerOrOwnerGuid() == i_target->GetObjectGuid() && dist > owner.GetSpeed(MOVE_RUN) &&
       (!i_target->IsInCombat() && !owner.IsInCombat() || i_target->IsPlayer() && i_target->IsMounted()))
    {
        float speed = i_target->GetSpeedForMovementInfo(i_target->m_movementInfo);
        if (!speed || dist > 10.0f)
            speed = std::max(speed, owner.GetSpeedForMovementInfo(owner.m_movementInfo));

        float distFactor = 1.0f + 0.04f * (dist - speed);
        if (distFactor < 1.0f) distFactor = 1.0f;
        if (distFactor > 2.1f) distFactor = 2.1f;
        speed *= distFactor;

        init.SetVelocity(speed);
    }
    else
        init.SetWalk(dist < 2.0f);

    init.SetFacing(i_target->GetOrientation());
    init.Launch();
    m_checkDistanceTimer.Reset(500);
}

template<class T>
bool FollowMovementGenerator<T>::Update(T &owner, uint32 const&  time_diff)
{
    if (!i_target.isValid() || !i_target->IsInWorld())
    return false;

    if (!owner.IsAlive())
        return true;

    if (owner.HasUnitState(UNIT_STATE_CAN_NOT_MOVE | UNIT_STATE_POSSESSED))
    {
        _clearUnitStateMove(owner);
        return true;
    }

    // prevent movement while casting spells with cast time or channel time
    // don't stop creature movement for spells without interrupt movement flags
    if (owner.IsNoMovementSpellCasted())
    {
        if (!owner.IsStopped())
            owner.StopMoving();
        return true;
    }

    // prevent crash after creature killed pet
    if (_lostTarget(owner))
    {
        _clearUnitStateMove(owner);
        return true;
    }

    bool interrupted = false;
    m_checkDistanceTimer.Update(time_diff);
    if (m_checkDistanceTimer.Passed())
    {
        m_checkDistanceTimer.Reset(100);
        //More distance let have better performance, less distance let have more sensitive reaction at target move.
        if (!owner.movespline->Finalized() &&
                 ((!m_fOffset && i_target->IsWithinDist(&owner, 0.0f)) ||
                 (i_target->IsPlayer() && !i_target->IsMoving() &&
                 Geometry::GetDistance3D(owner.movespline->FinalDestination(), i_target->GetPosition()) > (m_fOffset + owner.GetObjectBoundingRadius() + i_target->GetObjectBoundingRadius() + 0.5f) &&
                 Geometry::GetDistance3D(owner.GetPosition(), i_target->GetPosition()) <= (m_fOffset + owner.GetObjectBoundingRadius() + i_target->GetObjectBoundingRadius() + 0.5f))))
        {
            owner.movespline->_Interrupt();
            interrupted = true;
        }
        else
        {
            bool targetMoved = false;
            G3D::Vector3 dest(m_fTargetLastX, m_fTargetLastY, m_fTargetLastZ);
            if (GenericTransport* ownerTransport = owner.GetTransport())
            {
                if (m_bTargetOnTransport)
                    ownerTransport->CalculatePassengerPosition(dest.x, dest.y, dest.z);
                else
                    targetMoved = true;
            }
            else if (m_bTargetOnTransport)
                targetMoved = true;

            if (!targetMoved)
                targetMoved = !i_target->IsWithinDist3d(dest.x, dest.y, dest.z, 0.1f);

            // Follow movement may be interrupted
            if (!targetMoved && owner.movespline->Finalized())
                targetMoved = this->IsFarEnoughToMoveStationaryFollower(owner);

            if (targetMoved)
            {
                m_bRecalculateTravel = true;
                owner.GetMotionMaster()->SetNeedAsyncUpdate();
            }
        }
    }

    if (owner.movespline->Finalized())
    {
        MovementInform(owner);

        if (m_fAngle == 0.f && !owner.HasInArc(i_target.getTarget(), 0.01f))
            owner.SetInFront(i_target.getTarget());

        if (!m_bTargetReached)
        {
            m_bTargetReached = true;
            _reachTarget(owner);
        }
        if (interrupted)
            owner.StopMoving(true);
    }
    else if (m_bRecalculateTravel)
        owner.GetMotionMaster()->SetNeedAsyncUpdate();

    return true;
}

template<>
bool FollowMovementGenerator<Creature>::EnableWalking() const
{
    return i_target.isValid() && i_target->IsWalking();
}

template<>
bool FollowMovementGenerator<Player>::EnableWalking() const
{
    return false;
}

template<>
void FollowMovementGenerator<Player>::_updateSpeed(Player &/*u*/)
{
    // nothing to do for Player
}

template<>
void FollowMovementGenerator<Creature>::_updateSpeed(Creature &u)
{
    if (!i_target.isValid() || i_target->GetObjectGuid() != u.GetOwnerGuid())
        return;

    u.UpdateSpeed(MOVE_RUN, false);
    u.UpdateSpeed(MOVE_WALK, false);
    u.UpdateSpeed(MOVE_SWIM, false);
}

template<>
void FollowMovementGenerator<Player>::Initialize(Player &owner)
{
    owner.AddUnitState(UNIT_STATE_FOLLOW | UNIT_STATE_FOLLOW_MOVE);
    _updateSpeed(owner);
    _setTargetLocation(owner);
}

template<>
void FollowMovementGenerator<Creature>::Initialize(Creature &owner)
{
    owner.AddUnitState(UNIT_STATE_FOLLOW | UNIT_STATE_FOLLOW_MOVE);
    _updateSpeed(owner);
    _setTargetLocation(owner);
}

template<class T>
void FollowMovementGenerator<T>::Finalize(T &owner)
{
    owner.ClearUnitState(UNIT_STATE_FOLLOW | UNIT_STATE_FOLLOW_MOVE);
    _updateSpeed(owner);
    //MovementInform(owner);
}

template<class T>
void FollowMovementGenerator<T>::Interrupt(T &owner)
{
    owner.ClearUnitState(UNIT_STATE_FOLLOW | UNIT_STATE_FOLLOW_MOVE);
    _updateSpeed(owner);
}

template<class T>
void FollowMovementGenerator<T>::Reset(T &owner)
{
    Initialize(owner);
}

template<class T>
void FollowMovementGenerator<T>::MovementInform(T& /*unit*/)
{
}

template<>
void FollowMovementGenerator<Creature>::MovementInform(Creature& unit)
{
    if (!unit.IsAlive())
        return;

    // Pass back the GUIDLow of the target. If it is pet's owner then PetAI will handle
    if (unit.AI())
        unit.AI()->MovementInform(FOLLOW_MOTION_TYPE, i_target.getTarget()->GetGUIDLow());

    if (unit.IsTemporarySummon())
    {
        TemporarySummon* pSummon = (TemporarySummon*)(&unit);
        if (pSummon->GetSummonerGuid().IsCreature())
        {
            if (Creature* pSummoner = unit.GetMap()->GetCreature(pSummon->GetSummonerGuid()))
                if (pSummoner->AI())
                    pSummoner->AI()->SummonedMovementInform(&unit, FOLLOW_MOTION_TYPE, i_target.getTarget()->GetGUIDLow());
        }
        else
        {
            if (GameObject* pSummoner = unit.GetMap()->GetGameObject(pSummon->GetSummonerGuid()))
                if (pSummoner->AI())
                    pSummoner->AI()->SummonedMovementInform(&unit, FOLLOW_MOTION_TYPE, i_target.getTarget()->GetGUIDLow());
        }
    }
}

//-----------------------------------------------//
template void TargetedMovementGeneratorMedium<Player, ChaseMovementGenerator<Player> >::UpdateAsync(Player &, uint32);
template void TargetedMovementGeneratorMedium<Player, FollowMovementGenerator<Player> >::UpdateAsync(Player &, uint32);
template void TargetedMovementGeneratorMedium<Creature, ChaseMovementGenerator<Creature> >::UpdateAsync(Creature &, uint32);
template void TargetedMovementGeneratorMedium<Creature, FollowMovementGenerator<Creature> >::UpdateAsync(Creature &, uint32);
template bool TargetedMovementGeneratorMedium<Player, ChaseMovementGenerator<Player> >::IsFarEnoughToMoveStationaryFollower(Player &) const;
template bool TargetedMovementGeneratorMedium<Player, FollowMovementGenerator<Player> >::IsFarEnoughToMoveStationaryFollower(Player &) const;
template bool TargetedMovementGeneratorMedium<Creature, ChaseMovementGenerator<Creature> >::IsFarEnoughToMoveStationaryFollower(Creature &) const;
template bool TargetedMovementGeneratorMedium<Creature, FollowMovementGenerator<Creature> >::IsFarEnoughToMoveStationaryFollower(Creature &) const;

template void ChaseMovementGenerator<Player>::_setTargetLocation(Player &);
template void ChaseMovementGenerator<Creature>::_setTargetLocation(Creature &);
template bool ChaseMovementGenerator<Player>::Update(Player &, uint32 const&);
template bool ChaseMovementGenerator<Creature>::Update(Creature &, uint32 const&);
template void ChaseMovementGenerator<Player>::_reachTarget(Player &);
template void ChaseMovementGenerator<Creature>::_reachTarget(Creature &);
template void ChaseMovementGenerator<Player>::Finalize(Player &);
template void ChaseMovementGenerator<Creature>::Finalize(Creature &);
template void ChaseMovementGenerator<Player>::Interrupt(Player &);
template void ChaseMovementGenerator<Creature>::Interrupt(Creature &);
template void ChaseMovementGenerator<Player>::Reset(Player &);
template void ChaseMovementGenerator<Creature>::Reset(Creature &);
template void ChaseMovementGenerator<Player>::MovementInform(Player&);

template void FollowMovementGenerator<Player>::_setTargetLocation(Player &);
template void FollowMovementGenerator<Creature>::_setTargetLocation(Creature &);
template bool FollowMovementGenerator<Player>::Update(Player &, uint32 const&);
template bool FollowMovementGenerator<Creature>::Update(Creature &, uint32 const&);
template void FollowMovementGenerator<Player>::Finalize(Player &);
template void FollowMovementGenerator<Creature>::Finalize(Creature &);
template void FollowMovementGenerator<Player>::Interrupt(Player &);
template void FollowMovementGenerator<Creature>::Interrupt(Creature &);
template void FollowMovementGenerator<Player>::Reset(Player &);
template void FollowMovementGenerator<Creature>::Reset(Creature &);
template void FollowMovementGenerator<Player>::MovementInform(Player&);
