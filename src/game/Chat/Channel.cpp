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

#include "Channel.h"
#include "ObjectMgr.h"
#include "World.h"
#include "SocialMgr.h"
#include "MasterPlayer.h"
#include "Chat.h"

Channel::Channel(std::string const& name)
    : m_area_dependant(true), m_announce(true), m_moderate(false), m_levelRestricted(true),
      m_name(name), m_flags(0), m_securityLevel(0), m_channelId(0)
{
    // set special flags if built-in channel
    ChatChannelsEntry const* ch = GetChannelEntryFor(name);
    if (ch)                                                 // it's built-in channel
    {
        m_channelId = ch->ChannelID;                        // only built-in channel have channel id != 0
        m_announce = false;                                 // no join/leave announces

        m_flags |= CHANNEL_FLAG_GENERAL;                    // for all built-in channels

        if (ch->flags & CHANNEL_DBC_FLAG_TRADE)             // for trade channel
            m_flags |= CHANNEL_FLAG_TRADE;

        if (ch->flags & CHANNEL_DBC_FLAG_ZONE_DEP)          // Determine if handled in Master or Node
            m_area_dependant = true;

        if (ch->flags & CHANNEL_DBC_FLAG_CITY_ONLY2)        // for city only channels
            m_flags |= CHANNEL_FLAG_CITY;

        if (ch->flags & CHANNEL_DBC_FLAG_LFG)               // for LFG channel
            m_flags |= CHANNEL_FLAG_LFG;
        else                                                // for all other channels
            m_flags |= CHANNEL_FLAG_NOT_LFG;
    }
    else                                                    // it's custom channel
    {
        if (!normalizePlayerName(m_name, 128)) // Capitalizes the first letter
        {
            m_name = "INVALIDCHANNEL";
            m_announce = false;
        }

        if (m_name == "World")
        {
            m_flags |= CHANNEL_FLAG_GENERAL;
            m_announce = false;
        }
        else if (m_name == "China" || m_name == "\xE4\xB8\xAD\xE5\x9B\xBD") // The hex-sequence is the utf8 version of "China" in Mandarin
        {
            m_flags |= CHANNEL_FLAG_CUSTOM;
            m_announce = false;
        }
        else
        {
            m_flags |= CHANNEL_FLAG_CUSTOM;
            m_levelRestricted = false;
        }
    }
}

void Channel::Join(ObjectGuid guid, char const* password)
{
    if (IsOn(guid))
    {
        if (!IsConstant())                                  // non send error message for built-in channels
        {
            SendToOne(MakePlayerAlreadyMember(guid), guid);
        }
        return;
    }

    if (IsBanned(guid))
    {
        SendToOne(MakeBanned(), guid);
        return;
    }

    if (m_password.length() > 0 && strcmp(password, m_password.c_str()) != 0)
    {
        SendToOne(MakeWrongPassword(), guid);
        return;
    }

    PlayerPointer pPlayer = GetPlayer(guid);

    if (m_securityLevel && (!pPlayer.get() || pPlayer->GetSession()->GetSecurity() < m_securityLevel))
    {
        SendToOne(MakeWrongPassword(), guid);
        return;
    }

    if (pPlayer && pPlayer->ToPlayer())
    {
        if (pPlayer->GetGuildId() && (GetFlags() == 0x38))
            return;

        pPlayer->ToPlayer()->JoinedChannel(this);
    }

    if (m_announce && (!pPlayer.get() || pPlayer->GetSession()->GetSecurity() < SEC_GAMEMASTER || !sWorld.getConfig(CONFIG_BOOL_SILENTLY_GM_JOIN_TO_CHANNEL)))
    {
        SendToAll(MakeJoined(guid));
    }

    PlayerInfo& pinfo = m_players[guid];
    pinfo.player = guid;
    pinfo.flags = MEMBER_FLAG_NONE;

    SendToOne(MakeYouJoined(), guid);

    JoinNotify(guid);

    // if no owner first logged will become
    if (HasFlag(CHANNEL_FLAG_CUSTOM) && !IsConstant() && !m_ownerGuid)
    {
        SetOwner(guid, (m_players.size() > 1));
        m_players[guid].SetModerator(true);
    }
}

