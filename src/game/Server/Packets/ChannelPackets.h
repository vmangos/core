#ifndef MANGOS_PACKETS_CHANNEL_H
#define MANGOS_PACKETS_CHANNEL_H

#include "Packet.h"
#include "ObjectGuid.h"
#include <string>
#include <vector>

namespace WorldPackets { namespace Channel
{
    class JoinChannel final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string channelPassword;

        explicit JoinChannel() : ClientPacket(CMSG_JOIN_CHANNEL) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class LeaveChannel final : public ClientPacket
    {
    public:
        std::string channelName;

        explicit LeaveChannel() : ClientPacket(CMSG_LEAVE_CHANNEL) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelList final : public ClientPacket
    {
    public:
        std::string channelName;

        explicit ChannelList() : ClientPacket(CMSG_CHANNEL_LIST) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelPassword final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string password;

        explicit ChannelPassword() : ClientPacket(CMSG_CHANNEL_PASSWORD) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelSetOwner final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string playerName;

        explicit ChannelSetOwner() : ClientPacket(CMSG_CHANNEL_SET_OWNER) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelOwner final : public ClientPacket
    {
    public:
        std::string channelName;

        explicit ChannelOwner() : ClientPacket(CMSG_CHANNEL_OWNER) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelModerator final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string playerName;

        explicit ChannelModerator() : ClientPacket(CMSG_CHANNEL_MODERATOR) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelUnmoderator final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string playerName;

        explicit ChannelUnmoderator() : ClientPacket(CMSG_CHANNEL_UNMODERATOR) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelMute final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string playerName;

        explicit ChannelMute() : ClientPacket(CMSG_CHANNEL_MUTE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelUnmute final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string playerName;

        explicit ChannelUnmute() : ClientPacket(CMSG_CHANNEL_UNMUTE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelInvite final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string playerName;

        explicit ChannelInvite() : ClientPacket(CMSG_CHANNEL_INVITE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelKick final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string playerName;

        explicit ChannelKick() : ClientPacket(CMSG_CHANNEL_KICK) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelBan final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string playerName;

        explicit ChannelBan() : ClientPacket(CMSG_CHANNEL_BAN) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelUnban final : public ClientPacket
    {
    public:
        std::string channelName;
        std::string playerName;

        explicit ChannelUnban() : ClientPacket(CMSG_CHANNEL_UNBAN) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelAnnouncements final : public ClientPacket
    {
    public:
        std::string channelName;

        explicit ChannelAnnouncements() : ClientPacket(CMSG_CHANNEL_ANNOUNCEMENTS) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChannelModerate final : public ClientPacket
    {
    public:
        std::string channelName;

        explicit ChannelModerate() : ClientPacket(CMSG_CHANNEL_MODERATE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
    // --- Server Packets ---

    class ChannelNotify final : public ServerPacket
    {
    public:
        uint8 type = 0; // ChatNotify enum value
        std::string channelName;

        // Which of the fields below are sent depends on the type.
        ObjectGuid playerGuid;    // player the notice is about
        ObjectGuid sourceGuid;    // player who kicked, banned or unbanned
        std::string playerName;
        uint32 channelFlags = 0;  // ChannelFlags
        std::string topic;        // shown in chat after joining, optional
        uint8 oldMemberFlags = 0; // ChannelMemberFlags before the change
        uint8 newMemberFlags = 0; // ChannelMemberFlags after the change

        explicit ChannelNotify() : ServerPacket(SMSG_CHANNEL_NOTIFY) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct ChannelListMember
    {
        ObjectGuid guid;
        uint8 flags = 0; // ChannelMemberFlags
    };

    class ChannelListResponse final : public ServerPacket
    {
    public:
        std::string channelName;
        uint8 channelFlags = 0; // ChannelFlags
        std::vector<ChannelListMember> members;

        explicit ChannelListResponse() : ServerPacket(SMSG_CHANNEL_LIST) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

}} // namespace WorldPackets::Channel

#endif // MANGOS_PACKETS_CHANNEL_H
