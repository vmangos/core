#include "GroupPackets.h"
#include "Group/Group.h"
#include "SpellAuraDefines.h"

void WorldPackets::Group::GroupInvite::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> memberName;
}

void WorldPackets::Group::GroupUninvite::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> memberName;
}

void WorldPackets::Group::GroupUninviteGuid::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
void WorldPackets::Group::RequestPartyMemberStats::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
}
#endif

void WorldPackets::Group::LootMethod::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> lootMethod;
    recv_data >> lootMaster;
    recv_data >> lootThreshold;
}

void WorldPackets::Group::MinimapPing::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> x;
    recv_data >> y;
}

void WorldPackets::Group::RandomRoll::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> minimum;
    recv_data >> maximum;
}

void WorldPackets::Group::GroupChangeSubGroup::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> name;
    recv_data >> groupNr;
}

void WorldPackets::Group::GroupSwapSubGroup::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> name;
    recv_data >> nameSwapWith;
}

void WorldPackets::Group::GroupSetLeader::ReadFromWorldPacket(WorldPacket& recv_data)
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    recv_data >> guid;
#else
    recv_data >> name;
#endif
}

void WorldPackets::Group::GroupAssistantLeader::ReadFromWorldPacket(WorldPacket& recv_data)
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    recv_data >> guid;
#else
    recv_data >> name;
#endif
    recv_data >> flag;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
void WorldPackets::Group::RaidTargetUpdate::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> iconId;
    if (iconId != 0xFF) // target icon update (not a request)
        recv_data >> guid;
}

void WorldPackets::Group::RaidReadyCheckFromClient::ReadFromWorldPacket(WorldPacket& recv_data)
{
    if (!recv_data.empty())
    {
        uint8 s;
        recv_data >> s;
        state = s;
    }
}

size_t WorldPackets::Group::RaidReadyCheckFromServer_Request::EstimateFinalSize() const
{
    return 0;
}

void WorldPackets::Group::RaidReadyCheckFromServer_Request::AppendBodyTo(ByteBuffer& /*buffer*/) const
{
}

#endif

size_t WorldPackets::Group::PartyCommandResult::EstimateFinalSize() const
{
    return sizeof(operation) +
           memberName.size() + sizeof(char) + /*null terminator*/
           sizeof(result);
}

void WorldPackets::Group::PartyCommandResult::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << operation;
    buffer << memberName;
    buffer << result;
}

size_t WorldPackets::Group::GroupInviteNotification::EstimateFinalSize() const
{
    return inviterName.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Group::GroupInviteNotification::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << inviterName;
}

size_t WorldPackets::Group::GroupDeclineNotification::EstimateFinalSize() const
{
    return playerName.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Group::GroupDeclineNotification::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << playerName;
}

size_t WorldPackets::Group::GroupUninviteNotification::EstimateFinalSize() const
{
    return 0;
}

void WorldPackets::Group::GroupUninviteNotification::AppendBodyTo(ByteBuffer& /*buffer*/) const
{
}

size_t WorldPackets::Group::GroupDestroyed::EstimateFinalSize() const
{
    return 0;
}

void WorldPackets::Group::GroupDestroyed::AppendBodyTo(ByteBuffer& /*buffer*/) const
{
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
size_t WorldPackets::Group::RaidReadyCheckFromServer_Response::EstimateFinalSize() const
{
    return sizeof(senderGuid) +
           sizeof(state);
}

void WorldPackets::Group::RaidReadyCheckFromServer_Response::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << senderGuid;
    buffer << state;
}

size_t WorldPackets::Group::RaidTargetUpdateDelta::EstimateFinalSize() const
{
    return sizeof(uint8) + /*delta update*/
           sizeof(iconId) +
           sizeof(targetGuid);
}

void WorldPackets::Group::RaidTargetUpdateDelta::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << uint8(0); // 0 = delta update
    buffer << iconId;
    buffer << targetGuid;
}

size_t WorldPackets::Group::RaidTargetUpdateAll::EstimateFinalSize() const
{
    return sizeof(uint8) + /*full icon list*/
           icons.size() * (sizeof(IconEntry::iconId) +
                           sizeof(IconEntry::targetGuid));
}

void WorldPackets::Group::RaidTargetUpdateAll::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << uint8(1); // 1 - full icon list, 0 - delta update
    for (auto const& icon : icons)
    {
        buffer << icon.iconId;
        buffer << icon.targetGuid;
    }
}
#endif

