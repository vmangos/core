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

#ifndef MANGOSSERVER_GROUP_H
#define MANGOSSERVER_GROUP_H

#include "Common.h"
#include "SharedDefines.h"
#include "ObjectGuid.h"
#include "GroupReference.h"
#include "GroupRefManager.h"
#include "BattleGroundDefines.h"
#include "LootMgr.h"
#include "LFGMgr.h"
#include "DBCEnums.h"

#include <map>
#include <vector>
#include <memory>

class WorldSession;
class Map;
class BattleGround;
class DungeonPersistentState;
class Field;
class Creature;
class Unit;
class ServerPacket;
struct LFGGroupQueueInfo;

#define MAX_GROUP_SIZE 5
#define MAX_RAID_SIZE 40
#define MAX_RAID_SUBGROUPS (MAX_RAID_SIZE / MAX_GROUP_SIZE)

enum RaidTargetIcon : uint8
{
    RAID_TARGET_ICON_STAR     = 0,
    RAID_TARGET_ICON_CIRCLE   = 1,
    RAID_TARGET_ICON_DIAMOND  = 2,
    RAID_TARGET_ICON_TRIANGLE = 3,
    RAID_TARGET_ICON_MOON     = 4,
    RAID_TARGET_ICON_SQUARE   = 5,
    RAID_TARGET_ICON_CROSS    = 6,
    RAID_TARGET_ICON_SKULL    = 7
};

#define TARGET_ICON_COUNT 8

enum LootMethod
{
    FREE_FOR_ALL      = 0,
    ROUND_ROBIN       = 1,
    MASTER_LOOT       = 2,
    GROUP_LOOT        = 3,
    NEED_BEFORE_GREED = 4
};

enum RemoveMethod
{
    GROUP_LEAVE = 0,
    GROUP_KICK = 1
};

enum InviteMethod
{
    GROUP_JOIN = 0,
    GROUP_LFG = 1
};

enum RollVote
{
    ROLL_PASS              = 0,
    ROLL_NEED              = 1,
    ROLL_GREED             = 2,

    // other not send by client
    MAX_ROLL_FROM_CLIENT   = 3,

    ROLL_NOT_EMITED_YET    = 3,                             // send to client
    ROLL_NOT_VALID         = 4                              // not send to client
};

enum GroupMemberStatus
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
    MEMBER_STATUS_ONLINE    = 0x0001,                       // Lua_UnitIsConnected
    MEMBER_STATUS_PVP       = 0x0002,                       // Lua_UnitIsPVP
    MEMBER_STATUS_DEAD      = 0x0004,                       // Lua_UnitIsDead
    MEMBER_STATUS_GHOST     = 0x0008,                       // Lua_UnitIsGhost
    MEMBER_STATUS_PVP_FFA   = 0x0010,                       // Lua_UnitIsPVPFreeForAll
    MEMBER_STATUS_OFFLINE   = 0x0020,                       // used in calls from Lua_GetPlayerMapPosition/Lua_GetBattlefieldFlagPosition, while set they ignore the sent position
    MEMBER_STATUS_AFK       = 0x0040,                       // Lua_UnitIsAFK
    MEMBER_STATUS_DND       = 0x0080,                       // Lua_UnitIsDND
#else
    MEMBER_STATUS_ONLINE    = 0x0001,                       // Lua_UnitIsConnected
    MEMBER_STATUS_GHOST     = 0x0004,                       // Lua_UnitIsGhost
    MEMBER_STATUS_PVP       = 0x0008,                       // Lua_UnitIsPVP
    MEMBER_STATUS_DEAD      = 0x0010,                       // Lua_GetRaidRosterInfo
#endif
};

GroupMemberStatus GetGroupMemberStatus(Player const* member);

enum GroupType
{
    GROUPTYPE_NORMAL = 0,
    GROUPTYPE_RAID   = 1
};