void Channel::Leave(ObjectGuid guid, bool send)
{
    if (!IsOn(guid))
    {
        if (send)
        {
            SendToOne(MakeNotMember(), guid);
        }
        return;
    }

    PlayerPointer pPlayer = GetPlayer(guid);

    // leave channel
    if (send)
    {
        SendToOne(MakeYouLeft(), guid);
        pPlayer->LeftChannel(this);
    }

    bool changeowner = m_players[guid].IsOwner();

    m_players.erase(guid);
    if (m_announce && (!pPlayer.get() || pPlayer->GetSession()->GetSecurity() < SEC_GAMEMASTER || !sWorld.getConfig(CONFIG_BOOL_SILENTLY_GM_JOIN_TO_CHANNEL)))
    {
        SendToAll(MakeLeft(guid));
    }

    LeaveNotify(guid);

    if (changeowner)
    {
        ObjectGuid newowner = !m_players.empty() ? m_players.begin()->second.player : ObjectGuid();
        SetOwner(newowner);
    }
}

void Channel::KickOrBan(ObjectGuid guid, char const* targetName, bool ban)
{
    AccountTypes sec = SEC_PLAYER;
    PlayerPointer gplr = GetPlayer(guid);
    if (gplr)
        sec = gplr->GetSession()->GetSecurity();

    if (!IsOn(guid))
    {
        SendToOne(MakeNotMember(), guid);
        return;
    }

    if (!m_players[guid].IsModerator() && sec < SEC_GAMEMASTER)
    {
        SendToOne(MakeNotModerator(), guid);
        return;
    }

    Player* pTarget = sObjectMgr.GetPlayer(targetName);
    if (!pTarget)
    {
        SendToOne(MakePlayerNotFound(targetName), guid);
        return;
    }

    ObjectGuid targetGuid = pTarget->GetObjectGuid();
    if (!IsOn(targetGuid))
    {
        SendToOne(MakePlayerNotFound(targetName), guid);
        return;
    }

    bool changeowner = (m_ownerGuid == targetGuid);

    if (sec < SEC_GAMEMASTER && changeowner && guid != m_ownerGuid)
    {
        SendToOne(MakeNotOwner(), guid);
        return;
    }

    // kick or ban player
    if (ban && !IsBanned(targetGuid))
    {
        m_banned.insert(targetGuid);
        SendToAll(MakePlayerBanned(targetGuid, guid));
    }
    else
        SendToAll(MakePlayerKicked(targetGuid, guid));

    m_players.erase(targetGuid);
    pTarget->LeftChannel(this);

    if (changeowner)
    {
        ObjectGuid newowner = !m_players.empty() ? guid : ObjectGuid();
        SetOwner(newowner);
    }
}

void Channel::UnBan(ObjectGuid guid, char const* targetName)
{
    uint32 sec = 0;
    PlayerPointer gplr = GetPlayer(guid);
    if (gplr)
        sec = gplr->GetSession()->GetSecurity();

    if (!IsOn(guid))
    {
        SendToOne(MakeNotMember(), guid);
        return;
    }

    if (!m_players[guid].IsModerator() && sec < SEC_GAMEMASTER)
    {
        SendToOne(MakeNotModerator(), guid);
        return;
    }

    Player* pTarget = sObjectMgr.GetPlayer(targetName);
    if (!pTarget)
    {
        SendToOne(MakePlayerNotFound(targetName), guid);
        return;
    }

    ObjectGuid targetGuid = pTarget->GetObjectGuid();
    if (!IsBanned(targetGuid))
    {
        SendToOne(MakePlayerNotBanned(targetName), guid);
        return;
    }

    // unban player
    m_banned.erase(targetGuid);

    SendToAll(MakePlayerUnbanned(targetGuid, guid));
}

void Channel::Password(ObjectGuid guid, char const* password)
{
    uint32 sec = 0;
    PlayerPointer pPlayer = GetPlayer(guid);
    if (pPlayer)
        sec = pPlayer->GetSession()->GetSecurity();

    if (!IsOn(guid))
    {
        SendToOne(MakeNotMember(), guid);
        return;
    }

    if (!m_players[guid].IsModerator() && sec < SEC_GAMEMASTER)
    {
        SendToOne(MakeNotModerator(), guid);
        return;
    }

    // set channel password
    m_password = password;

    SendToAll(MakePasswordChanged(guid));
}

