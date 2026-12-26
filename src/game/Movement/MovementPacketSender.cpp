/*
 * Copyright (C) 2008-2017 TrinityCore <http://www.trinitycore.org/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "MovementPacketSender.h"
#include "Player.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "Anticheat.h"
#include "MoveSpline.h"

// Spline packets are for units controlled by the server. "Force speed change" (wrongly named opcodes) and "move set speed" packets are for units controlled by a player.
OpcodesList const moveTypeToOpcode[MAX_MOVE_TYPE][3] =
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    { SMSG_SPLINE_SET_WALK_SPEED,        SMSG_FORCE_WALK_SPEED_CHANGE,           MSG_MOVE_SET_WALK_SPEED },
    { SMSG_SPLINE_SET_RUN_SPEED,         SMSG_FORCE_RUN_SPEED_CHANGE,            MSG_MOVE_SET_RUN_SPEED },
    { SMSG_SPLINE_SET_RUN_BACK_SPEED,    SMSG_FORCE_RUN_BACK_SPEED_CHANGE,       MSG_MOVE_SET_RUN_BACK_SPEED },
    { SMSG_SPLINE_SET_SWIM_SPEED,        SMSG_FORCE_SWIM_SPEED_CHANGE,           MSG_MOVE_SET_SWIM_SPEED },
    { SMSG_SPLINE_SET_SWIM_BACK_SPEED,   SMSG_FORCE_SWIM_BACK_SPEED_CHANGE,      MSG_MOVE_SET_SWIM_BACK_SPEED },
    { SMSG_SPLINE_SET_TURN_RATE,         SMSG_FORCE_TURN_RATE_CHANGE,            MSG_MOVE_SET_TURN_RATE },
#elif SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
    { MSG_NULL_ACTION,                   SMSG_FORCE_WALK_SPEED_CHANGE,           MSG_MOVE_SET_WALK_SPEED },
    { MSG_NULL_ACTION,                   SMSG_FORCE_RUN_SPEED_CHANGE,            MSG_MOVE_SET_RUN_SPEED },
    { MSG_NULL_ACTION,                   SMSG_FORCE_RUN_BACK_SPEED_CHANGE,       MSG_MOVE_SET_RUN_BACK_SPEED },
    { MSG_NULL_ACTION,                   SMSG_FORCE_SWIM_SPEED_CHANGE,           MSG_MOVE_SET_SWIM_SPEED },
    { MSG_NULL_ACTION,                   SMSG_FORCE_SWIM_BACK_SPEED_CHANGE,      MSG_MOVE_SET_SWIM_BACK_SPEED },
    { MSG_NULL_ACTION,                   SMSG_FORCE_TURN_RATE_CHANGE,            MSG_MOVE_SET_TURN_RATE },
#else
    { MSG_NULL_ACTION,                   MSG_NULL_ACTION,                        MSG_MOVE_SET_WALK_SPEED },
    { MSG_NULL_ACTION,                   SMSG_FORCE_RUN_SPEED_CHANGE,            MSG_MOVE_SET_RUN_SPEED },
    { MSG_NULL_ACTION,                   SMSG_FORCE_RUN_BACK_SPEED_CHANGE,       MSG_MOVE_SET_RUN_BACK_SPEED },
    { MSG_NULL_ACTION,                   SMSG_FORCE_SWIM_SPEED_CHANGE,           MSG_MOVE_SET_SWIM_SPEED },
    { MSG_NULL_ACTION,                   MSG_NULL_ACTION,                        MSG_MOVE_SET_SWIM_BACK_SPEED },
    { MSG_NULL_ACTION,                   MSG_NULL_ACTION,                        MSG_MOVE_SET_TURN_RATE },
#endif
};

void MovementPacketSender::AddSpeedChangeToController(Unit* unit, UnitMoveType mtype, float newRate)
{
    Player* mover = unit->GetPlayerMovingMe();
    if (!mover)
    {
        sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::AddSpeedChangeToController: Incorrect use of the function. It was called on a unit controlled by the server! %s", unit->GetGuidStr().c_str());
        return;
    }

#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_4_2
    // some opcodes dont exist in old versions
    if (moveTypeToOpcode[mtype][1] == MSG_NULL_ACTION)
    {
        unit->SetSpeedRateReal(mtype, newRate);
        SendSpeedChangeToAll(unit, mtype, newRate);
        return;
    }
#endif

    float newSpeedFlat = newRate * baseMoveSpeed[mtype];
    uint32 mCounter = unit->GetMovementCounterAndInc();
    PlayerMovementPendingChange pendingChange;
    pendingChange.movementCounter = mCounter;
    pendingChange.newValue = newSpeedFlat;
    pendingChange.movementChangeType = MovementPacketSender::GetChangeTypeByMoveType(mtype);
    pendingChange.controller = mover->GetObjectGuid();
    unit->PushPendingMovementChange(pendingChange);

    SendSpeedChangeToController(unit, mover, pendingChange);
}

void MovementPacketSender::SendSpeedChangeToController(Unit* unit, Player* mover, PlayerMovementPendingChange& pendingChange)
{
    UnitMoveType mtype = GetMoveTypeByChangeType(pendingChange.movementChangeType);
    auto packet = std::make_unique<WorldPackets::Movement::MoveSetSpeed>(moveTypeToOpcode[mtype][1]);
    packet->moverGuid = unit->GetObjectGuid();
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    packet->movementCounter = pendingChange.movementCounter;
#endif
    packet->speed = pendingChange.newValue;

    mover->GetCheatData()->LogMovementPacket(*packet);
    mover->GetSession()->SendPacket(std::move(packet));
}

MovementChangeType MovementPacketSender::GetChangeTypeByMoveType(UnitMoveType moveType)
{
    switch (moveType)
    {
        case MOVE_WALK:         return SPEED_CHANGE_WALK;
        case MOVE_RUN:          return SPEED_CHANGE_RUN;
        case MOVE_RUN_BACK:     return SPEED_CHANGE_RUN_BACK;
        case MOVE_SWIM:         return SPEED_CHANGE_SWIM;
        case MOVE_SWIM_BACK:    return SPEED_CHANGE_SWIM_BACK;
        case MOVE_TURN_RATE:    return RATE_CHANGE_TURN;
        default:
            ASSERT(false && "MovementPacketSender::GetChangeTypeByMoveType Unsupported UnitMoveType");
    }
}

UnitMoveType MovementPacketSender::GetMoveTypeByChangeType(MovementChangeType moveType)
{
    switch (moveType)
    {
        case SPEED_CHANGE_WALK:         return MOVE_WALK;
        case SPEED_CHANGE_RUN:          return MOVE_RUN;
        case SPEED_CHANGE_RUN_BACK:     return MOVE_RUN_BACK;
        case SPEED_CHANGE_SWIM:         return MOVE_SWIM;
        case SPEED_CHANGE_SWIM_BACK:    return MOVE_SWIM_BACK;
        case RATE_CHANGE_TURN:          return MOVE_TURN_RATE;
        default:
            ASSERT(false && "MovementPacketSender::GetMoveTypeByChangeType Unsupported MovementChangeType");
    }
}

void MovementPacketSender::SendSpeedChangeToObservers(Unit* unit, UnitMoveType mtype, float newSpeed)
{
    Player* mover = unit->GetPlayerMovingMe();
    if (!mover)
    {
        sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::SendSpeedChangeToObservers: Incorrect use of the function. It was called on a unit controlled by the server! %s", unit->GetGuidStr().c_str());
        return;
    }

    if (unit->movespline->Finalized())
    {
        auto packet = std::make_unique<WorldPackets::Movement::MoveUpdateSpeed>(moveTypeToOpcode[mtype][2]);
        packet->moverGuid = unit->GetObjectGuid();
        packet->movementInfo = unit->m_movementInfo;
        packet->speed = newSpeed;
        unit->SendMovementMessageToSet(std::move(packet), true, mover);
    }
    else
    {
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
        auto packet = std::make_unique<WorldPackets::Movement::MoveSplineSetSpeed>(moveTypeToOpcode[mtype][0]);
        packet->moverGuid = unit->GetObjectGuid();
        packet->speed = newSpeed;
        unit->SendMovementMessageToSet(std::move(packet), true, mover);
#else
        unit->MarkForMovementUpdate();
#endif
    }
}

void MovementPacketSender::SendSpeedChangeToAll(Unit* unit, UnitMoveType mtype, float newRate)
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    auto packet = std::make_unique<WorldPackets::Movement::MoveSplineSetSpeed>(moveTypeToOpcode[mtype][0]);
    packet->moverGuid = unit->GetObjectGuid();
    packet->speed = newRate * baseMoveSpeed[mtype];
    unit->SendMovementMessageToSet(std::move(packet), true);
#else
    unit->MarkForMovementUpdate();
    if (Player* mover = unit->GetPlayerMovingMe())
    {
        auto packet = std::make_unique<WorldPackets::Movement::MoveUpdateSpeed>(moveTypeToOpcode[mtype][2]);
        packet->moverGuid = unit->GetObjectGuid();
        packet->movementInfo = unit->m_movementInfo;
        packet->speed = newRate * baseMoveSpeed[mtype];
        mover->GetCheatData()->LogMovementPacket(*packet);
        mover->GetSession()->SendPacket(std::move(packet));
    }
#endif
}

void MovementPacketSender::SendTeleportToController(Unit* unit, float x, float y, float z, float ang)
{
    Player* mover = unit->GetPlayerMovingMe();
    if (!mover)
    {
        sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::SendTeleportToController: Incorrect use of the function. It was called on a unit controlled by the server! %s", unit->GetGuidStr().c_str());
        return;
    }

    uint32 mCounter = unit->GetMovementCounterAndInc();
    PlayerMovementPendingChange pendingChange;
    pendingChange.movementCounter = mCounter;
    pendingChange.movementChangeType = TELEPORT;
    pendingChange.controller = mover->GetObjectGuid();
    unit->PushPendingMovementChange(pendingChange);

    auto packet = std::make_unique<WorldPackets::Movement::MoveTeleport>();
    packet->moverGuid = unit->GetObjectGuid();
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    packet->movementCounter = mCounter;                    // this value increments every time
#endif
    packet->movementInfo = unit->m_movementInfo;
    packet->movementInfo.SetAsServerSide();
    packet->movementInfo.ChangePosition(x, y, z, ang);

    mover->GetCheatData()->LogMovementPacket(*packet);
    mover->GetSession()->SendPacket(std::move(packet));
}

void MovementPacketSender::SendTeleportToObservers(Unit* unit, float x, float y, float z, float ang)
{
    Player* mover = unit->GetPlayerMovingMe();

    auto packet = std::make_unique<WorldPackets::Movement::MoveUpdate>(MSG_MOVE_TELEPORT);
    packet->moverGuid = unit->GetObjectGuid();
    packet->movementInfo = unit->m_movementInfo;

    // change position to where player is teleporting
    packet->movementInfo.ChangePosition(x, y, z, ang);

    // not using SendMovementMessageToSet because we want the packet sent now
    unit->SendObjectMessageToSet(std::move(packet), true, mover);
}

void MovementPacketSender::SendKnockBackToController(Unit* unit, float vcos, float vsin, float speedXY, float speedZ)
{
    Player* mover = unit->GetPlayerMovingMe();
    if (!mover)
    {
        sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::SendKnockBackToController: Incorrect use of the function. It was called on a unit controlled by the server! %s", unit->GetGuidStr().c_str());
        return;
    }

    uint32 mCounter = unit->GetMovementCounterAndInc();
    PlayerMovementPendingChange pendingChange;
    pendingChange.movementCounter = mCounter;
    pendingChange.movementChangeType = KNOCK_BACK;
    pendingChange.knockbackInfo.vcos = vcos;
    pendingChange.knockbackInfo.vsin = vsin;
    pendingChange.knockbackInfo.speedXY = speedXY;
    pendingChange.knockbackInfo.speedZ = speedZ;
    pendingChange.controller = mover->GetObjectGuid();
    unit->PushPendingMovementChange(pendingChange);

    auto packet = std::make_unique<WorldPackets::Movement::MoveKnockBack>();
    packet->moverGuid = unit->GetObjectGuid();
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    packet->movementCounter = mCounter;
#endif
    packet->vcos = vcos;
    packet->vsin = vsin;
    packet->speedXY = speedXY;
    packet->speedZ = speedZ;

    mover->GetCheatData()->LogMovementPacket(*packet);
    mover->GetSession()->SendPacket(std::move(packet));
}

void MovementPacketSender::SendKnockBackToObservers(Unit* unit, float vcos, float vsin, float speedXY, float speedZ)
{
    Player* mover = unit->GetPlayerMovingMe();
    if (!mover)
    {
        sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::SendKnockBackToObservers: Incorrect use of the function. It was called on a unit controlled by the server! %s", unit->GetGuidStr().c_str());
        return;
    }

    auto packet = std::make_unique<WorldPackets::Movement::MoveUpdateKnockBack>();
    packet->moverGuid = unit->GetObjectGuid();
    packet->movementInfo = unit->m_movementInfo;
    packet->vcos = vcos;
    packet->vsin = vsin;
    packet->speedXY = speedXY;
    packet->speedZ = speedZ;
    unit->SendMovementMessageToSet(std::move(packet), true, mover);
}

void MovementPacketSender::AddMovementFlagChangeToController(Unit* unit, MovementFlags mFlag, bool apply)
{
    Player* mover = unit->GetPlayerMovingMe();
    if (!mover)
    {
        sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::AddMovementFlagChangeToController: Incorrect use of the function. It was called on a unit controlled by the server! %s", unit->GetGuidStr().c_str());
        return;
    }

    MovementChangeType movementChangeType;
    switch (mFlag)
    {
        case MOVEFLAG_ROOT:                 movementChangeType = ROOT; break;
        case MOVEFLAG_WATERWALKING:         movementChangeType = WATER_WALK; break;
        case MOVEFLAG_HOVER:                movementChangeType = SET_HOVER; break;
        case MOVEFLAG_SAFE_FALL:            movementChangeType = FEATHER_FALL; break;
        default:
            sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::AddMovementFlagChangeToController: Unsupported MovementFlag (%d), data not sent to client. %s", mFlag, unit->GetGuidStr().c_str());
            return;
    }

    uint32 mCounter = unit->GetMovementCounterAndInc();
    PlayerMovementPendingChange pendingChange;
    pendingChange.movementCounter = mCounter;
    pendingChange.movementChangeType = movementChangeType;
    pendingChange.apply = apply;
    pendingChange.controller = mover->GetObjectGuid();
    unit->PushPendingMovementChange(pendingChange);

    SendMovementFlagChangeToController(unit, mover, pendingChange);
}

void MovementPacketSender::SendMovementFlagChangeToController(Unit* unit, Player* mover, PlayerMovementPendingChange& pendingChange)
{
    uint16 opcode;
    switch (pendingChange.movementChangeType)
    {
        case ROOT: opcode = pendingChange.apply ? SMSG_FORCE_MOVE_ROOT : SMSG_FORCE_MOVE_UNROOT; break;
        case WATER_WALK: opcode = pendingChange.apply ? SMSG_MOVE_WATER_WALK : SMSG_MOVE_LAND_WALK; break;
        case SET_HOVER: opcode = pendingChange.apply ? SMSG_MOVE_SET_HOVER : SMSG_MOVE_UNSET_HOVER; break;
        case FEATHER_FALL: opcode = pendingChange.apply ? SMSG_MOVE_FEATHER_FALL : SMSG_MOVE_NORMAL_FALL; break;
        default:
            sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::SendMovementFlagChangeToController: Unsupported movement change (%u), data not sent to client. %s", pendingChange.movementChangeType, unit->GetGuidStr().c_str());
            return;
    }

    auto packet = std::make_unique<WorldPackets::Movement::MoveSetFlag>(opcode);
    packet->moverGuid = unit->GetObjectGuid();
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    packet->movementCounter = pendingChange.movementCounter;
#endif

    mover->GetCheatData()->LogMovementPacket(*packet);
    mover->GetSession()->SendPacket(std::move(packet));
}

void MovementPacketSender::SendMovementFlagChangeToObservers(Unit* unit, MovementFlags mFlag, bool apply)
{
    Player* mover = unit->GetPlayerMovingMe();
    if (!mover)
    {
        sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::SendMovementFlagChangeToObservers: Incorrect use of the function. It was called on a unit controlled by the server! %s", unit->GetGuidStr().c_str());
        return;
    }

    uint16 opcode;
    switch (mFlag)
    {
        case MOVEFLAG_ROOT:                 opcode = apply ? MSG_MOVE_ROOT : MSG_MOVE_UNROOT; break;
        case MOVEFLAG_WATERWALKING:         opcode = MSG_MOVE_WATER_WALK; break;
        case MOVEFLAG_HOVER:                opcode = MSG_MOVE_HOVER; break;
        case MOVEFLAG_SAFE_FALL:            opcode = MSG_MOVE_FEATHER_FALL; break;
        default:
            sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::SendMovementFlagChangeToObservers: Unsupported MovementFlag (%d), data not sent to client. %s", mFlag, unit->GetGuidStr().c_str());
            return;
    }

    auto packet = std::make_unique<WorldPackets::Movement::MoveUpdate>(opcode);
    packet->moverGuid = unit->GetObjectGuid();
    packet->movementInfo = unit->m_movementInfo;
    unit->SendMovementMessageToSet(std::move(packet), true, mover);
}

void MovementPacketSender::SendMovementFlagChangeToAll(Unit* unit, MovementFlags mFlag, bool apply)
{
    uint16 opcode;
    switch (mFlag)
    {
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4

    #if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        case MOVEFLAG_ROOT:             opcode = apply ? SMSG_SPLINE_MOVE_ROOT              : SMSG_SPLINE_MOVE_UNROOT; break;
    #else
        case MOVEFLAG_ROOT:
        {
            if (apply)
            {
                auto packet = std::make_unique<WorldPackets::Movement::MoveUpdate>(MSG_MOVE_ROOT);
                packet->moverGuid = unit->GetObjectGuid();
                packet->movementInfo = unit->m_movementInfo;
                unit->SendMovementMessageToSet(std::move(packet), true);
                return;
            }
            else
                opcode = SMSG_SPLINE_MOVE_UNROOT;
            break;
        }
    #endif
        case MOVEFLAG_WATERWALKING:     opcode = apply ? SMSG_SPLINE_MOVE_WATER_WALK        : SMSG_SPLINE_MOVE_LAND_WALK; break;
        case MOVEFLAG_SAFE_FALL:        opcode = apply ? SMSG_SPLINE_MOVE_FEATHER_FALL      : SMSG_SPLINE_MOVE_NORMAL_FALL; break;
        case MOVEFLAG_HOVER:            opcode = apply ? SMSG_SPLINE_MOVE_SET_HOVER         : SMSG_SPLINE_MOVE_UNSET_HOVER; break;
#else
        case MOVEFLAG_ROOT:             opcode = apply ? MSG_MOVE_ROOT                      : MSG_MOVE_UNROOT; break;
        case MOVEFLAG_WATERWALKING:     opcode = apply ? MSG_MOVE_WATER_WALK                : MSG_MOVE_WATER_WALK; break;
        case MOVEFLAG_SAFE_FALL:        opcode = apply ? MSG_MOVE_FEATHER_FALL              : MSG_MOVE_FEATHER_FALL; break;
        case MOVEFLAG_HOVER:            opcode = apply ? MSG_MOVE_HOVER                     : MSG_MOVE_HOVER; break;
#endif
        default:
            sLog.Out(LOG_MOVEMENT, LOG_LVL_ERROR, "MovementPacketSender::SendMovementFlagChangeToAll: Unsupported MovementFlag (%d), data not sent to client. %s", mFlag, unit->GetGuidStr().c_str());
            return;
    }

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    auto packet = std::make_unique<WorldPackets::Movement::MoveSplineSetFlag>(opcode);
    packet->moverGuid = unit->GetObjectGuid();
    unit->SendMovementMessageToSet(std::move(packet), true);
#else
    unit->MarkForMovementUpdate();
    if (Player* mover = unit->GetPlayerMovingMe())
    {
        auto packet = std::make_unique<WorldPackets::Movement::MoveUpdate>(opcode);
        packet->moverGuid = unit->GetObjectGuid();
        packet->movementInfo = unit->m_movementInfo;
        mover->GetCheatData()->LogMovementPacket(*packet);
        mover->GetSession()->SendPacket(std::move(packet));
    }
#endif
}

void MovementPacketSender::SendToggleRunWalkToAll(Unit* unit, bool run)
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    auto packet = std::make_unique<WorldPackets::Movement::MoveSplineSetFlag>(run ? SMSG_SPLINE_MOVE_SET_RUN_MODE : SMSG_SPLINE_MOVE_SET_WALK_MODE);
    packet->moverGuid = unit->GetObjectGuid();
    unit->SendMovementMessageToSet(std::move(packet), true);
#else
    auto packet = std::make_unique<WorldPackets::Movement::MoveUpdate>(run ? MSG_MOVE_SET_RUN_MODE : MSG_MOVE_SET_WALK_MODE);
    packet->moverGuid = unit->GetObjectGuid();
    packet->movementInfo = unit->m_movementInfo;
    unit->SendMovementMessageToSet(std::move(packet), true);
#endif
}