enum GroupUpdateFlags
{
    GROUP_UPDATE_FLAG_NONE              = 0x00000000,       // nothing
    GROUP_UPDATE_FLAG_STATUS            = 0x00000001,       // 0 : uint8, flags
    GROUP_UPDATE_FLAG_CUR_HP            = 0x00000002,       // 1 : uint16
    GROUP_UPDATE_FLAG_MAX_HP            = 0x00000004,       // 2 : uint16
    GROUP_UPDATE_FLAG_POWER_TYPE        = 0x00000008,       // 3 : uint8
    GROUP_UPDATE_FLAG_CUR_POWER         = 0x00000010,       // 4 : uint16
    GROUP_UPDATE_FLAG_MAX_POWER         = 0x00000020,       // 5 : uint16
    GROUP_UPDATE_FLAG_LEVEL             = 0x00000040,       // 6 : uint16
    GROUP_UPDATE_FLAG_ZONE              = 0x00000080,       // 7 : uint16 area id
    GROUP_UPDATE_FLAG_POSITION          = 0x00000100,       // 8 : int16, int16
    GROUP_UPDATE_FLAG_AURAS             = 0x00000200,       // 9 : uint32 mask, for each bit set uint16 spellid
    GROUP_UPDATE_FLAG_AURAS_NEGATIVE    = 0x00000400,       // 10: uint16 mask, for each bit set uint16 spellid
    GROUP_UPDATE_FLAG_PET_GUID          = 0x00000800,       // 11: uint64 pet guid
    GROUP_UPDATE_FLAG_PET_NAME          = 0x00001000,       // 12: pet name, NULL terminated string
    GROUP_UPDATE_FLAG_PET_MODEL_ID      = 0x00002000,       // 13: uint16, model id
    GROUP_UPDATE_FLAG_PET_CUR_HP        = 0x00004000,       // 14: uint16 pet cur health
    GROUP_UPDATE_FLAG_PET_MAX_HP        = 0x00008000,       // 15: uint16 pet max health
    GROUP_UPDATE_FLAG_PET_POWER_TYPE    = 0x00010000,       // 16: uint8 pet power type
    GROUP_UPDATE_FLAG_PET_CUR_POWER     = 0x00020000,       // 17: uint16 pet cur power
    GROUP_UPDATE_FLAG_PET_MAX_POWER     = 0x00040000,       // 18: uint16 pet max power
    GROUP_UPDATE_FLAG_PET_AURAS         = 0x00080000,       // 19: uint32 mask, for each bit set uint16 spellid, pet auras...
    GROUP_UPDATE_FLAG_PET_AURAS_NEGATIVE= 0x00100000,       // 20: uint16 mask, for each bit set uint16 spellid
    GROUP_UPDATE_FLAG_OFFLINE           = 0x80000000,       // 31: no data, the client sets MEMBER_STATUS_OFFLINE while it is set and clears it otherwise

    GROUP_UPDATE_PET                    = 0x001FF800,       // all pet flags
    GROUP_UPDATE_FULL                   = 0x001FFFFF,       // all known flags
};

class Roll : public LootValidatorRef
{
    public:
        Roll(ObjectGuid _lootedTragetGuid, LootItem const& li)
            : lootedTargetGUID(_lootedTragetGuid), itemid(li.itemid), itemRandomPropId(li.randomPropertyId),
            totalPlayersRolling(0), totalNeed(0), totalGreed(0), totalPass(0), itemSlot(0) {}
        ~Roll() override { }
        void setLoot(Loot* pLoot) { link(pLoot, this); }
        Loot* getLoot() { return getTarget(); }
        void targetObjectBuildLink() override;

        ObjectGuid lootedTargetGUID;
        uint32 itemid;
        int32  itemRandomPropId;
        typedef std::unordered_map<ObjectGuid, RollVote> PlayerVote;
        PlayerVote playerVote;                              //vote position correspond with player position (in group)
        uint8 totalPlayersRolling;
        uint8 totalNeed;
        uint8 totalGreed;
        uint8 totalPass;
        uint8 itemSlot;
};

struct InstanceGroupBind
{
    DungeonPersistentState* state;
    bool perm;
    /* permanent InstanceGroupBinds exist iff the leader has a permanent
       PlayerInstanceBind for the same instance. */
    InstanceGroupBind() : state(nullptr), perm(false) {}
};

/** request member stats checken **/
/** todo: uninvite people that not accepted invite **/
class Group
{
    public:
        struct MemberSlot
        {
            ObjectGuid  guid;
            std::string name;
            uint8       group;
            bool        assistant;
        };
        typedef std::list<MemberSlot> MemberSlotList;
        typedef MemberSlotList::const_iterator member_citerator;

        typedef std::unordered_map< uint32 /*mapId*/, InstanceGroupBind> BoundInstancesMap;
    protected:
        typedef MemberSlotList::iterator member_witerator;
        typedef std::set<Player*> InvitesList;

