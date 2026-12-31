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

#include "LFGQueue.h"
#include "World.h"
#include "LFGMgr.h"
#include "WorldPacket.h"
#include "Player.h"
#include "ObjectMgr.h"
#include "Group.h"
#include "Server/Packets/MiscPackets.h"

#include <array>

std::array<LfgRoles, 3> PotentialRoles =
{
    PLAYER_ROLE_TANK,
    PLAYER_ROLE_HEALER,
    PLAYER_ROLE_DAMAGE
};

void LFGPlayerQueueInfo::CalculateRoles(Classes playerClass)
{
    roleMask = LFGMgr::CalculateRoles(playerClass);

    // Determine role priority
    for (LfgRoles role : PotentialRoles)
        rolePriority.emplace_back(std::pair<LfgRoles, LfgRolePriority>(role, LFGMgr::GetPriority(playerClass, role)));
}

void LFGPlayerQueueInfo::CalculateTalentRoles(Player* player)
{
    roleMask = LFGMgr::CalculateTalentRoles(player);

    // Determine role priority
    for (LfgRoles role : PotentialRoles)
        rolePriority.emplace_back(std::pair<LfgRoles, LfgRolePriority>(role, LFGMgr::GetPriority(Classes(player->GetClass()), role)));
}

LfgRolePriority LFGPlayerQueueInfo::GetRolePriority(LfgRoles role)
{
    for (const auto& iter : rolePriority)
    {
        if (iter.first == role)
            return iter.second;
    }

    return LFG_PRIORITY_NONE;
}

