/*
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 * Copyright (C) 2009-2011 MaNGOSZero <https://github.com/mangos/zero>
 * Copyright (C) 2011-2016 Nostalrius <https://nostalrius.org>
 * Copyright (C) 2016-2017 Elysium Project <https://github.com/elysium-project>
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

#include "Common.h"
#include "WorldPacket.h"
#include "Opcodes.h"
#include "Log.h"
#include "Player.h"
#include "Group.h"
#include "ObjectMgr.h"
#include "WorldSession.h"
#include "Object.h"
#include "Chat.h"
#include "BattleGroundMgr.h"
#include "BattleGroundWS.h"
#include "BattleGround.h"
#include "Language.h"
#include "ScriptMgr.h"
#include "World.h"
#include "Anticheat.h"

void WorldSession::HandleBattlemasterHelloOpcode(WorldPackets::Battleground::BattlemasterHello const& packet)
{
    Creature* pCreature = GetPlayer()->GetMap()->GetCreature(packet.guid);

    if (!pCreature)
        return;

    if (!pCreature->IsBattleMaster())                       // it's not battlemaster
        return;

    // Stop the npc if moving
    if (!pCreature->HasExtraFlag(CREATURE_FLAG_EXTRA_NO_MOVEMENT_PAUSE))
        pCreature->PauseOutOfCombatMovement();

    BattleGroundTypeId bgTypeId = sBattleGroundMgr.GetBattleMasterBG(pCreature->GetEntry());

    if (bgTypeId == BATTLEGROUND_TYPE_NONE)
        return;

    if (!_player->GetBGAccessByLevel(bgTypeId))
    {
        // temp, must be gossip message...
        SendNotification(LANG_YOUR_BG_LEVEL_REQ_ERROR);
        return;
    }

    _player->InterruptSpellsWithChannelFlags(AURA_INTERRUPT_INTERACTING_CANCELS);
    _player->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_INTERACTING_CANCELS);
    SendBattleGroundList(packet.guid, bgTypeId);
}

void WorldSession::SendBattleGroundList(ObjectGuid guid, BattleGroundTypeId bgTypeId)
{
    SendPacket(sBattleGroundMgr.BuildBattleGroundListPacket(guid, _player, bgTypeId));
}

#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_3_1
// The client only tells which battlemaster it talks to, not which battleground it wants.
static BattleGroundTypeId GetBattleGroundTypeIdByBattlemaster(Player const* player, ObjectGuid guid)
{
    Creature const* pCreature = player->GetMap()->GetCreature(guid);
    return pCreature ? sBattleGroundMgr.GetBattleMasterBG(pCreature->GetEntry()) : BATTLEGROUND_TYPE_NONE;
}
#endif

void WorldSession::HandleBattlefieldJoinOpcode(WorldPackets::Battleground::BattlefieldJoin const& packet)
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
    RequestBgJoinQueue(ObjectGuid{}, packet.instanceId, packet.mapId, packet.joinAsGroup);
#elif SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_3_1
    RequestBgJoinQueue(ObjectGuid{}, packet.instanceId, packet.mapId, false);
#else
    BattleGroundTypeId bgTypeId = GetBattleGroundTypeIdByBattlemaster(_player, packet.battlemasterGuid);
    if (bgTypeId == BATTLEGROUND_TYPE_NONE)
        return;

    RequestBgJoinQueue(packet.battlemasterGuid, packet.instanceId, GetBattleGrounMapIdByTypeId(bgTypeId), false);
#endif
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
void WorldSession::HandleBattlemasterJoinOpcode(WorldPackets::Battleground::BattlemasterJoin const& packet)
{
    RequestBgJoinQueue(packet.guid, packet.instanceId, packet.mapId, packet.joinAsGroup);
}
#endif

void WorldSession::RequestBgJoinQueue(ObjectGuid battlemaster, uint32 instanceId, uint32 mapId, bool joinAsGroup)
{
    bool queuedAtBGPortal = false;
    bool isPremade = false;
    Group* grp;

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    if (battlemaster == GetPlayer()->GetObjectGuid())
        queuedAtBGPortal = true;
#endif

    BattleGroundTypeId bgTypeId = GetBattleGroundTypeIdByMapId(mapId);

    if (bgTypeId == BATTLEGROUND_TYPE_NONE)
    {
        ProcessAnticheatAction("PassiveAnticheat", "Attempt to queue for invalid BG type", CHEAT_ACTION_LOG | CHEAT_ACTION_REPORT_GMS);
        return;
    }
    if (bgTypeId == BATTLEGROUND_AV && joinAsGroup)
    {
        ProcessAnticheatAction("PassiveAnticheat", "Attempt to queue for AV as group", CHEAT_ACTION_LOG | CHEAT_ACTION_REPORT_GMS);
        return;
    }

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    if (queuedAtBGPortal)
    {
        auto const& bgQueuePos = _player->GetBattleGroundEntryPoint();
        if (_player->GetMapId() != bgQueuePos.mapId || !_player->IsWithinDist3d(bgQueuePos, 50.0f))
        {
            ProcessAnticheatAction("PassiveAnticheat", "Attempt to queue for BG through out of range portal", CHEAT_ACTION_LOG | CHEAT_ACTION_REPORT_GMS);
            return;
        }
    }
    else
    {
        if (!_player->GetNPCIfCanInteractWith(battlemaster, UNIT_NPC_FLAG_BATTLEMASTER))
        {
            ProcessAnticheatAction("PassiveAnticheat", "Attempt to queue for BG through invalid creature", CHEAT_ACTION_LOG | CHEAT_ACTION_REPORT_GMS);
            return;
        }
    }
#else
    if (!_player->FindNearestInteractableNpcWithFlag(UNIT_NPC_FLAG_BATTLEMASTER))
    {
        auto const& bgQueuePos = _player->GetBattleGroundEntryPoint();
        if (_player->GetMapId() != bgQueuePos.mapId || !_player->IsWithinDist3d(bgQueuePos, 50.0f))
        {
            ProcessAnticheatAction("PassiveAnticheat", "Attempt to queue for BG through out of range portal", CHEAT_ACTION_LOG | CHEAT_ACTION_REPORT_GMS);
            return;
        }
        else
            queuedAtBGPortal = true;
    }
    else
        queuedAtBGPortal = false;
#endif

    // can do this, since it's battleground, not arena
    BattleGroundQueueTypeId bgQueueTypeId = BattleGroundMgr::BgQueueTypeId(bgTypeId);

    // ignore if player is already in BG
    if (_player->InBattleGround())
        return;

    // get bg instance or bg template if instance not found
    BattleGround *bg = nullptr;
    if (instanceId)
        bg = sBattleGroundMgr.GetBattleGroundThroughClientInstance(instanceId, bgTypeId);

    if (!bg && !(bg = sBattleGroundMgr.GetBattleGroundTemplate(bgTypeId)))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Battleground: no available bg / template found");
        return;
    }

    BattleGroundBracketId bgBracketId = _player->GetBattleGroundBracketIdFromLevel(bgTypeId);

    if (bgBracketId == BG_BRACKET_ID_NONE)
        return;

    // check queue conditions
    if (!joinAsGroup)
    {
        // check Deserter debuff
        if (!_player->CanJoinToBattleground())
        {
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
            _player->GetSession()->SendPacket(sBattleGroundMgr.BuildGroupJoinedBattlegroundPacket(BG_GROUPJOIN_DESERTERS));
#endif
            return;
        }
        // check if already in queue
        if (_player->GetBattleGroundQueueIndex(bgQueueTypeId) < PLAYER_MAX_BATTLEGROUND_QUEUES)
            //player is already in this queue
            return;
        // check if has free queue slots
        if (!_player->HasFreeBattleGroundQueueId())
            return;

        // if we're here, then the conditions to join a bg are met. We can proceed in joining.
        // _player->GetGroup() was already checked, grp is already initialized
        BattleGroundQueue& bgQueue = sBattleGroundMgr.m_battleGroundQueues[bgQueueTypeId];

        GroupQueueInfo* ginfo = bgQueue.AddGroup(_player, nullptr, bgTypeId, bgBracketId, isPremade, instanceId, nullptr);
        uint32 avgTime = bgQueue.GetAverageQueueWaitTime(ginfo, bgBracketId);
        // already checked if queueSlot is valid, now just get it
        uint32 queueSlot = _player->AddBattleGroundQueueId(bgQueueTypeId);
        // store entry point coords
        _player->SetBattleGroundEntryPoint(_player, queuedAtBGPortal);

        // send status packet (in queue)
        SendPacket(sBattleGroundMgr.BuildBattleGroundStatusPacket(bg, queueSlot, STATUS_WAIT_QUEUE, avgTime, 0));
        sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Battleground: player joined queue for bg queue type %u bg type %u: GUID %u, NAME %s", bgQueueTypeId, bgTypeId, _player->GetGUIDLow(), _player->GetName());
    }
    else
    {
        grp = _player->GetGroup();
        // no group found, error
        if (!grp)
            return;

        std::vector<uint32> excludedMembers;
        uint32 err = grp->CanJoinBattleGroundQueue(bgTypeId, bgQueueTypeId, 0, bg->GetMaxPlayersPerTeam(), _player, &excludedMembers);
        isPremade = sWorld.getConfig(CONFIG_UINT32_BATTLEGROUND_PREMADE_GROUP_WAIT_FOR_MATCH) &&
                    (grp->GetMembersCount() >= sWorld.getConfig(CONFIG_UINT32_BATTLEGROUND_PREMADE_QUEUE_GROUP_MIN_SIZE));

        if (err == BG_JOIN_ERR_GROUP_DESERTER)
        {
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
            _player->GetSession()->SendPacket(sBattleGroundMgr.BuildGroupJoinedBattlegroundPacket(BG_GROUPJOIN_DESERTERS));
#endif
            SendBattleGroundJoinError(err);
            return;
        }
        else if (err != BG_JOIN_ERR_OK)
        {
            SendBattleGroundJoinError(err);
            return;
        }

        // if we're here, then the conditions to join a bg are met. We can proceed in joining.

        // _player->GetGroup() was already checked, grp is already initialized
        BattleGroundQueue& bgQueue = sBattleGroundMgr.m_battleGroundQueues[bgQueueTypeId];
        sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Battleground: the following players are joining as group:");
        GroupQueueInfo* ginfo = bgQueue.AddGroup(_player, grp, bgTypeId, bgBracketId, isPremade, instanceId, &excludedMembers);
        uint32 avgTime = bgQueue.GetAverageQueueWaitTime(ginfo, bgBracketId);
        for (GroupReference* itr = grp->GetFirstMember(); itr != nullptr; itr = itr->next())
        {
            Player* member = itr->getSource();
            if (!member) continue;  // this should never happen

            if (std::find(excludedMembers.begin(), excludedMembers.end(), member->GetGUIDLow()) != excludedMembers.end())
            {
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
                member->GetSession()->SendPacket(sBattleGroundMgr.BuildGroupJoinedBattlegroundPacket(BG_GROUPJOIN_FAILED));
#endif
                SendBattleGroundJoinError(err);
                continue;
            }

            uint32 queueSlot = member->AddBattleGroundQueueId(bgQueueTypeId);           // add to queue
            member->SetBattleGroundEntryPoint(_player, queuedAtBGPortal);               // store entry point coords

            // send status packet (in queue)
            member->GetSession()->SendPacket(sBattleGroundMgr.BuildBattleGroundStatusPacket(bg, queueSlot, STATUS_WAIT_QUEUE, avgTime, 0));
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
            member->GetSession()->SendPacket(sBattleGroundMgr.BuildGroupJoinedBattlegroundPacket(bg->GetMapId()));
#endif
            sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Battleground: player joined queue for bg queue type %u bg type %u: GUID %u, NAME %s", bgQueueTypeId, bgTypeId, member->GetGUIDLow(), member->GetName());
        }
        sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Battleground: group end");
    }

    sBattleGroundMgr.ScheduleQueueUpdate(bgQueueTypeId, bgTypeId, bgBracketId);
}

void WorldSession::HandleBattleGroundPlayerPositionsOpcode(NullClientPacket const& /*packet*/)
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
    // empty opcode
    BattleGround *bg = _player->GetBattleGround();
    if (!bg)                                                // can't be received if player not in battleground
        return;

    auto packet = std::make_unique<WorldPackets::Battleground::BattlegroundPlayerPositions>();
    if (_player->GetGroup() != bg->GetBgRaid(_player->GetTeam()))
    {
        for (auto const& itr : bg->GetPlayers())
        {
            if (_player->GetTeam() == itr.second.playerTeam)
            {
                if (Player const* pPlayer = sObjectMgr.GetPlayer(itr.first))
                {
                    WorldPackets::Battleground::BattlegroundPlayerPosition position;
                    position.playerGuid = pPlayer->GetObjectGuid();
                    position.x = pPlayer->GetPositionX();
                    position.y = pPlayer->GetPositionY();
                    packet->players.push_back(position);
                }
            }
        }
    }

    switch (bg->GetTypeID())
    {
        case BATTLEGROUND_WS:
        {
            Player* pFlagCarrier;
            if (_player->GetTeam() == ALLIANCE)
                pFlagCarrier = sObjectMgr.GetPlayer(((BattleGroundWS*)bg)->GetHordeFlagPickerGuid());
            else
                pFlagCarrier = sObjectMgr.GetPlayer(((BattleGroundWS*)bg)->GetAllianceFlagPickerGuid());

            if (pFlagCarrier)
            {
                WorldPackets::Battleground::BattlegroundPlayerPosition position;
                position.playerGuid = pFlagCarrier->GetObjectGuid();
                position.x = pFlagCarrier->GetPositionX();
                position.y = pFlagCarrier->GetPositionY();
                packet->flagCarrier = position;
            }
            break;
        }
        default:
        {
            // other battlegrounds don't have flag carriers
            break;
        }
    }

    SendPacket(std::move(packet));