        typedef std::vector<Roll*> Rolls;

    public:
        Group();
        ~Group();

        // group manipulation methods
        bool   Create(ObjectGuid guid, char const*  name);
        bool   LoadGroupFromDB(Field* fields);
        bool   LoadMemberFromDB(uint32 guidLow, uint8 subgroup, bool assistant);
        bool   AddInvite(Player* player);
        uint32 RemoveInvite(Player* player);
        void   RemoveAllInvites();
        bool   AddLeaderInvite(Player* player);
        bool   AddMember(ObjectGuid guid, char const* name, uint8 joinMethod = GROUP_JOIN);
        uint32 RemoveMember(ObjectGuid guid, uint8 removeMethod); // method: 0=just remove, 1=kick
        void   ChangeLeader(ObjectGuid guid);
        void   SetLootMethod(LootMethod method) { m_lootMethod = method; }
        void   SetLooterGuid(ObjectGuid guid) { m_looterGuid = guid; }
        void   UpdateLooterGuid(WorldObject* pLootedObject, bool ifneed = false);
        void   SetLootThreshold(ItemQualities threshold) { m_lootThreshold = threshold; }
        void   Disband(bool hideDestroy = false, ObjectGuid initiator = ObjectGuid());

        // properties accessories
        uint32 GetId() const { return m_Id; }
        bool IsFull() const { return (m_groupType==GROUPTYPE_NORMAL) ? (m_memberSlots.size()>=MAX_GROUP_SIZE) : (m_memberSlots.size()>=MAX_RAID_SIZE); }
        bool isRaidGroup() const { return m_groupType==GROUPTYPE_RAID; }
        bool isBGGroup()   const { return m_bgGroup != nullptr; }
        bool IsCreated()   const { return GetMembersCount() > 0; }
        ObjectGuid GetLeaderGuid() const { return m_leaderGuid; }
        char const*  GetLeaderName() const { return m_leaderName.c_str(); }
        LootMethod    GetLootMethod() const { return m_lootMethod; }
        ObjectGuid GetLooterGuid() const { return m_looterGuid; }
        ItemQualities GetLootThreshold() const { return m_lootThreshold; }

        // member manipulation methods
        bool IsMember(ObjectGuid guid) const { return _getMemberCSlot(guid) != m_memberSlots.end(); }
        bool IsLeader(ObjectGuid guid) const { return GetLeaderGuid() == guid; }
        ObjectGuid GetMemberGuid(std::string const& name)
        {
            for(const auto & itr : m_memberSlots)
                if (itr.name == name)
                    return itr.guid;

            return ObjectGuid();
        }
        bool IsAssistant(ObjectGuid guid) const
        {
            member_citerator mslot = _getMemberCSlot(guid);
            if (mslot==m_memberSlots.end())
                return false;

            return mslot->assistant;
        }
        Player* GetInvited(ObjectGuid guid) const;
        Player* GetInvited(std::string const& name) const;

        bool HasFreeSlotSubGroup(uint8 subgroup) const
        {
            return (m_subGroupsCounts && m_subGroupsCounts[subgroup] < MAX_GROUP_SIZE);
        }

        bool SameSubGroup(Player const* member1, Player const* member2) const;

        MemberSlotList const& GetMemberSlots() const { return m_memberSlots; }
        GroupReference* GetFirstMember() { return m_memberMgr.getFirst(); }
        uint32 GetMembersCount() const { return m_memberSlots.size(); }
        uint32 GetMembersMinCount() const { return (isBGGroup() ? 1 : 2); }
        void GetDataForXPAtKill(Unit const* victim, uint32& count,uint32& sum_level, Player* & member_with_max_level, Unit* & not_gray_member_with_max_level, Player* additional = nullptr);
        uint8 GetMemberGroup(ObjectGuid guid) const
        {
            member_citerator mslot = _getMemberCSlot(guid);
            if (mslot == m_memberSlots.end())
                return MAX_RAID_SUBGROUPS + 1;

            return mslot->group;
        }

        // some additional raid methods
        void ConvertToRaid();

        void SetBattlegroundGroup(BattleGround *bg) { m_bgGroup = bg; }
        uint32 CanJoinBattleGroundQueue(BattleGroundTypeId bgTypeId, BattleGroundQueueTypeId bgQueueTypeId, uint32 MinPlayerCount, uint32 MaxPlayerCount, Player* Leader, std::vector<uint32>* excludedMembers = nullptr);

