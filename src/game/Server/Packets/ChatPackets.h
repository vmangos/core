#ifndef MANGOS_PACKETS_CHAT_H
#define MANGOS_PACKETS_CHAT_H

#include "Packet.h"
#include "ObjectGuid.h"
#include "SharedDefines.h"
#include <string>
#include <vector>

namespace WorldPackets { namespace Chat
{
    class ChatMessage final : public ClientPacket
    {
    public:
        uint32 type;
        uint32 lang;
        std::string whisperTargetOrChannel;
        std::string message;

        explicit ChatMessage() : ClientPacket(CMSG_MESSAGECHAT), type(0), lang(0) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    class ChatFiltered final : public ClientPacket
    {
    public:
        ObjectGuid senderGuid; // author of the whisper that matched a pattern from SMSG_EXPECTED_SPAM_RECORDS

        explicit ChatFiltered() : ClientPacket(CMSG_CHAT_FILTERED) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
#endif

    // --- Server Packets ---

    class ChatWrongFaction final : public ServerPacket
    {
    public:
        explicit ChatWrongFaction() : ServerPacket(SMSG_CHAT_WRONG_FACTION) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    class ChatRestricted final : public ServerPacket
    {
    public:
        explicit ChatRestricted() : ServerPacket(SMSG_CHAT_RESTRICTED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class ChatPlayerNotFound final : public ServerPacket
    {
    public:
        std::string name;

        explicit ChatPlayerNotFound() : ServerPacket(SMSG_CHAT_PLAYER_NOT_FOUND) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ChatMessageNotification final : public ServerPacket
    {
    public:
        uint8 type = 0; // ChatMsg
        uint32 language = 0;
        std::string message;
        uint8 chatTag = 0; // PlayerChatTag

        // Which of the fields below are sent depends on the type.
        ObjectGuid speechBubbleGuid; // unit that shows the speech bubble, only SAY, PARTY, YELL, MONSTER_SAY and MONSTER_YELL since 1.3
        ObjectGuid senderGuid;       // author of the message, not sent for monster and raid boss types
        std::string senderName;      // only monster and raid boss types
        ObjectGuid targetGuid;       // only monster and raid boss types
        std::string channelName;     // only CHANNEL, max 0x80 bytes in the client, including null terminator
        uint32 channelRank = 0;      // only CHANNEL after 1.5.1, honor rank of the author

        explicit ChatMessageNotification() : ServerPacket(SMSG_MESSAGECHAT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    class ExpectedSpamRecords final : public ServerPacket
    {
    public:
        std::vector<std::string> patterns; // regular expressions, client reads at most 512 bytes each, including null terminator

        explicit ExpectedSpamRecords() : ServerPacket(SMSG_EXPECTED_SPAM_RECORDS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

}} // namespace WorldPackets::Chat

#endif // MANGOS_PACKETS_CHAT_H