void Channel::SetMode(ObjectGuid guid, char const* targetName, bool moderator, bool set)
{
    PlayerPointer pPlayer = GetPlayer(guid);
    if (!pPlayer.get())
        return;

    uint32 sec = pPlayer->GetSession()->GetSecurity();

    if (!IsOn(guid))
    {
        SendToOne(MakeNotMember(), guid);
        return;
    }
    if (!m_players[guid].IsModerator() && sec < SEC_GAMEMASTER)
    {
        SendToOne(MakeNotModerator(), guid);
        return;
    }

    PlayerPointer pTarget = GetPlayer(targetName);
    if (!pTarget.get())
    {
        SendToOne(MakePlayerNotFound(targetName), guid);
        return;
    }

    ObjectGuid targetGuid = pTarget->GetObjectGuid();
    if (moderator && guid == m_ownerGuid && targetGuid == m_ownerGuid)
        return;

    if (!IsOn(targetGuid))
    {
        SendToOne(MakePlayerNotFound(targetName), guid);
        return;
    }

    // allow make moderator from another team only if both are GMs
    // at this moment this only way to show channel post for GM from another team
    if ((pPlayer->GetSession()->GetSecurity() < SEC_GAMEMASTER || pTarget->GetSession()->GetSecurity() < SEC_GAMEMASTER) &&
        pPlayer->GetTeam() != pTarget->GetTeam() && !sWorld.getConfig(CONFIG_BOOL_ALLOW_TWO_SIDE_INTERACTION_CHANNEL))
    {
        SendToOne(MakePlayerNotFound(targetName), guid);
        return;
    }

    if (m_ownerGuid == targetGuid && m_ownerGuid != guid)
    {
        SendToOne(MakeNotOwner(), guid);
        return;
    }

    // set channel moderator
    if (moderator)
    {
        if (HasFlag(CHANNEL_FLAG_GENERAL) && pTarget->GetSession()->GetSecurity() < SEC_GAMEMASTER)
            return;

        SetModerator(targetGuid, set);
    }
    else
        SetMute(targetGuid, set);
}

void Channel::SetOwner(ObjectGuid guid, char const* targetName)
{
    PlayerPointer pPlayer = GetPlayer(guid);
    if (!pPlayer.get())
        return;

    uint32 sec = pPlayer->GetSession()->GetSecurity();

    if (!IsOn(guid))
    {
        SendToOne(MakeNotMember(), guid);
        return;
    }

    if (sec < SEC_GAMEMASTER && guid != m_ownerGuid)
    {
        SendToOne(MakeNotOwner(), guid);
        return;
    }

    Player* pTarget = sObjectMgr.GetPlayer(targetName);
    if (!pTarget)
    {
        SendToOne(MakePlayerNotFound(targetName), guid);
        return;
    }

    ObjectGuid targetGuid = pTarget->GetObjectGuid();
    if (!IsOn(targetGuid))
    {
        SendToOne(MakePlayerNotFound(targetName), guid);
        return;
    }

    if (pTarget->GetTeam() != pPlayer->GetTeam() && !sWorld.getConfig(CONFIG_BOOL_ALLOW_TWO_SIDE_INTERACTION_CHANNEL))
    {
        SendToOne(MakePlayerNotFound(targetName), guid);
        return;
    }

    if (HasFlag(CHANNEL_FLAG_GENERAL) && pTarget->GetSession()->GetSecurity() < SEC_GAMEMASTER)
        return;

    // set channel owner
    m_players[targetGuid].SetModerator(true);
    SetOwner(targetGuid);
}

void Channel::SendWhoOwner(ObjectGuid guid)
{
    if (!IsOn(guid))
    {
        SendToOne(MakeNotMember(), guid);
        return;
    }

    // send channel owner
    SendToOne(MakeChannelOwner(), guid);
}