#endif
}

void WorldSession::HandlePVPLogDataOpcode(NullClientPacket const& /*packet*/)
{
    BattleGround *bg = _player->GetBattleGround();
    if (!bg)
        return;

    if (bg->GetStatus() != STATUS_WAIT_LEAVE)
    {
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
        SendPacket(sBattleGroundMgr.BuildPvpLogDataPacket(bg));
#endif
    }
    else
        SendPacket(bg->GetFinalScorePacket());
}

void WorldSession::HandleBattlefieldListOpcode(WorldPackets::Battleground::BattlefieldListRequest const& packet)
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    BattleGroundTypeId bgTypeId = GetBattleGroundTypeIdByMapId(packet.mapId);
#elif SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_3_1
    BattleGroundTypeId bgTypeId = BattleGroundTypeId(_player->GetQueuedBattleground());
#else
    BattleGroundTypeId bgTypeId = GetBattleGroundTypeIdByBattlemaster(_player, packet.battlemasterGuid);
#endif

    if (bgTypeId == BATTLEGROUND_TYPE_NONE)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Battleground: invalid bgtype received.");
        return;
    }

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_3_1
    SendPacket(sBattleGroundMgr.BuildBattleGroundListPacket(_player->GetObjectGuid(), _player, BattleGroundTypeId(bgTypeId)));
