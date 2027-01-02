#include "QueryPackets.h"
#include "ObjectMgr.h"

void WorldPackets::Query::QueryPlayerName::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> playerGuid;
}

void WorldPackets::Query::QueryCreature::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> entry;
    recv_data >> guid;
}

void WorldPackets::Query::QueryGameObject::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> entryID;
    recv_data >> guid;
}

void WorldPackets::Query::QueryPageText::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> pageID;
    if (recv_data.rpos() < recv_data.size())
    { // optional, see 5875 at 0x0056485D
        recv_data.read_skip<uint64>(); // object guid, not used
    }
}

void WorldPackets::Query::Whois::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> charName;
}

void WorldPackets::Query::ItemNameQuery::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> itemId;
    recv_data.read_skip<uint64>(); // guid, not used
}

size_t WorldPackets::Query::QueryTimeResponse::EstimateFinalSize() const
{
    return sizeof(time);
}

void WorldPackets::Query::QueryTimeResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << time;
}

size_t WorldPackets::Query::NameQueryResponse::EstimateFinalSize() const
{
    return sizeof(playerGuid) +
           name.size() + sizeof(char) + /*null terminator*/
#if SUPPORTED_CLIENT_BUILD >= CLIENT_BUILD_1_12_1
           realmName.size() + sizeof(char) + /*null terminator*/
#endif
           sizeof(race) +
           sizeof(gender) +
           sizeof(class_);
}

void WorldPackets::Query::NameQueryResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << playerGuid;
    buffer << name;
#if SUPPORTED_CLIENT_BUILD >= CLIENT_BUILD_1_12_1
    buffer << realmName;
#endif
    buffer << race;
    buffer << gender;
    buffer << class_;
}

size_t WorldPackets::Query::PageTextQueryResponse::EstimateFinalSize() const
{
    return sizeof(pageId) +
           text.size() + sizeof(char) + /*null terminator*/
           sizeof(nextPageId);
}

void WorldPackets::Query::PageTextQueryResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << pageId;
    buffer << text;
    buffer << nextPageId;
}

size_t WorldPackets::Query::CreatureQueryResponse::EstimateFinalSize() const
{
    if (!maybeCreatureInfo.has_value())
        return sizeof(uint32);

    // Only an estimate, the localized strings may have a different length.
    CreatureInfo const* creatureInfo = maybeCreatureInfo.value();

    return sizeof(CreatureInfo::entry) +
           creatureInfo->name.size() + sizeof(char) + /*null terminator*/
           sizeof(char) + /*name2*/
           sizeof(char) + /*name3*/
           sizeof(char) + /*name4*/
           creatureInfo->subname.size() + sizeof(char) + /*null terminator*/
           sizeof(uint32) + /*type or static flags*/
           sizeof(CreatureInfo::type) +
           sizeof(CreatureInfo::pet_family) +
           sizeof(CreatureInfo::rank) +
           sizeof(uint32) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
           sizeof(CreatureInfo::pet_spell_list_id) +
#endif
           sizeof(uint32) + /*displayId*/
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_3_1
           sizeof(CreatureInfo::civilian) +
#endif
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
           sizeof(CreatureInfo::racial_leader) +
#endif
           0;
}

void WorldPackets::Query::CreatureQueryResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    if (!maybeCreatureInfo.has_value())
    {
        uint32 const entry = maybeCreatureInfo.error();
        buffer << (entry | 0x80000000);
        return;
    }

    CreatureInfo const* creatureInfo = maybeCreatureInfo.value();
    std::string const* name = &creatureInfo->name;
    std::string const* subName = &creatureInfo->subname;

    int const locIdx = sessionDbLocaleIndex;
    if (locIdx >= 0)
    {
        if (CreatureLocale const* creatureLocale = sObjectMgr.GetCreatureLocale(creatureInfo->entry))
        {
            if (creatureLocale->Name.size() > static_cast<size_t>(locIdx) && !creatureLocale->Name[locIdx].empty())
                name = &creatureLocale->Name[locIdx];
            if (creatureLocale->SubName.size() > static_cast<size_t>(locIdx) && !creatureLocale->SubName[locIdx].empty())
                subName = &creatureLocale->SubName[locIdx];
        }
    }

    buffer << creatureInfo->entry;
    buffer << *name;
    buffer << ""; // name2
    buffer << ""; // name3
    buffer << ""; // name4
    buffer << *subName;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
    buffer << creatureInfo->GetTypeFlags();