void Channel::List(PlayerPointer player)
{
    ObjectGuid guid = player->GetObjectGuid();

    MasterPlayer* masterPlayer = player->ToMasterPlayer();
    Player* asPlayer = player->ToPlayer();

    if (!IsOn(guid))
    {
        SendToOne(MakeNotMember(), guid);
        return;
    }

    // list players in channel
    auto packet = std::make_unique<WorldPackets::Channel::ChannelListResponse>();
    packet->channelName = GetName();
    packet->channelFlags = GetFlags();
    packet->members.reserve(m_players.size());

    auto addMember = [&packet](ObjectGuid memberGuid, uint8 memberFlags)
    {
        WorldPackets::Channel::ChannelListMember member;
        member.guid = memberGuid;
        member.flags = memberFlags;
        packet->members.push_back(member);
    };

    AccountTypes gmLevelInWhoList = (AccountTypes)sWorld.getConfig(CONFIG_UINT32_GM_LEVEL_IN_WHO_LIST);

    for (const auto& itr : m_players)
    {
        if (masterPlayer)
        {
            MasterPlayer* pPlayer = sObjectAccessor.FindMasterPlayer(itr.first);
            // PLAYER can't see MODERATOR, GAME MASTER, ADMINISTRATOR characters
            // MODERATOR, GAME MASTER, ADMINISTRATOR can see all
            if (pPlayer && (masterPlayer->GetSession()->GetSecurity() > SEC_PLAYER || pPlayer->GetSession()->GetSecurity() <= gmLevelInWhoList) &&
                pPlayer->IsVisibleGloballyFor(masterPlayer))
                addMember(itr.first, itr.second.flags);
        }
        else
        {
            Player* pPlayer = sObjectMgr.GetPlayer(itr.first);

            // PLAYER can't see MODERATOR, GAME MASTER, ADMINISTRATOR characters
            // MODERATOR, GAME MASTER, ADMINISTRATOR can see all
            if (pPlayer && (asPlayer->GetSession()->GetSecurity() > SEC_PLAYER || pPlayer->GetSession()->GetSecurity() <= gmLevelInWhoList) &&
                pPlayer->IsVisibleGloballyFor(asPlayer))
                addMember(itr.first, itr.second.flags);
        }
    }

    SendToOne(std::move(packet), guid);
}

void Channel::Announce(ObjectGuid guid)
{
    uint32 sec = 0;
    PlayerPointer pPlayer = GetPlayer(guid);
    if (pPlayer)
        sec = pPlayer->GetSession()->GetSecurity();

    if (!IsOn(guid))
    {
        SendToOne(MakeNotMember(), guid);
        return;
    }

    if (!m_players[guid].IsModerator() && sec < SEC_GAMEMASTER)
    {
        SendToOne(MakeNotModerator(), guid);
        return;
    }

    // toggle channel announcement
    m_announce = !m_announce;

    if (m_announce)
        SendToAll(MakeAnnouncementsOn(guid));
    else
        SendToAll(MakeAnnouncementsOff(guid));
}

void Channel::Moderate(ObjectGuid guid)
{
    uint32 sec = 0;
    PlayerPointer pPlayer = GetPlayer(guid);
    if (pPlayer)
        sec = pPlayer->GetSession()->GetSecurity();

    if (!IsOn(guid))
    {
        SendToOne(MakeNotMember(), guid);
        return;
    }

    if (!m_players[guid].IsModerator() && sec < SEC_GAMEMASTER)
    {
        SendToOne(MakeNotModerator(), guid);
        return;
    }

    // toggle channel moderation
    m_moderate = !m_moderate;

    if (m_moderate)
        SendToAll(MakeModerationOn(guid));
    else
        SendToAll(MakeModerationOff(guid));
}