size_t WorldPackets::Group::GroupSetLeaderNotification::EstimateFinalSize() const
{
    return leaderName.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Group::GroupSetLeaderNotification::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << leaderName;
}

size_t WorldPackets::Group::GroupList::EstimateFinalSize() const
{
    size_t size = sizeof(groupType) +
                  sizeof(ownGroupAndAssistantFlag) +
                  sizeof(uint32) + /*members count*/
                  members.size() * (sizeof(char) + /*name null terminator*/
                                    sizeof(Member::guid) +
                                    sizeof(Member::onlineStatus) +
                                    sizeof(Member::groupAndAssistantFlag)) +
                  sizeof(leaderGuid);

    for (auto const& member : members)
        size += member.name.size();

    if (!members.empty())
        size += sizeof(lootMethod) +
                sizeof(looterGuid) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
                sizeof(dungeonDifficulty) +
#endif
                sizeof(lootThreshold);

    return size;
}

void WorldPackets::Group::GroupList::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << groupType;
    buffer << ownGroupAndAssistantFlag;

    buffer << uint32(members.size());
    for (auto const& member : members)
    {
        buffer << member.name;
        buffer << member.guid;
        buffer << member.onlineStatus;
        buffer << member.groupAndAssistantFlag;
    }

    buffer << leaderGuid;
    if (!members.empty())
    {
        buffer << lootMethod;
        buffer << looterGuid;              // master looter guid (MASTER_LOOT) or 0
        buffer << lootThreshold;

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
        buffer << dungeonDifficulty;
#endif
    }
}

size_t WorldPackets::Group::LootMasterList::EstimateFinalSize() const
{
    return sizeof(uint8) + /*eligible looters count*/
           eligibleLooters.size() * sizeof(ObjectGuid);
}

void WorldPackets::Group::LootMasterList::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << uint8(eligibleLooters.size());
    for (auto const& guid : eligibleLooters)
        buffer << guid;
}

size_t WorldPackets::Group::RandomRollResult::EstimateFinalSize() const
{
    return sizeof(minimum) +
           sizeof(maximum) +
           sizeof(result) +
           sizeof(playerGuid);
}

void WorldPackets::Group::RandomRollResult::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << minimum;
    buffer << maximum;
    buffer << result;
    buffer << playerGuid;
}

size_t WorldPackets::Group::MinimapPingNotification::EstimateFinalSize() const
{
    return sizeof(senderGuid) +
           sizeof(x) +
           sizeof(y);
}

void WorldPackets::Group::MinimapPingNotification::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << senderGuid;
    buffer << x;
    buffer << y;
}

static void WritePositiveAuras(ByteBuffer& buffer, std::vector<WorldPackets::Group::PartyMemberAura> const& auras)
{
    uint32 mask = 0;
    for (auto const& aura : auras)
        mask |= uint32(1) << aura.slot;

    buffer << mask;
    for (auto const& aura : auras)
        buffer << aura.spellId;
}

static void WriteNegativeAuras(ByteBuffer& buffer, std::vector<WorldPackets::Group::PartyMemberAura> const& auras)
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    uint16 mask = 0;
#else
    uint8 mask = 0;
#endif
    for (auto const& aura : auras)
        mask |= 1 << (aura.slot - MAX_POSITIVE_AURAS);

    buffer << mask;
    for (auto const& aura : auras)
        buffer << aura.spellId;
}

size_t WorldPackets::Group::PartyMemberStats::EstimateFinalSize() const
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
    // Only an estimate, not all fields are always sent.
    return sizeof(uint8) + sizeof(playerGuid) + /*packed*/
           sizeof(updateMask) +
           sizeof(status) +
           sizeof(currentHealth) +
           sizeof(maxHealth) +
           sizeof(powerType) +
           sizeof(currentPower) +
           sizeof(maxPower) +
           sizeof(level) +
           sizeof(areaId) +
           sizeof(x) +
           sizeof(y) +
           sizeof(petGuid) +
           sizeof(petDisplayId) +
           sizeof(petCurrentHealth) +
           sizeof(petMaxHealth) +
           sizeof(petPowerType) +
           sizeof(petCurrentPower) +
           sizeof(petMaxPower) +
           petName.size() + sizeof(char) + /*null terminator*/
           (sizeof(uint32) + sizeof(uint16)) * 2 + /*aura masks*/
           (positiveAuras.size() + negativeAuras.size() + petPositiveAuras.size() + petNegativeAuras.size()) * sizeof(uint16);