void LFGQueue::Update()
{
    TimePoint previously = std::chrono::time_point_cast<std::chrono::milliseconds>(Clock::now());
    while (!World::IsStopped())
    {
        TimePoint const now = std::chrono::time_point_cast<std::chrono::milliseconds>(Clock::now());
        uint32 const diff = (now - previously).count();

        GetMessager().Execute(this);

        if (m_queuedGroups.empty() && m_queuedPlayers.empty())
            goto NEXT_ITERATION;

        // Iterate over QueuedPlayersMap to update players timers and remove offline/disconnected players.
        for (auto itr = m_queuedPlayers.begin(); itr != m_queuedPlayers.end();)
        {
            itr->second.timeInLFG += diff;

            // Update player timer and give him queue priority.
            if (itr->second.timeInLFG >= (30 * MINUTE * IN_MILLISECONDS))
                itr->second.hasQueuePriority = true;

            // if matchmaking enabled, ignore talents after some time (default 5 min)
            if (sWorld.getConfig(CONFIG_BOOL_LFG_MATCHMAKING) && itr->second.timeInLFG >= (sWorld.getConfig(CONFIG_UINT32_LFG_MATCHMAKING_TIMER) * IN_MILLISECONDS))
            {
                itr->second.rolePriority.clear();
                itr->second.CalculateRoles((Classes)itr->second.playerClass);
            }

            ++itr;
        }

        if (!m_queuedGroups.empty())
        {
            // Iterate over QueuedGroupsMap to fill groups with roles they're missing.
            for (QueuedGroupsMap::iterator qGroup = m_queuedGroups.begin(); qGroup != m_queuedGroups.end();)
            {
                // Remove group from queue if it has been filled by players manually inviting.
                // We fill 1 group per update since removing it from the queue invalidates
                // the iterator and we can save on performance a little.
                // Iterate over QueuedPlayersMap to find suitable player to join group
                QueuedPlayersMap::iterator next = m_queuedPlayers.begin();
                for (QueuedPlayersMap::iterator qPlayer = next; next != m_queuedPlayers.end(); qPlayer = next)
                {
                    // Pre-increment iterator here since FindRoleToGroup() may remove qPlayer
                    // from the map
                    ++next;

                    // Check here that players team and areaId they're in queue are same
                    if (qPlayer->second.team == qGroup->second.team &&
                        qPlayer->second.areaId == qGroup->second.areaId)
                    {
                        bool groupFound = false;
                        // Find any role that this player matches and that the group requires. If none,
                        // then continue onto the next group.
                        for (LfgRoles role : PotentialRoles)
                        {
                            if (!(qPlayer->second.roleMask & role))
                                continue;

                            if ((role & qGroup->second.availableRoles) == role && FindRoleToGroup(qPlayer->first, qGroup->first, role))
                            {
                                groupFound = true;
                                break;
                            }
                        }

                        // If we found a group and it's now full, break. If it's not full,
                        // go onto the next player and maybe they can fill it.
                        if (groupFound && qGroup->second.playerCount == 5)
                        {
                            break;
                        }
                    }
                }

                if (qGroup->second.playerCount == 5)
                {
                    RemoveGroupFromQueue(qGroup->first, GROUP_SYSTEM_LEAVE);
                    break;
                }

                // Update group timer. After each 5 minutes group will be broadcasted they're still waiting more members.
                if (qGroup->second.groupTimer <= diff)
                {
                    qGroup->second.groupTimer = 5 * MINUTE * IN_MILLISECONDS;
                    sWorld.GetMessager().AddMessage([groupId = qGroup->first](World* world)
                    {
                        if (Group* group = sObjectMgr.GetGroupById(groupId))
                            group->BroadcastPacket(std::make_unique<WorldPackets::Misc::MeetingstoneInProgress>(), true);
                    });
                }
                else
                {
                    qGroup->second.groupTimer -= diff;
                }

                ++qGroup;
            }
        }

        // Pick first 2 players and form group out of them also inserting them into queue as group.
        if (m_queuedPlayers.size() >= m_groupSize)
        {
            // Pick Leader as first target.
            QueuedPlayersMap::iterator leader = m_queuedPlayers.begin();

            std::vector<ObjectGuid> playersInArea;
            FindInArea(playersInArea, leader->second.areaId, leader->second.team, leader->first);

            // 4 players + the leader
            if (playersInArea.size() >= m_groupSize - 1)
            {
                ObjectGuid leaderGuid = leader->first;
                ObjectGuid memberGuid = playersInArea.front();
                uint32 areaId = leader->second.areaId;
                LFGPlayerQueueInfo leaderInfo = leader->second;
                LFGPlayerQueueInfo memberInfo = m_queuedPlayers[memberGuid];

                RemovePlayerFromQueue(leaderGuid, PLAYER_SYSTEM_LEAVE);
                RemovePlayerFromQueue(memberGuid, PLAYER_SYSTEM_LEAVE);

                sWorld.GetMessager().AddMessage([leaderGuid, memberGuid, areaId, leaderInfo, memberInfo](World* world)
                {
                    Player* leader = ObjectAccessor::FindPlayerNotInWorld(leaderGuid);
                    Player* member = ObjectAccessor::FindPlayerNotInWorld(memberGuid);

                    if (!leader || !member)
                    {
                        if (leader)
                        {
                            sWorld.GetLFGQueue().GetMessager().AddMessage([leaderInfo, leaderGuid](LFGQueue* queue)
                            {
                                queue->ReturnPlayer(leaderInfo, leaderGuid);
                            });
                        }
                        if (member)
                        {
                            sWorld.GetLFGQueue().GetMessager().AddMessage([memberInfo, memberGuid](LFGQueue* queue)
                            {
                                queue->ReturnPlayer(memberInfo, memberGuid);
                            });
                        }
                        return;
                    }

                    WorldPackets::Misc::MeetingstoneMemberAdded packet;
                    packet.playerGuid = member->GetObjectGuid();

                    // TODO Use broadcaster which does the binary conversion automatically
                    WorldPacket data;
                    packet.WritePacket(data);
                    leader->GetSession()->SendPacket(&data);

                    Group* newQueueGroup = new Group;
                    if (!newQueueGroup->IsCreated())
                    {
                        if (newQueueGroup->Create(leader->GetObjectGuid(), leader->GetName()))
                            sObjectMgr.AddGroup(newQueueGroup);
                        else
                        {
                            // should never be reached for a newly created group
                            MANGOS_ASSERT(false);
                        }
                    }

                    // Add member to the group. Leader is already added upon creation of group.
                    newQueueGroup->AddMember(member->GetObjectGuid(), member->GetName(), GROUP_LFG);

                    // Add this new group to GroupQueue now and remove players from PlayerQueue - there will be a moment in time when the group isnt in queue
                    sLFGMgr.AddToQueue(leader, areaId);
                });
            }
        }

    NEXT_ITERATION:
        previously = now;
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

bool LFGQueue::IsPlayerInQueue(ObjectGuid const& plrGuid) const
{
    return m_queuedPlayers.find(plrGuid) != m_queuedPlayers.end();
}

bool LFGQueue::IsGroupInQueue(uint32 groupId) const
{
    return m_queuedGroups.find(groupId) != m_queuedGroups.end();
}

void LFGQueue::UpdateGroup(LFGGroupQueueInfo const& groupInfo, bool join, ObjectGuid playerGuid, uint32 groupId)
{
    auto itr = m_queuedGroups.find(groupId);
    if (itr == m_queuedGroups.end())
        return; // already removed
    auto& existingGroupInfo = itr->second;
    if (existingGroupInfo.playerCount == groupInfo.playerCount)
        return;

    existingGroupInfo.availableRoles = groupInfo.availableRoles;
    existingGroupInfo.dpsCount = groupInfo.dpsCount;
    existingGroupInfo.playerCount = groupInfo.playerCount;

    if (groupInfo.playerCount == 5)
        RemoveGroupFromQueue(groupId, GROUP_SYSTEM_LEAVE);
}

void LFGQueue::AddGroup(LFGGroupQueueInfo const& groupInfo, uint32 groupId)
{
    m_queuedGroups[groupId] = groupInfo;

    sWorld.GetMessager().AddMessage([groupId = groupId, areaId = groupInfo.areaId](World* world)
    {
        Group* group = sObjectMgr.GetGroupById(groupId);
        if (!group)
            return;

        auto packet = std::make_unique<WorldPackets::Misc::MeetingstoneSetQueue>();
        packet->areaId = areaId;
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_4_2
        packet->idempotencyToken = 0; // TODO: Must forward this
#else
        packet->status = MEETINGSTONE_STATUS_JOINED_QUEUE;
#endif
        group->BroadcastPacket(std::move(packet), true);
    });
}

void LFGQueue::AddPlayer(LFGPlayerQueueInfo const& playerInfo, ObjectGuid playerGuid)
{
    m_queuedPlayers[playerGuid] = playerInfo;

    sWorld.GetMessager().AddMessage([playerGuid, areaId = playerInfo.areaId](World* world)
    {
        if (Player* player = sObjectMgr.GetPlayer(playerGuid))
            player->GetSession()->SendMeetingstoneSetqueue(areaId, MEETINGSTONE_STATUS_JOINED_QUEUE);
    });
}

void LFGQueue::ReturnPlayer(LFGPlayerQueueInfo const& playerInfo, ObjectGuid playerGuid)
{
    // Keeps the newer entry if the player has joined again meanwhile.
    m_queuedPlayers.emplace(playerGuid, playerInfo);
}

void LFGQueue::ReturnGroup(LFGGroupQueueInfo const& groupInfo, uint32 groupId)
{
    m_queuedGroups.emplace(groupId, groupInfo);
}

void LFGQueue::UndoGroupMatch(uint32 groupId, LfgRoles role)
{
    auto itr = m_queuedGroups.find(groupId);
    if (itr == m_queuedGroups.end())
        return; // Already taken out as complete, RemoveGroupFromQueue puts it back.

    LFGGroupQueueInfo& groupInfo = itr->second;
    groupInfo.availableRoles |= role;
    if (role == PLAYER_ROLE_DAMAGE && groupInfo.dpsCount > 0)
        --groupInfo.dpsCount;
    if (groupInfo.playerCount > 0)
        --groupInfo.playerCount;
}

void LFGQueue::FindInArea(std::vector<ObjectGuid>& players, uint32 area, uint32 team, ObjectGuid const& exclude)
{
    for (const auto& itr : m_queuedPlayers)
    {
        if (itr.first == exclude)
            continue;

        if (itr.second.areaId == area && itr.second.team == team)
            players.push_back(itr.first);
    }
}

// Don't pass playerGuid by ref since we may destroy it in RemovePlayerFromQueue
bool LFGQueue::FindRoleToGroup(ObjectGuid playerGuid, uint32 groupId, LfgRoles role)
{
    QueuedGroupsMap::iterator qGroup = m_queuedGroups.find(groupId);
    QueuedPlayersMap::iterator qPlayer = m_queuedPlayers.find(playerGuid);

    if (qGroup != m_queuedGroups.end() && qPlayer != m_queuedPlayers.end())
    {
        bool queueTimePriority = qPlayer->second.hasQueuePriority;
        bool classPriority = qPlayer->second.GetRolePriority(role);
        // Iterate over QueuedPlayersMap to find if players have been longer in Queue.
        for (auto& itr : m_queuedPlayers)
        {
            if (qPlayer->first == itr.first)
                continue;

            // Ignore players queuing for a different dungeon or from opposite factions
            if (qPlayer->second.areaId != itr.second.areaId || qPlayer->second.team != itr.second.team)
                continue;

            // Compare priority/queue time to players that can fill the same role
            if ((itr.second.roleMask & role) == role)
            {
                bool otherTimePriority = itr.second.hasQueuePriority;
                bool otherClassPriority = itr.second.GetRolePriority(role);
                bool otherLongerInQueue = itr.second.timeInLFG > qPlayer->second.timeInLFG;

                // Another player is more valuable in this role, they have priority
                if (otherClassPriority > classPriority)
                    return false;

                // If the other player has time priority and has spent longer in the queue,
                // they are ahead of us
                if (otherTimePriority && otherLongerInQueue)
                    return false;

                // We do not have priority in the queue and they have spent longer
                // in the queue, that means they are ahead
                if (!queueTimePriority && otherLongerInQueue)
                    return false;
            }
        }

        switch (role)
        {
            case PLAYER_ROLE_TANK:
            {
                // Remove tank flag if player can perform tank role.
                qGroup->second.availableRoles &= ~PLAYER_ROLE_TANK;
                break;
            }
            case PLAYER_ROLE_HEALER:
            {
                // Remove healer flag if player can perform healer role.
                qGroup->second.availableRoles &= ~PLAYER_ROLE_HEALER;
                break;
            }
            case PLAYER_ROLE_DAMAGE:
            {
                if (qGroup->second.dpsCount < LFGMgr::GetMaximumDPSSlots())
                {
                    // Update dps count first.
                    ++qGroup->second.dpsCount;

                    // Remove dps flag if there is enough dps in group.
                    if (qGroup->second.dpsCount >= LFGMgr::GetMaximumDPSSlots())
                        qGroup->second.availableRoles &= ~PLAYER_ROLE_DAMAGE;
                }
                break;
            }
            default:
            {
                return false;
            }
        }

        // Remove player from queue.
        LFGPlayerQueueInfo playerInfo = qPlayer->second;
        RemovePlayerFromQueue(qPlayer->first, PLAYER_SYSTEM_LEAVE);

        ++qGroup->second.playerCount;

        sWorld.GetMessager().AddMessage([playerGuid, groupId, role, playerInfo](World* world)
        {
            Group* group = sObjectMgr.GetGroupById(groupId);
            Player* player = ObjectAccessor::FindPlayerNotInWorld(playerGuid);

            if (!group || !player)
            {
                if (player)
                {
                    sWorld.GetLFGQueue().GetMessager().AddMessage([playerInfo, playerGuid](LFGQueue* queue)
                    {
                        queue->ReturnPlayer(playerInfo, playerGuid);
                    });
                }

                if (group)
                {
                    sWorld.GetLFGQueue().GetMessager().AddMessage([groupId, role](LFGQueue* queue)
                    {
                        queue->UndoGroupMatch(groupId, role);
                    });
                }
                return;
            }

            // The queue counts one too few if the leader uses the stone again while a match is taken back.
            // The group is complete then, and this player keeps looking.
            if (group->IsFull() && !group->IsMember(playerGuid))
            {
                sWorld.GetLFGQueue().GetMessager().AddMessage([playerInfo, playerGuid](LFGQueue* queue)
                {
                    queue->ReturnPlayer(playerInfo, playerGuid);
                });

                sWorld.GetLFGQueue().GetMessager().AddMessage([groupId](LFGQueue* queue)
                {
                    queue->RemoveGroupFromQueue(groupId, GROUP_SYSTEM_LEAVE);
                });
                return;
            }

            auto packet = std::make_unique<WorldPackets::Misc::MeetingstoneMemberAdded>();
            packet->playerGuid = playerGuid;
            group->BroadcastPacket(std::move(packet), true);

            // Add member to the group.
            group->AddMember(playerGuid, player->GetName(), GROUP_LFG);
        });

        // Found player return true.
        return true;
    }

    return false;
}

void LFGQueue::RemovePlayerFromQueue(ObjectGuid playerGuid, PlayerLeaveMethod leaveMethod)
{
    auto itr = m_queuedPlayers.find(playerGuid);
    if (itr != m_queuedPlayers.end())
    {
        if (leaveMethod == PLAYER_CLIENT_LEAVE)
        {
            sWorld.GetMessager().AddMessage([playerGuid](World* world)
                {
                    if (Player* player = sObjectMgr.GetPlayer(playerGuid))
                    {
                        if (player->GetSession())
                        {
                            WorldPackets::Misc::MeetingstoneSetQueue packet;
                            packet.areaId = 0;
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_4_2
                            packet.idempotencyToken = 0; // TODO: Must forward this
#else
                            packet.status = MEETINGSTONE_STATUS_LEAVE_QUEUE;
#endif

                            // TODO Use broadcaster which does the binary conversion automatically
                            WorldPacket data;
                            packet.WritePacket(data);
                            player->GetSession()->SendPacket(&data);
                        }

                        player->SetLFGAreaId(0);
                    }
                });
        }

        m_queuedPlayers.erase(itr);
    }
}

void LFGQueue::RemoveGroupFromQueue(uint32 groupId, GroupLeaveMethod leaveMethod)
{
    QueuedGroupsMap::iterator iter = m_queuedGroups.find(groupId);

    if (iter != m_queuedGroups.end())
    {
        sWorld.GetMessager().AddMessage([groupId, leaveMethod, groupInfo = iter->second](World* world)
        {
            if (Group* grp = sObjectMgr.GetGroupById(groupId))
            {
                // The queue counted five, but someone could not be added (see FindRoleToGroup). Keep looking.
                if (leaveMethod == GROUP_SYSTEM_LEAVE && grp->GetMembersCount() < MAX_GROUP_SIZE)
                {
                    LFGGroupQueueInfo updatedInfo = groupInfo;
                    grp->CalculateLFGRoles(updatedInfo);

                    // A late leave message can have cleared the area although the leader has joined again.
                    if (updatedInfo.areaId)
                        grp->SetLFGAreaId(updatedInfo.areaId);

                    sWorld.GetLFGQueue().GetMessager().AddMessage([groupId, updatedInfo](LFGQueue* queue)
                    {
                        queue->ReturnGroup(updatedInfo, groupId);
                    });
                    return;
                }

                if (leaveMethod == GROUP_CLIENT_LEAVE)
                {
                    auto packet = std::make_unique<WorldPackets::Misc::MeetingstoneSetQueue>();
                    packet->areaId = 0;
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_4_2
                    packet->idempotencyToken = 0; // TODO: Must forward this
#else
                    packet->status = MEETINGSTONE_STATUS_LEAVE_QUEUE;
#endif
                    grp->BroadcastPacket(std::move(packet), true);
                }
                else
                {
                    // Send complete information to party
                    {
                        grp->BroadcastPacket(std::make_unique<WorldPackets::Misc::MeetingstoneComplete>(), true);
                    }

                    // Reset UI for party
                    {
                        auto packet = std::make_unique<WorldPackets::Misc::MeetingstoneSetQueue>();
                        packet->areaId = 0;
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_4_2
                        packet->idempotencyToken = 0; // TODO: Must forward this
#else
                        packet->status = MEETINGSTONE_STATUS_NONE;
#endif
                        grp->BroadcastPacket(std::move(packet), true);
                    }
                }

                grp->SetLFGAreaId(0);
            }
        });

        m_queuedGroups.erase(iter);
    }
}

void LFGQueue::RestoreOfflinePlayer(ObjectGuid playerGuid)
{
    auto itr = m_offlinePlayers.find(playerGuid);

    if (itr != m_offlinePlayers.end())
    {
        uint32 const areaId = itr->second.areaId;
        m_queuedPlayers[playerGuid] = itr->second;
        m_offlinePlayers.erase(itr);
        sWorld.GetMessager().AddMessage([playerGuid, areaId](World* world)
        {
            if (Player* player = sObjectMgr.GetPlayer(playerGuid))
                player->GetSession()->SendMeetingstoneSetqueue(areaId, MEETINGSTONE_STATUS_JOINED_QUEUE);
        });
    }
    else
    {
        sWorld.GetMessager().AddMessage([playerGuid](World* world)
        {
            if (Player* player = sObjectMgr.GetPlayer(playerGuid))
                player->GetSession()->SendMeetingstoneSetqueue(0, MEETINGSTONE_STATUS_NONE);
        });
    }
}