void Channel::Say(ObjectGuid guid, char const* text, uint32 lang, bool skipCheck)
{
    if (!text)
        return;

    PlayerPointer pPlayer = GetPlayer(guid);
    uint32 const sec = pPlayer ? pPlayer->GetSession()->GetSecurity() : 0;
    uint8  const honor_rank = pPlayer ? pPlayer->ToPlayer()->GetHonorMgr().GetCurrentHonorRank() : 0;

    if (!skipCheck)
    {
        if (!IsOn(guid))
        {
            SendToOne(MakeNotMember(), guid);
            return;
        }

        if (m_players[guid].IsMuted() || ((GetChannelId() == CHANNEL_ID_WORLD_DEFENSE) && (honor_rank < 15)))
        {
            SendToOne(MakeMuted(), guid);
            return;
        }

        if (m_moderate && !m_players[guid].IsModerator() && sec < SEC_GAMEMASTER)
        {
            SendToOne(MakeNotModerator(), guid);
            return;
        }
    }

    // send channel message
    if (sWorld.getConfig(CONFIG_BOOL_ALLOW_TWO_SIDE_INTERACTION_CHANNEL))
        lang = LANG_UNIVERSAL;

    WorldPacket data;
    ChatHandler::BuildChatPacket(data, CHAT_MSG_CHANNEL, text, Language(lang), pPlayer ? pPlayer->GetChatTag() : 0, guid, nullptr, ObjectGuid(), "", m_name.c_str(), honor_rank);

    if (!skipCheck && pPlayer &&
        pPlayer->GetSession()->GetAccountFlags() & ACCOUNT_FLAG_MUTED_FROM_PUBLIC_CHANNELS &&
        pPlayer->GetSession()->GetAccountMaxLevel() < sWorld.getConfig(CONFIG_UINT32_PUB_CHANS_MUTE_VANISH_LEVEL))
        pPlayer->GetSession()->SendPacket(&data);
    else
        SendToAll(&data, (!skipCheck && !m_players[guid].IsModerator()) ? guid : ObjectGuid());
}

void Channel::Invite(ObjectGuid guid, char const* targetName)
{
    if (!IsOn(guid))
    {
        SendToOne(MakeNotMember(), guid);
        return;
    }

    PlayerPointer pTarget = GetPlayer(targetName);
    if (!pTarget)
    {
        SendToOne(MakePlayerNotFound(targetName), guid);
        return;
    }

    ObjectGuid targetGuid = pTarget->GetObjectGuid();
    if (IsOn(targetGuid))
    {
        SendToOne(MakePlayerAlreadyMember(targetGuid), guid);
        return;
    }

    if (IsBanned(targetGuid))
    {
        SendToOne(MakePlayerInviteBanned(targetName), guid);
        return;
    }

    PlayerPointer pPlayer = GetPlayer(guid);
    if (!pPlayer.get())
        return;

    if (pTarget->GetTeam() != pPlayer->GetTeam() && !sWorld.getConfig(CONFIG_BOOL_ALLOW_TWO_SIDE_INTERACTION_CHANNEL))
    {
        SendToOne(MakeInviteWrongFaction(), guid);
        return;
    }

    // invite player
    if (!pTarget->GetSocial()->HasIgnore(guid))
        SendToOne(MakeInvite(guid), targetGuid);

    SendToOne(MakePlayerInvited(pTarget->GetName()), guid);
}

void Channel::SetOwner(ObjectGuid guid, bool exclaim)
{
    PlayerPointer pPlayer = GetPlayer(guid);
    if (!pPlayer)
        return;

    if (HasFlag(CHANNEL_FLAG_GENERAL) && pPlayer->GetSession()->GetSecurity() < SEC_GAMEMASTER)
        return;

    if (m_ownerGuid)
    {
        // [] will re-add player after it possible removed
        PlayerList::iterator p_itr = m_players.find(m_ownerGuid);
        if (p_itr != m_players.end())
            p_itr->second.SetOwner(false);
    }

    m_ownerGuid = guid;

    if (m_ownerGuid)
    {
        uint8 oldFlag = GetPlayerFlags(m_ownerGuid);
        m_players[m_ownerGuid].SetOwner(true);

        SendToAll(MakeModeChange(m_ownerGuid, oldFlag));

        if (exclaim)
        {
            SendToAll(MakeOwnerChanged(m_ownerGuid));
        }
    }
}

void Channel::SendToAll(std::unique_ptr<ServerPacket const> packet, ObjectGuid guid)
{
    // TODO Use broadcaster which does the binary conversion automatically
    WorldPacket data;
    packet->WritePacket(data);
    SendToAll(&data, guid);
}

