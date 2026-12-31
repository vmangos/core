#include "CharacterPackets.h"
#include "SharedDefines.h"

void WorldPackets::Character::CharCreate::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> name;

    recv_data >> race;
    recv_data >> class_;

    // extract other data required for player creating
    recv_data >> gender;
    recv_data >> skin;
    recv_data >> face;
    recv_data >> hairStyle;
    recv_data >> hairColor;
    recv_data >> facialHair;
    recv_data >> outfitId;
}

void WorldPackets::Character::CharDelete::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
}

void WorldPackets::Character::PlayerLogin::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
}

void WorldPackets::Character::CharRename::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
    recv_data >> newname;
}

size_t WorldPackets::Character::CharEnumResponse::EstimateFinalSize() const
{
    return sizeof(uint8) + /*characters count*/
           characters.size() *
          (sizeof(CharEnumData::guid) +
           MAX_PLAYER_NAME + sizeof(char) + /*null terminator*/
           sizeof(CharEnumData::race) +
           sizeof(CharEnumData::class_) +
           sizeof(CharEnumData::gender) +
           sizeof(CharEnumData::skin) +
           sizeof(CharEnumData::face) +
           sizeof(CharEnumData::hairStyle) +
           sizeof(CharEnumData::hairColor) +
           sizeof(CharEnumData::facialHair) +
           sizeof(CharEnumData::level) +
           sizeof(CharEnumData::zone) +
           sizeof(CharEnumData::map) +
           sizeof(CharEnumData::x) +
           sizeof(CharEnumData::y) +
           sizeof(CharEnumData::z) +
           sizeof(CharEnumData::guildId) +
           sizeof(CharEnumData::charFlags) +
           sizeof(CharEnumData::firstLogin) +
           sizeof(CharEnumData::petDisplayId) +
           sizeof(CharEnumData::petLevel) +
           sizeof(CharEnumData::petFamily) +
           CHAR_ENUM_EQUIPMENT_SLOTS * (sizeof(CharEnumEquipmentSlot::displayInfoId) +
                                        sizeof(CharEnumEquipmentSlot::inventoryType)));
}

void WorldPackets::Character::CharEnumResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << uint8(characters.size());
    for (auto const& character : characters)
    {
        buffer << character.guid;
        buffer << character.name;
        buffer << character.race;
        buffer << character.class_;
        buffer << character.gender;
        buffer << character.skin;
        buffer << character.face;
        buffer << character.hairStyle;
        buffer << character.hairColor;
        buffer << character.facialHair;
        buffer << character.level;
        buffer << character.zone;
        buffer << character.map;
        buffer << character.x;
        buffer << character.y;
        buffer << character.z;
        buffer << character.guildId;
        buffer << character.charFlags;
        buffer << character.firstLogin;
        buffer << character.petDisplayId;
        buffer << character.petLevel;
        buffer << character.petFamily;
        for (auto const& slot : character.equipment)
        {
            buffer << slot.displayInfoId;
            buffer << slot.inventoryType;
        }
    }
}

size_t WorldPackets::Character::CharCreateResponse::EstimateFinalSize() const
{
    return sizeof(result);
}

void WorldPackets::Character::CharCreateResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << result;
}

size_t WorldPackets::Character::CharDeleteResponse::EstimateFinalSize() const
{
    return sizeof(result);
}

void WorldPackets::Character::CharDeleteResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << result;
}

size_t WorldPackets::Character::CharacterLoginFailed::EstimateFinalSize() const
{
    return sizeof(result);
}

void WorldPackets::Character::CharacterLoginFailed::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << result;
}

size_t WorldPackets::Character::LoginVerifyWorld::EstimateFinalSize() const
{
    return sizeof(location.mapId) +
           sizeof(location.x) +
           sizeof(location.y) +
           sizeof(location.z) +
           sizeof(location.o);
}

void WorldPackets::Character::LoginVerifyWorld::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << location.mapId;
    buffer << location.x;
    buffer << location.y;
    buffer << location.z;
    buffer << location.o;
}

size_t WorldPackets::Character::CharRenameResponse::EstimateFinalSize() const
{
    if (result != RESPONSE_SUCCESS)
        return sizeof(result);

    return sizeof(result) +
           sizeof(renamedCharacterGuid) +
           newName.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Character::CharRenameResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << result;
    if (result == RESPONSE_SUCCESS)
    {
        buffer << renamedCharacterGuid;
        buffer << newName;
    }
}

