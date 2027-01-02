#include "ChatPackets.h"

void WorldPackets::Chat::ChatMessage::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> type;
    recv_data >> lang;

    if (type == CHAT_MSG_CHANNEL || type == CHAT_MSG_WHISPER)
        recv_data >> whisperTargetOrChannel;

    recv_data >> message;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
void WorldPackets::Chat::ChatFiltered::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> senderGuid;
}
#endif

// --- Server Packets ---

size_t WorldPackets::Chat::ChatWrongFaction::EstimateFinalSize() const
{
    return 0;
}

void WorldPackets::Chat::ChatWrongFaction::AppendBodyTo(ByteBuffer& /*buffer*/) const
{
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
size_t WorldPackets::Chat::ChatRestricted::EstimateFinalSize() const
{
    return 0;
}

void WorldPackets::Chat::ChatRestricted::AppendBodyTo(ByteBuffer& /*buffer*/) const
{
}
#endif

size_t WorldPackets::Chat::ChatPlayerNotFound::EstimateFinalSize() const
{
    return name.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Chat::ChatPlayerNotFound::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << name;
}

size_t WorldPackets::Chat::ChatMessageNotification::EstimateFinalSize() const
{
    // Only an estimate, not all fields are sent for every type.
    return sizeof(type) +
           sizeof(language) +
           sizeof(speechBubbleGuid) +
           sizeof(uint32) + /*senderName length*/
           senderName.size() + sizeof(char) + /*null terminator*/
           sizeof(targetGuid) +
           channelName.size() + sizeof(char) + /*null terminator*/
           sizeof(channelRank) +
           sizeof(uint32) + /*message length*/
           message.size() + sizeof(char) + /*null terminator*/
           sizeof(chatTag);
}

void WorldPackets::Chat::ChatMessageNotification::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << type;
    buffer << language;

    switch (type)
    {
        case CHAT_MSG_SAY:
        case CHAT_MSG_PARTY:
        case CHAT_MSG_YELL:
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_2_4
            buffer << speechBubbleGuid;
#endif
            buffer << senderGuid;
            break;
        case CHAT_MSG_MONSTER_SAY:
        case CHAT_MSG_MONSTER_YELL:
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_2_4
            buffer << speechBubbleGuid;
#endif
            buffer << uint32(senderName.size() + 1); // length including null terminator
            buffer << senderName;
            buffer << targetGuid;
            break;
        case CHAT_MSG_MONSTER_WHISPER:
        case CHAT_MSG_MONSTER_EMOTE:
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
        case CHAT_MSG_RAID_BOSS_WHISPER:
        case CHAT_MSG_RAID_BOSS_EMOTE:
#endif
            buffer << uint32(senderName.size() + 1); // length including null terminator
            buffer << senderName;
            buffer << targetGuid;
            break;
        case CHAT_MSG_CHANNEL:
            buffer << channelName;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
            buffer << channelRank;
#endif
            buffer << senderGuid;
            break;
        default:
            buffer << senderGuid;
            break;
    }

    buffer << uint32(message.size() + 1); // length including null terminator
    buffer << message;
    buffer << chatTag;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
size_t WorldPackets::Chat::ExpectedSpamRecords::EstimateFinalSize() const
{
    size_t size = sizeof(uint32); /*patterns count*/
    for (auto const& pattern : patterns)
        size += pattern.size() + sizeof(char); /*null terminator*/
    return size;
}

void WorldPackets::Chat::ExpectedSpamRecords::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << uint32(patterns.size());
    for (auto const& pattern : patterns)
        buffer << pattern;
}
#endif
