#include "ChannelPackets.h"
#include "Chat/Channel.h"

void WorldPackets::Channel::JoinChannel::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> channelPassword;
}

void WorldPackets::Channel::LeaveChannel::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
}

void WorldPackets::Channel::ChannelList::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
}

void WorldPackets::Channel::ChannelPassword::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> password;
}

void WorldPackets::Channel::ChannelSetOwner::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> playerName;
}

void WorldPackets::Channel::ChannelOwner::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
}

void WorldPackets::Channel::ChannelModerator::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> playerName;
}

void WorldPackets::Channel::ChannelUnmoderator::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> playerName;
}

void WorldPackets::Channel::ChannelMute::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> playerName;
}

void WorldPackets::Channel::ChannelUnmute::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> playerName;
}

void WorldPackets::Channel::ChannelInvite::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> playerName;
}

void WorldPackets::Channel::ChannelKick::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> playerName;
}

void WorldPackets::Channel::ChannelBan::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> playerName;
}

void WorldPackets::Channel::ChannelUnban::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
    recv_data >> playerName;
}

void WorldPackets::Channel::ChannelAnnouncements::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
}

void WorldPackets::Channel::ChannelModerate::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> channelName;
}

size_t WorldPackets::Channel::ChannelNotify::EstimateFinalSize() const
{
    // Upper bound, no notice uses all of these fields.
    return sizeof(type) +
           channelName.size() + sizeof(char) + /*null terminator*/
           sizeof(playerGuid) +
           sizeof(sourceGuid) +
           playerName.size() + sizeof(char) + /*null terminator*/
           topic.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Channel::ChannelNotify::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << type;
    buffer << channelName;

    switch (type)
    {
        case CHAT_JOINED_NOTICE:
        case CHAT_LEFT_NOTICE:
        case CHAT_PASSWORD_CHANGED_NOTICE:
        case CHAT_OWNER_CHANGED_NOTICE:
        case CHAT_ANNOUNCEMENTS_ON_NOTICE:
        case CHAT_ANNOUNCEMENTS_OFF_NOTICE:
        case CHAT_MODERATION_ON_NOTICE:
        case CHAT_MODERATION_OFF_NOTICE:
        case CHAT_PLAYER_ALREADY_MEMBER_NOTICE:
        case CHAT_INVITE_NOTICE:
            buffer << playerGuid;
            break;
        case CHAT_PLAYER_KICKED_NOTICE:
        case CHAT_PLAYER_BANNED_NOTICE:
        case CHAT_PLAYER_UNBANNED_NOTICE:
            buffer << playerGuid;
            buffer << sourceGuid;
            break;
        case CHAT_PLAYER_NOT_FOUND_NOTICE:
        case CHAT_CHANNEL_OWNER_NOTICE:
        case CHAT_PLAYER_NOT_BANNED_NOTICE:
        case CHAT_PLAYER_INVITED_NOTICE:
        case CHAT_PLAYER_INVITE_BANNED_NOTICE:
            buffer << playerName;
            break;
        case CHAT_YOU_JOINED_NOTICE:
            buffer << channelFlags;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
            buffer << uint32(0); // the non-zero number will be appended to the channel name
#endif
            if (!topic.empty())
                buffer << topic;
            break;
        case CHAT_MODE_CHANGE_NOTICE:
            buffer << playerGuid;
            buffer << oldMemberFlags;
            buffer << newMemberFlags;
            break;
        default:
            break;
    }
}

size_t WorldPackets::Channel::ChannelListResponse::EstimateFinalSize() const
{
    return channelName.size() + sizeof(char) + /*null terminator*/
           sizeof(channelFlags) +
           sizeof(int32) + /*members count*/
           members.size() * (sizeof(ChannelListMember::guid) +
                             sizeof(ChannelListMember::flags));
}

void WorldPackets::Channel::ChannelListResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << channelName;
    buffer << channelFlags;
    buffer << int32(members.size());
    for (auto const& member : members)
    {
        buffer << member.guid;
        buffer << member.flags;
    }
}