#else
    return sizeof(playerGuid) +
           sizeof(currentHealth) +
           sizeof(maxHealth) +
           sizeof(powerType) +
           sizeof(currentPower) +
           sizeof(maxPower) +
           sizeof(level) +
           sizeof(areaId) +
           sizeof(mapId) +
           sizeof(x) +
           sizeof(y) +
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_2_4
           sizeof(z) +
#endif
           sizeof(status);
#endif
}

void WorldPackets::Group::PartyMemberStats::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << playerGuid.WriteAsPackedClientBuildAware();
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
    buffer << updateMask;

    if (updateMask & GROUP_UPDATE_FLAG_STATUS)
        buffer << status;

    if (updateMask & GROUP_UPDATE_FLAG_CUR_HP)
        buffer << currentHealth;

    if (updateMask & GROUP_UPDATE_FLAG_MAX_HP)
        buffer << maxHealth;

    if (updateMask & GROUP_UPDATE_FLAG_POWER_TYPE)
        buffer << powerType;

    if (updateMask & GROUP_UPDATE_FLAG_CUR_POWER)
        buffer << currentPower;

    if (updateMask & GROUP_UPDATE_FLAG_MAX_POWER)
        buffer << maxPower;

    if (updateMask & GROUP_UPDATE_FLAG_LEVEL)
        buffer << level;

    if (updateMask & GROUP_UPDATE_FLAG_ZONE)
        buffer << areaId;

    if (updateMask & GROUP_UPDATE_FLAG_POSITION)
    {
        buffer << x;
        buffer << y;
    }

    if (updateMask & GROUP_UPDATE_FLAG_AURAS)
        WritePositiveAuras(buffer, positiveAuras);

    if (updateMask & GROUP_UPDATE_FLAG_AURAS_NEGATIVE)
        WriteNegativeAuras(buffer, negativeAuras);

    if (updateMask & GROUP_UPDATE_FLAG_PET_GUID)
        buffer << petGuid;

    if (updateMask & GROUP_UPDATE_FLAG_PET_NAME)
        buffer << petName;

    if (updateMask & GROUP_UPDATE_FLAG_PET_MODEL_ID)
        buffer << petDisplayId;

    if (updateMask & GROUP_UPDATE_FLAG_PET_CUR_HP)
        buffer << petCurrentHealth;

    if (updateMask & GROUP_UPDATE_FLAG_PET_MAX_HP)
        buffer << petMaxHealth;

    if (updateMask & GROUP_UPDATE_FLAG_PET_POWER_TYPE)
        buffer << petPowerType;

    if (updateMask & GROUP_UPDATE_FLAG_PET_CUR_POWER)
        buffer << petCurrentPower;

    if (updateMask & GROUP_UPDATE_FLAG_PET_MAX_POWER)
        buffer << petMaxPower;

    if (updateMask & GROUP_UPDATE_FLAG_PET_AURAS)
        WritePositiveAuras(buffer, petPositiveAuras);

    if (updateMask & GROUP_UPDATE_FLAG_PET_AURAS_NEGATIVE)
        WriteNegativeAuras(buffer, petNegativeAuras);
#else
    buffer << currentHealth;
    buffer << maxHealth;
    buffer << powerType;
    buffer << currentPower;
    buffer << maxPower;
    buffer << level;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_2_4
    buffer << areaId;
    buffer << mapId;
    buffer << x;
    buffer << y;
#else
    buffer << mapId;
    buffer << areaId;
    buffer << x;
    buffer << y;
    buffer << z;
#endif
    buffer << status;
#endif
}

#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_4_2
size_t WorldPackets::Group::RaidMemberStats::EstimateFinalSize() const
{
    return sizeof(playerGuid) +
           sizeof(level) +
           sizeof(areaId) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_2_4
           sizeof(mapId) +
           sizeof(x) +
           sizeof(y) +
#endif
           sizeof(status);
}

void WorldPackets::Group::RaidMemberStats::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << playerGuid;
    buffer << level;
    buffer << areaId;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_2_4
    buffer << mapId;
    buffer << x;
    buffer << y;
#endif
    buffer << status;
}
#endif

size_t WorldPackets::Group::GroupCancel::EstimateFinalSize() const
{
    return playerName.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Group::GroupCancel::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << playerName;
}