        void ChangeMembersGroup(ObjectGuid guid, uint8 group);
        void ChangeMembersGroup(Player* player, uint8 group);

        void SwapMembersGroup(ObjectGuid guid, ObjectGuid swapGuid);
        void SwapMembersGroup(Player* player, Player* swapPlayer);

        ObjectGuid GetMainTankGuid() const { return m_mainTankGuid; }
        ObjectGuid GetMainAssistantGuid() const { return m_mainAssistantGuid; }

        void SetAssistant(ObjectGuid guid, bool state)
        {
            if (!isRaidGroup())
                return;
            if (_setAssistantFlag(guid, state))
                SendUpdate();
        }
        void SetMainTank(ObjectGuid guid)
        {
            if (!isRaidGroup())
                return;

            if (_setMainTank(guid))
                SendUpdate();
        }
        void SetMainAssistant(ObjectGuid guid)
        {
            if (!isRaidGroup())
                return;

            if (_setMainAssistant(guid))
                SendUpdate();
        }

        ObjectGuid GetTargetWithIcon(RaidTargetIcon id) const { return m_targetIcons[id]; }
        void SetTargetIcon(uint8 id, ObjectGuid targetGuid);
        void ClearTargetIcon(ObjectGuid targetGuid);
        bool InCombatToInstance(uint32 instanceId);
        void ResetInstances(InstanceResetMethod method, Player* SendMsgTo);

        std::unique_ptr<ServerPacket> BuildTargetIconList();
        std::unique_ptr<ServerPacket> BuildUpdate(member_citerator self);
        void SendTargetIconList(WorldSession* session);
        void SendUpdate();
        void UpdatePlayerOutOfRange(Player* pPlayer);
        void UpdatePlayerOnlineStatus(Player* player, bool online = true);
        void UpdateOfflineLeader(time_t time, uint32 delay);
        void BroadcastGroupUpdate();
        /// ignore: GUID of the player that will not receive the packet
        void BroadcastPacket(std::unique_ptr<ServerPacket> packet, bool ignorePlayersInBGRaid, int raidSubGroup=-1, ObjectGuid ignore = ObjectGuid());
        void BroadcastPacket(WorldPacket* packet, bool ignorePlayersInBGRaid, int raidSubGroup=-1, ObjectGuid ignore = ObjectGuid());
        void BroadcastReadyCheck(WorldPacket* packet);
        void OfflineReadyCheck();

        void RewardGroupAtKill(Unit* pVictim, Player* pPlayerTap);

        /*********************************************************/
        /***                   LFG SYSTEM                      ***/
        /*********************************************************/

        void SetLFGAreaId(uint32 areaId, ObjectGuid meetingStoneGuid = ObjectGuid()) { m_LFGAreaId = areaId; m_LFGMeetingStoneGuid = meetingStoneGuid; }
        uint32 GetLFGAreaId()            { return m_LFGAreaId;   }
        ObjectGuid GetLFGMeetingStoneGuid() const { return m_LFGMeetingStoneGuid; }
        bool IsInLFG()                   { return (m_LFGAreaId > 0) ? true : false; }

        void CalculateLFGRoles(LFGGroupQueueInfo& data);
        bool FillPremadeLFG(ObjectGuid const& plrGuid, Classes playerClass, LfgRoles requiredRole, uint32& InitRoles, uint32& DpsCount, std::vector<ObjectGuid>& processed);

        /*********************************************************/
        /***                   LOOT SYSTEM                     ***/
        /*********************************************************/

        static void SendLooter(Creature* creature, Player* pLooter);
        static void SendLootStartRoll(uint32 CountDown, Roll const& r);
        void SendLootStartRollsForPlayer(Player* player); // send every active rolls
        static void SendLootRoll(ObjectGuid const& targetGuid, uint8 rollNumber, uint8 rollType, Roll const& r);
        static void SendLootRollWon(ObjectGuid const& targetGuid, uint8 rollNumber, RollVote rollType, Roll const& r);
        static void SendLootAllPassed(Roll const& r);
        void GroupLoot(Creature* creature, Loot* loot);
        void NeedBeforeGreed(Creature* creature, Loot* loot);
        void MasterLoot(Creature* creature, Loot* loot, Player* player);
        bool CountRollVote(Player* player, ObjectGuid const& lootedTarget, uint32 itemSlot, RollVote vote);
        void StartLootRoll(Creature* lootTarget, LootMethod method, Loot* loot, uint8 itemSlot);
        void EndRoll(Loot* loot);