#else
    SendPacket(sBattleGroundMgr.BuildBattleGroundListPacket(packet.battlemasterGuid, _player, bgTypeId));
#endif
}

void WorldSession::HandleBattleFieldPortOpcode(WorldPackets::Battleground::BattleFieldPort const& packet)
{
    uint8 action = packet.action; // enter battle 0x1, leave queue 0x0
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    uint32 mapId = packet.mapId;
    BattleGroundTypeId bgTypeId = GetBattleGroundTypeIdByMapId(mapId);
#else
    uint32 mapId = 0;
    BattleGroundTypeId bgTypeId = BattleGroundTypeId(_player->GetQueuedBattleground());
#endif

    if (bgTypeId == BATTLEGROUND_TYPE_NONE)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "BattlegroundHandler: invalid bg map (%u) received.", mapId);
        return;
    }
    if (!_player->InBattleGroundQueue())
    {
        sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "BattlegroundHandler: Invalid CMSG_BATTLEFIELD_PORT received from player (%u), he is not in bg_queue.", _player->GetGUIDLow());
        return;
    }

    //get GroupQueueInfo from BattleGroundQueue
    BattleGroundQueueTypeId bgQueueTypeId = BattleGroundMgr::BgQueueTypeId(bgTypeId);
    BattleGroundQueue& bgQueue = sBattleGroundMgr.m_battleGroundQueues[bgQueueTypeId];
    //we must use temporary variable, because GroupQueueInfo pointer can be deleted in BattleGroundQueue::RemovePlayer() function
    GroupQueueInfo ginfo;
    if (!bgQueue.GetPlayerGroupInfoData(_player->GetObjectGuid(), &ginfo))
    {
        sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "BattlegroundHandler: itrplayerstatus not found.");
        return;
    }
    // if action == 1, then instanceId is required
    if (!ginfo.isInvitedToBgInstanceGuid && action == 1)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "BattlegroundHandler: instance not found.");
        return;
    }

    BattleGround *bg = sBattleGroundMgr.GetBattleGround(ginfo.isInvitedToBgInstanceGuid, bgTypeId);

    // bg template might and must be used in case of leaving queue, when instance is not created yet
    if (!bg && action == 0)
        bg = sBattleGroundMgr.GetBattleGroundTemplate(bgTypeId);

    if (!bg)
    {
        sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "BattlegroundHandler: bgTemplate not found for type id %u.", bgTypeId);
        return;
    }

    //some checks if player isn't cheating - it is not exactly cheating, but we cannot allow it
    if (action == 1)
    {
        //if player is trying to enter battleground and he has deserter debuff, we must just remove him from queue
        if (!_player->CanJoinToBattleground())
        {
            //send bg command result to show nice message
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
            _player->GetSession()->SendPacket(sBattleGroundMgr.BuildGroupJoinedBattlegroundPacket(BG_GROUPJOIN_DESERTERS));
#endif
            action = 0;
            sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Battleground: player %s (%u) has a deserter debuff, do not port him to battleground!", _player->GetName(), _player->GetGUIDLow());
        }

        //if player don't match battleground max level, then do not allow him to enter! (this might happen when player leveled up during his waiting in queue
        if (_player->GetLevel() > bg->GetMaxLevel())
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Battleground: Player %s (%u) has level (%u) higher than maxlevel (%u) of battleground (%u)! Do not port him to battleground!",
                          _player->GetName(), _player->GetGUIDLow(), _player->GetLevel(), bg->GetMaxLevel(), bg->GetTypeID());
            action = 0;
        }

        // do not allow entering bg which is already over
        if (bg->GetStatus() == STATUS_WAIT_LEAVE)
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Battleground: Player %s (%u) is attempting to enter battleground (%u) which has already ended!",
                _player->GetName(), _player->GetGUIDLow(), bg->GetTypeID());
            action = 0;
        }
    }

    uint32 queueSlot = _player->GetBattleGroundQueueIndex(bgQueueTypeId);
    switch (action)
    {
        case 1:                                         // port to battleground
            if (!_player->IsInvitedForBattleGroundQueueType(bgQueueTypeId))
            {
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Battleground: Player %s (%u) is not invited in queue type %u !", _player->GetName(), _player->GetGUIDLow(), bgQueueTypeId);
                return;                                 // cheating?
            }

            // resurrect the player
            if (!_player->IsAlive())
            {
                _player->ResurrectPlayer(1.0f);
                _player->SpawnCorpseBones();
            }
            // stop taxi flight at port
            if (_player->IsTaxiFlying())
            {
                _player->GetMotionMaster()->MovementExpired();
                _player->m_taxi.ClearTaxiDestinations();
            }

            _player->GetSession()->SendPacket(sBattleGroundMgr.BuildBattleGroundStatusPacket(bg, queueSlot, STATUS_IN_PROGRESS, 0, bg->GetStartTime()));
            // remove battleground queue status from BGmgr
            bgQueue.RemovePlayer(_player->GetObjectGuid(), false);
            // this is still needed here if battleground "jumping" shouldn't add deserter debuff
            // also this is required to prevent stuck at old battleground after SetBattleGroundId set to new
            if (BattleGround *currentBg = _player->GetBattleGround())
                currentBg->RemovePlayerAtLeave(_player->GetObjectGuid(), false, true);

            // set the destination instance id
            _player->SetBattleGroundId(bg->GetInstanceID(), bgTypeId);
            // set the destination team
            _player->SetBGTeam(ginfo.groupTeam);
            // bg->HandleBeforeTeleportToBattleGround(_player);
            sBattleGroundMgr.SendToBattleGround(_player, ginfo.isInvitedToBgInstanceGuid, bgTypeId);
            // add only in HandleMoveWorldPortAck()
            // bg->AddPlayer(_player,team);
            sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Battleground: player %s (%u) joined battle for bg %u, bgtype %u, queue type %u.", _player->GetName(), _player->GetGUIDLow(), bg->GetInstanceID(), bg->GetTypeID(), bgQueueTypeId);
            sLog.Out(LOG_BG, LOG_LVL_DETAIL, "[%u,%u]: %s:%u [%u:%s] enters",
                     bg->GetMapId(), bg->GetInstanceID(),
                     _player->GetName(),
                     _player->GetGUIDLow(),
                     GetAccountId(), GetRemoteAddress().c_str());
            break;
        case 0:                                         // leave queue
            _player->RemoveBattleGroundQueueId(bgQueueTypeId);  // must be called this way, because if you move this call to queue->removeplayer, it causes bugs
            bgQueue.RemovePlayer(_player->GetObjectGuid(), true);
            // player left queue, we should update it
            sBattleGroundMgr.ScheduleQueueUpdate(bgQueueTypeId, bgTypeId, _player->GetBattleGroundBracketIdFromLevel(bgTypeId));
            SendPacket(sBattleGroundMgr.BuildBattleGroundStatusPacket(bg, queueSlot, STATUS_NONE, 0, 0));
            sLog.Out(LOG_BASIC, LOG_LVL_DEBUG, "Battleground: player %s (%u) left queue for bgtype %u, queue type %u.", _player->GetName(), _player->GetGUIDLow(), bg->GetTypeID(), bgQueueTypeId);
            sLog.Out(LOG_BG, LOG_LVL_DETAIL, "[%u,%u] %s:%u [%u:%s] leaves queue, bgTypeId: %u",
                     bg->GetMapId(), bg->GetInstanceID(),
                     _player->GetName(),
                     _player->GetGUIDLow(),
                     GetAccountId(), GetRemoteAddress().c_str(),
                     bgTypeId);
            break;
        default:
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Battleground port: unknown action %u", action);
            break;
    }
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
void WorldSession::HandleLeaveBattlefieldOpcode(WorldPackets::Battleground::LeaveBattlefield const& packet)
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    if (_player->GetMapId() != packet.mapId)
        return;