void Channel::SendToAll(WorldPacket* data, ObjectGuid guid)
{
    for (const auto& itr : m_players)
    {
        if (PlayerPointer pPlayer = GetPlayer(itr.first))
            if (!pPlayer->GetSocial()->HasIgnore(guid))
                pPlayer->GetSession()->SendPacket(data);
    }
}

void Channel::SendToOne(std::unique_ptr<ServerPacket const> packet, ObjectGuid who)
{
    PlayerPointer pPlayer = GetPlayer(who);
    if (pPlayer)
        pPlayer->GetSession()->SendPacket(std::move(packet));
}

void Channel::Voice(ObjectGuid /*guid1*/, ObjectGuid /*guid2*/)
{

}

void Channel::DeVoice(ObjectGuid /*guid1*/, ObjectGuid /*guid2*/)
{

}

static std::unique_ptr<WorldPackets::Channel::ChannelNotify> CreateNotifyPacket(ChatNotify type, std::string const& channelName)
{
    auto packet = std::make_unique<WorldPackets::Channel::ChannelNotify>();
    packet->type = type;
    packet->channelName = channelName;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeJoined(ObjectGuid guid)
{
    auto packet = CreateNotifyPacket(CHAT_JOINED_NOTICE, m_name);
    packet->playerGuid = guid;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeLeft(ObjectGuid guid)
{
    auto packet = CreateNotifyPacket(CHAT_LEFT_NOTICE, m_name);
    packet->playerGuid = guid;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeYouJoined()
{
    auto packet = CreateNotifyPacket(CHAT_YOU_JOINED_NOTICE, m_name);
    packet->channelFlags = GetFlags();
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeYouLeft()
{
    return CreateNotifyPacket(CHAT_YOU_LEFT_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakeWrongPassword()
{
    return CreateNotifyPacket(CHAT_WRONG_PASSWORD_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakeNotMember()
{
    return CreateNotifyPacket(CHAT_NOT_MEMBER_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakeNotOnPacket(std::string const& name)
{
    return CreateNotifyPacket(CHAT_NOT_MEMBER_NOTICE, name);
}

std::unique_ptr<ServerPacket> Channel::MakeNotModerator()
{
    return CreateNotifyPacket(CHAT_NOT_MODERATOR_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakePasswordChanged(ObjectGuid guid)
{
    auto packet = CreateNotifyPacket(CHAT_PASSWORD_CHANGED_NOTICE, m_name);
    packet->playerGuid = guid;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeOwnerChanged(ObjectGuid guid)
{
    auto packet = CreateNotifyPacket(CHAT_OWNER_CHANGED_NOTICE, m_name);
    packet->playerGuid = guid;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakePlayerNotFound(std::string const& name)
{
    auto packet = CreateNotifyPacket(CHAT_PLAYER_NOT_FOUND_NOTICE, m_name);
    packet->playerName = name;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeNotOwner()
{
    return CreateNotifyPacket(CHAT_NOT_OWNER_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakeChannelOwner()
{
    std::string name;

    if (!sObjectMgr.GetPlayerNameByGUID(m_ownerGuid, name) || name.empty())
        name = "PLAYER_NOT_FOUND";

    auto packet = CreateNotifyPacket(CHAT_CHANNEL_OWNER_NOTICE, m_name);
    packet->playerName = (IsConstant() || !m_ownerGuid) ? "Nobody" : name;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeModeChange(ObjectGuid guid, uint8 oldflags)
{
    auto packet = CreateNotifyPacket(CHAT_MODE_CHANGE_NOTICE, m_name);
    packet->playerGuid = guid;
    packet->oldMemberFlags = oldflags;
    packet->newMemberFlags = GetPlayerFlags(guid);
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeAnnouncementsOn(ObjectGuid guid)
{
    auto packet = CreateNotifyPacket(CHAT_ANNOUNCEMENTS_ON_NOTICE, m_name);
    packet->playerGuid = guid;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeAnnouncementsOff(ObjectGuid guid)
{
    auto packet = CreateNotifyPacket(CHAT_ANNOUNCEMENTS_OFF_NOTICE, m_name);
    packet->playerGuid = guid;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeModerationOn(ObjectGuid guid)
{
    auto packet = CreateNotifyPacket(CHAT_MODERATION_ON_NOTICE, m_name);
    packet->playerGuid = guid;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeModerationOff(ObjectGuid guid)
{
    auto packet = CreateNotifyPacket(CHAT_MODERATION_OFF_NOTICE, m_name);
    packet->playerGuid = guid;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeMuted()
{
    return CreateNotifyPacket(CHAT_MUTED_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakePlayerKicked(ObjectGuid target, ObjectGuid source)
{
    auto packet = CreateNotifyPacket(CHAT_PLAYER_KICKED_NOTICE, m_name);
    packet->playerGuid = target;
    packet->sourceGuid = source;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeBanned()
{
    return CreateNotifyPacket(CHAT_BANNED_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakePlayerBanned(ObjectGuid target, ObjectGuid source)
{
    auto packet = CreateNotifyPacket(CHAT_PLAYER_BANNED_NOTICE, m_name);
    packet->playerGuid = target;
    packet->sourceGuid = source;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakePlayerUnbanned(ObjectGuid target, ObjectGuid source)
{
    auto packet = CreateNotifyPacket(CHAT_PLAYER_UNBANNED_NOTICE, m_name);
    packet->playerGuid = target;
    packet->sourceGuid = source;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakePlayerNotBanned(std::string const& name)
{
    auto packet = CreateNotifyPacket(CHAT_PLAYER_NOT_BANNED_NOTICE, m_name);
    packet->playerName = name;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakePlayerAlreadyMember(ObjectGuid guid)
{
    auto packet = CreateNotifyPacket(CHAT_PLAYER_ALREADY_MEMBER_NOTICE, m_name);
    packet->playerGuid = guid;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeInvite(ObjectGuid guid)
{
    auto packet = CreateNotifyPacket(CHAT_INVITE_NOTICE, m_name);
    packet->playerGuid = guid;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeInviteWrongFaction()
{
    return CreateNotifyPacket(CHAT_INVITE_WRONG_FACTION_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakeWrongFaction()
{
    return CreateNotifyPacket(CHAT_WRONG_FACTION_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakeInvalidName()
{
    return CreateNotifyPacket(CHAT_INVALID_NAME_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakeNotModerated()
{
    return CreateNotifyPacket(CHAT_NOT_MODERATED_NOTICE, m_name);
}

std::unique_ptr<ServerPacket> Channel::MakePlayerInvited(std::string const& name)
{
    auto packet = CreateNotifyPacket(CHAT_PLAYER_INVITED_NOTICE, m_name);
    packet->playerName = name;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakePlayerInviteBanned(std::string const& name)
{
    auto packet = CreateNotifyPacket(CHAT_PLAYER_INVITE_BANNED_NOTICE, m_name);
    packet->playerName = name;
    return packet;
}

std::unique_ptr<ServerPacket> Channel::MakeThrottled()
{
    return CreateNotifyPacket(CHAT_THROTTLED_NOTICE, m_name);
}

void Channel::JoinNotify(ObjectGuid guid)
{
}

void Channel::LeaveNotify(ObjectGuid guid)
{
}

PlayerPointer Channel::GetPlayer(ObjectGuid guid)
{
    if (m_area_dependant)
    {
        Player* pPlayer = sObjectAccessor.FindPlayerNotInWorld(guid);
        return PlayerPointer(pPlayer ? new PlayerWrapper<Player>(pPlayer) : nullptr);
    }
    MasterPlayer* pPlayer = sObjectAccessor.FindMasterPlayer(guid);
    return PlayerPointer(pPlayer ? new PlayerWrapper<MasterPlayer>(pPlayer) : nullptr);
}

PlayerPointer Channel::GetPlayer(char const* name)
{
    if (m_area_dependant)
    {
        Player* pPlayer = sObjectAccessor.FindPlayerByNameNotInWorld(name);
        return PlayerPointer(pPlayer ? new PlayerWrapper<Player>(pPlayer) : nullptr);
    }
    MasterPlayer* pPlayer = sObjectAccessor.FindMasterPlayer(name);
    return PlayerPointer(pPlayer ? new PlayerWrapper<MasterPlayer>(pPlayer) : nullptr);
}