#else
    buffer << creatureInfo->static_flags1;
#endif
    buffer << creatureInfo->type;
    buffer << creatureInfo->pet_family;
    buffer << creatureInfo->rank;
    // This field is reserved in the classic creature query response payload and clients expect it as 0.
    // Keeping it explicit preserves packet alignment with the legacy opcode layout.
    buffer << uint32(0);
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
    buffer << creatureInfo->pet_spell_list_id;
#endif
    buffer << creatureInfo->display_id[0];
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_3_1
    buffer << creatureInfo->civilian;
#endif
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    buffer << creatureInfo->racial_leader;
#endif
}

size_t WorldPackets::Query::GameObjectQueryResponse::EstimateFinalSize() const
{
    if (!maybeGameObjectInfo.has_value())
        return sizeof(uint32);

    // Only an estimate, the localized name may have a different length.
    GameObjectInfo const* gameObjectInfo = maybeGameObjectInfo.value();

    return sizeof(GameObjectInfo::id) +
           sizeof(GameObjectInfo::type) +
           sizeof(GameObjectInfo::displayId) +
           gameObjectInfo->name.size() + sizeof(char) + /*null terminator*/
           sizeof(char) + /*name2*/
           sizeof(char) + /*name3*/
           sizeof(char) + /*name4*/
#if SUPPORTED_CLIENT_BUILD >= CLIENT_BUILD_1_12_1
           gameObjectInfo->icon.size() + sizeof(char) + /*null terminator*/
           RawDataSize_1_12_1;
#elif SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_2_4
           RawDataSize_1_3_1;
#else
           RawDataSize_1_2_4;
#endif
}

void WorldPackets::Query::GameObjectQueryResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    if (!maybeGameObjectInfo.has_value())
    {
        uint32 const entry = maybeGameObjectInfo.error();
        buffer << (entry | 0x80000000);
        return;
    }

    GameObjectInfo const* gameObjectInfo = maybeGameObjectInfo.value();
    std::string const* name = &gameObjectInfo->name;

    int const locIdx = sessionDbLocaleIndex;
    if (locIdx >= 0)
    {
        if (GameObjectLocale const* gameObjectLocale = sObjectMgr.GetGameObjectLocale(gameObjectInfo->id))
        {
            if (gameObjectLocale->Name.size() > static_cast<size_t>(locIdx) && !gameObjectLocale->Name[locIdx].empty())
                name = &gameObjectLocale->Name[locIdx];
        }
    }

    buffer << gameObjectInfo->id;
    buffer << gameObjectInfo->type;
    buffer << gameObjectInfo->displayId;
    buffer << *name;
    buffer << ""; // name2
    buffer << ""; // name3
    buffer << ""; // name4
#if SUPPORTED_CLIENT_BUILD >= CLIENT_BUILD_1_12_1
    buffer << gameObjectInfo->icon;
    // The client interprets this as 24 int32 values (96 bytes) on 1.12.1+.
    buffer.append(reinterpret_cast<uint8 const*>(gameObjectInfo->raw.data), RawDataSize_1_12_1);
#elif SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_2_4
    // Clients from 1.3.1 to 1.11.2 consume the same blob format but only the first 16 int32 values (64 bytes).
    buffer.append(reinterpret_cast<uint8 const*>(gameObjectInfo->raw.data), RawDataSize_1_3_1);
#else
    buffer.append(reinterpret_cast<uint8 const*>(gameObjectInfo->raw.data), RawDataSize_1_2_4);
#endif
}

#define NPCTEXT_PH "Greetings $N"
#define NPCTEXT_LEN_PH 256