        void LinkMember(GroupReference* pRef) { m_memberMgr.insertFirst(pRef); }
        void DelinkMember(GroupReference* /*pRef*/) { }

        InstanceGroupBind* BindToInstance(DungeonPersistentState* save, bool permanent, bool load = false);
        void UnbindInstance(uint32 mapid, bool unload = false);
        InstanceGroupBind* GetBoundInstance(uint32 mapid);
        BoundInstancesMap& GetBoundInstances() { return m_boundInstances; }

        Team GetTeam() const { return m_groupTeam; }
    protected:
        bool _addMember(ObjectGuid guid, char const* name, bool isAssistant = false);
        bool _addMember(ObjectGuid guid, char const* name, bool isAssistant, uint8 group);
        bool _removeMember(ObjectGuid guid);                // returns true if leader has changed
        void _chooseLeader(bool offline = false);
        void _setLeader(ObjectGuid guid);
        void _updateLeaderFlag(bool const remove = false);

        void _removeRolls(ObjectGuid guid);

        bool _setMembersGroup(ObjectGuid guid, uint8 group);
        bool _swapMembersGroup(ObjectGuid guid, ObjectGuid swapGuid);
        bool _setAssistantFlag(ObjectGuid guid, bool const& state);
        bool _setMainTank(ObjectGuid guid);
        bool _setMainAssistant(ObjectGuid guid);

        static void _homebindIfInstance(Player* player);

        void _initRaidSubGroupsCounter()
        {
            // Sub group counters initialization
            if (!m_subGroupsCounts)
                m_subGroupsCounts = new uint8[MAX_RAID_SUBGROUPS];

            memset((void*)m_subGroupsCounts, 0, MAX_RAID_SUBGROUPS*sizeof(uint8));

            for (const auto& itr : m_memberSlots)
                ++m_subGroupsCounts[itr.group];
        }

        member_citerator _getMemberCSlot(ObjectGuid guid) const
        {
            for(member_citerator itr = m_memberSlots.begin(); itr != m_memberSlots.end(); ++itr)
                if (itr->guid == guid)
                    return itr;

            return m_memberSlots.end();
        }

        member_witerator _getMemberWSlot(ObjectGuid guid)
        {
            for(member_witerator itr = m_memberSlots.begin(); itr != m_memberSlots.end(); ++itr)
                if (itr->guid == guid)
                    return itr;

            return m_memberSlots.end();
        }

        void SubGroupCounterIncrease(uint8 subgroup)
        {
            if (m_subGroupsCounts)
                ++m_subGroupsCounts[subgroup];
        }

        void SubGroupCounterDecrease(uint8 subgroup)
        {
            if (m_subGroupsCounts)
                --m_subGroupsCounts[subgroup];
        }

        void CountSingleLooterRoll(Roll* roll);
        void CountTheRoll(Rolls::iterator& roll);           // iterator update to next, in CountRollVote if true
        bool CountRollVote(ObjectGuid const& playerGUID, Rolls::iterator& roll, RollVote vote);

        uint32              m_Id;                           // 0 for not created or BG groups
        MemberSlotList      m_memberSlots;
        GroupRefManager     m_memberMgr;
        InvitesList         m_invitees;
        ObjectGuid          m_leaderGuid;
        std::string         m_leaderName;
        time_t              m_leaderLastOnline;
        ObjectGuid          m_mainTankGuid;
        ObjectGuid          m_mainAssistantGuid;
        GroupType           m_groupType;
        BattleGround*       m_bgGroup;
        ObjectGuid          m_targetIcons[TARGET_ICON_COUNT];
        LootMethod          m_lootMethod;
        ItemQualities       m_lootThreshold;
        ObjectGuid          m_looterGuid;
        Rolls               RollId;
        BoundInstancesMap   m_boundInstances;
        uint8*              m_subGroupsCounts;
        Team                m_groupTeam; // ALLIANCE / HORDE / TEAM_NONE / TEAM_CROSSFACTION
        uint32              m_LFGAreaId;
        ObjectGuid          m_LFGMeetingStoneGuid;
};
#endif