#endif

    // not allow leave battleground in combat
    if (_player->IsInCombat())
        if (BattleGround* bg = _player->GetBattleGround())
            if (bg->GetStatus() != STATUS_WAIT_LEAVE)
                return;

    _player->LeaveBattleground();
}
#endif

void WorldSession::HandleBattlefieldStatusOpcode(NullClientPacket const& /*packet*/)
{
    // empty opcode
    // we must update all queues here
    BattleGround *bg = nullptr;
    for (uint8 i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
    {
        BattleGroundQueueTypeId bgQueueTypeId = _player->GetBattleGroundQueueTypeId(i);
        if (!bgQueueTypeId)
            continue;

        BattleGroundTypeId bgTypeId = BattleGroundMgr::BgTemplateId(bgQueueTypeId);
        if (bgTypeId == _player->GetBattleGroundTypeId())
        {
            bg = _player->GetBattleGround();
            //so i must use bg pointer to get that information
            if (bg)
            {
                // this line is checked, i only don't know if GetStartTime is changing itself after bg end!
                // send status in BattleGround
                SendPacket(sBattleGroundMgr.BuildBattleGroundStatusPacket(bg, i, STATUS_IN_PROGRESS, bg->GetEndTime(), bg->GetStartTime()));
                continue;
            }
        }
        //we are sending update to player about queue - he can be invited there!
        //get GroupQueueInfo for queue status
        BattleGroundQueue& bgQueue = sBattleGroundMgr.m_battleGroundQueues[bgQueueTypeId];
        GroupQueueInfo ginfo;
        if (!bgQueue.GetPlayerGroupInfoData(_player->GetObjectGuid(), &ginfo))
            continue;
        if (ginfo.isInvitedToBgInstanceGuid)
        {
            bg = sBattleGroundMgr.GetBattleGround(ginfo.isInvitedToBgInstanceGuid, bgTypeId);
            if (!bg)
                continue;
            uint32 remainingTime = WorldTimer::getMSTimeDiff(WorldTimer::getMSTime(), ginfo.removeInviteTime);
            // send status invited to BattleGround
            SendPacket(sBattleGroundMgr.BuildBattleGroundStatusPacket(bg, i, STATUS_WAIT_JOIN, remainingTime, 0));
        }
        else
        {
            bg = sBattleGroundMgr.GetBattleGroundTemplate(bgTypeId);
            if (!bg)
                continue;
            uint32 avgTime = bgQueue.GetAverageQueueWaitTime(&ginfo, _player->GetBattleGroundBracketIdFromLevel(bgTypeId));
            // send status in BattleGround Queue
            SendPacket(sBattleGroundMgr.BuildBattleGroundStatusPacket(bg, i, STATUS_WAIT_QUEUE, avgTime, WorldTimer::getMSTimeDiff(ginfo.joinTime, WorldTimer::getMSTime())));
        }
    }
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
void WorldSession::HandleAreaSpiritHealerQueryOpcode(WorldPackets::Battleground::AreaSpiritHealerQuery const& packet)
{
    BattleGround *bg = _player->GetBattleGround();
    if (!bg)
        return;

    Creature* unit = GetPlayer()->GetMap()->GetCreature(packet.guid);
    if (!unit)
        return;

    if (!unit->IsSpiritService())                           // it's not spirit service
        return;

    unit->SendAreaSpiritHealerQueryOpcode(GetPlayer());
}
#endif

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
void WorldSession::HandleAreaSpiritHealerQueueOpcode(WorldPackets::Battleground::AreaSpiritHealerQueue const& packet)
{
    BattleGround *bg = _player->GetBattleGround();
    if (!bg)
        return;

    Creature* unit = GetPlayer()->GetMap()->GetCreature(packet.guid);
    if (!unit)
        return;

    if (!unit->IsSpiritService())                           // it's not spirit service
        return;

    sScriptMgr.OnGossipHello(GetPlayer(), unit);
}
#endif

void WorldSession::SendBattleGroundJoinError(uint8 err)
{
    WorldPacket data;
    int32 msg;
    switch (err)
    {
        case BG_JOIN_ERR_OFFLINE_MEMBER:
            msg = LANG_BG_GROUP_OFFLINE_MEMBER;
            break;
        case BG_JOIN_ERR_GROUP_TOO_MANY:
            msg = LANG_BG_GROUP_TOO_LARGE;
            break;
        case BG_JOIN_ERR_MIXED_FACTION:
            msg = LANG_BG_GROUP_MIXED_FACTION;
            break;
        case BG_JOIN_ERR_MIXED_LEVELS:
            msg = LANG_BG_GROUP_MIXED_LEVELS;
            break;
        case BG_JOIN_ERR_GROUP_MEMBER_ALREADY_IN_QUEUE:
            msg = LANG_BG_GROUP_MEMBER_ALREADY_IN_QUEUE;
            break;
        case BG_JOIN_ERR_GROUP_DESERTER:
            msg = LANG_BG_GROUP_MEMBER_DESERTER;
            break;
        case BG_JOIN_ERR_ALL_QUEUES_USED:
            msg = LANG_BG_GROUP_MEMBER_NO_FREE_QUEUE_SLOTS;
            break;
        case BG_JOIN_ERR_GROUP_NOT_ENOUGH:
        //case BG_JOIN_ERR_MIXED_ARENATEAM:
        default:
            return;
            break;
    }
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    ChatHandler::BuildChatPacket(data, CHAT_MSG_BG_SYSTEM_NEUTRAL, GetMangosString(msg), LANG_UNIVERSAL);
#else
    ChatHandler::BuildChatPacket(data, CHAT_MSG_SYSTEM, GetMangosString(msg), LANG_UNIVERSAL);
#endif
    SendPacket(&data);
}