size_t WorldPackets::Query::NpcTextUpdate::EstimateFinalSize() const
{
    return sizeof(uint32) + /*entry*/
           sizeof(float) * 8 + /*probability*/
           sizeof(char) * 8 + /*maleText null terminators*/
           sizeof(char) * 8 + /*femaleText null terminators*/
           sizeof(uint32) * 8 + /*language*/
           sizeof(uint32) * 8 + /*emoteDelay1*/
           sizeof(uint32) * 8 + /*emote1*/
           sizeof(uint32) * 8 + /*emoteDelay2*/
           sizeof(uint32) * 8 + /*emote2*/
           sizeof(uint32) * 8 + /*emoteDelay3*/
           sizeof(uint32) * 8 + /*emote3*/
          (pNpcText ? (pNpcText->Options[0].BroadcastTextID ? NPCTEXT_LEN_PH : 1) : sizeof(NPCTEXT_PH) * 2) +
          (pNpcText ? (pNpcText->Options[1].BroadcastTextID ? NPCTEXT_LEN_PH : 1) : sizeof(NPCTEXT_PH) * 2) +
          (pNpcText ? (pNpcText->Options[2].BroadcastTextID ? NPCTEXT_LEN_PH : 1) : sizeof(NPCTEXT_PH) * 2) +
          (pNpcText ? (pNpcText->Options[3].BroadcastTextID ? NPCTEXT_LEN_PH : 1) : sizeof(NPCTEXT_PH) * 2) +
          (pNpcText ? (pNpcText->Options[4].BroadcastTextID ? NPCTEXT_LEN_PH : 1) : sizeof(NPCTEXT_PH) * 2) +
          (pNpcText ? (pNpcText->Options[5].BroadcastTextID ? NPCTEXT_LEN_PH : 1) : sizeof(NPCTEXT_PH) * 2) +
          (pNpcText ? (pNpcText->Options[6].BroadcastTextID ? NPCTEXT_LEN_PH : 1) : sizeof(NPCTEXT_PH) * 2) +
          (pNpcText ? (pNpcText->Options[7].BroadcastTextID ? NPCTEXT_LEN_PH : 1) : sizeof(NPCTEXT_PH) * 2);
}

void WorldPackets::Query::NpcTextUpdate::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << textId;

    if (!pNpcText)
    {
        for (uint32 i = 0; i < 8; ++i)
        {
            buffer << float(0);
            buffer << NPCTEXT_PH;
            buffer << NPCTEXT_PH;
            buffer << uint32(0);
            buffer << uint32(0);
            buffer << uint32(0);
            buffer << uint32(0);
            buffer << uint32(0);
            buffer << uint32(0);
            buffer << uint32(0);
        }
    }
    else
    {
        for (int i = 0; i < 8; ++i)
        {
            BroadcastText const* bct = sObjectMgr.GetBroadcastTextLocale(pNpcText->Options[i].BroadcastTextID);
            if (bct)
            {
                std::string const& maleText = bct->GetText(sessionDbLocaleIndex, GENDER_MALE, true);
                std::string const& femaleText = bct->GetText(sessionDbLocaleIndex, GENDER_FEMALE, true);

                buffer << pNpcText->Options[i].Probability;

                if (maleText.empty())
                    buffer << femaleText;
                else
                    buffer << maleText;

                if (femaleText.empty())
                    buffer << maleText;
                else
                    buffer << femaleText;

                buffer << bct->languageId;

                buffer << bct->emoteDelay1;
                buffer << bct->emoteId1;
                buffer << bct->emoteDelay2;
                buffer << bct->emoteId2;
                buffer << bct->emoteDelay3;
                buffer << bct->emoteId3;
            }
            else
            {
                buffer << float(0);
                buffer << "";
                buffer << "";
                buffer << uint32(0);
                buffer << uint32(0);
                buffer << uint32(0);
                buffer << uint32(0);
                buffer << uint32(0);
                buffer << uint32(0);
                buffer << uint32(0);
            }
        }
    }
}

size_t WorldPackets::Query::CorpseQueryResponse::EstimateFinalSize() const
{
    if (!found)
        return sizeof(found);

    return sizeof(found) +
           sizeof(mapId) +
           sizeof(x) +
           sizeof(y) +
           sizeof(z) +
           sizeof(corpseMapId);
}

void WorldPackets::Query::CorpseQueryResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << found;
    if (found)
    {
        buffer << mapId;
        buffer << x;
        buffer << y;
        buffer << z;
        buffer << corpseMapId;
    }
}
