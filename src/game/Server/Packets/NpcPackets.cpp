#include "NpcPackets.h"

#include "Util.h"

void WorldPackets::Npc::GossipHello::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> npcGuid;
}

void WorldPackets::Npc::NpcTextQuery::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> textID;
    recv_data >> guid;
}

void WorldPackets::Npc::TrainerList::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
}

void WorldPackets::Npc::TrainerBuySpell::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
    recv_data >> spellId;
}

void WorldPackets::Npc::BinderActivate::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> npcGuid;
}

void WorldPackets::Npc::BankerActivate::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
}

void WorldPackets::Npc::TabardVendorActivate::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
}

void WorldPackets::Npc::SpiritHealerActivate::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
}

void WorldPackets::Npc::RepairItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> npcGuid;
    recv_data >> itemGuid;
}

void WorldPackets::Npc::ListStabledPets::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> npcGuid;
}

void WorldPackets::Npc::StablePet::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> npcGuid;
}

void WorldPackets::Npc::UnstablePet::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> npcGuid;
    recv_data >> petNumber;
}

void WorldPackets::Npc::BuyStableSlot::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> npcGuid;
}

void WorldPackets::Npc::StableSwapPet::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> npcGuid;
    recv_data >> petNumber;
}

void WorldPackets::Npc::GossipSelectOption::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
    recv_data >> gossipListId;
    if (recv_data.rpos() < recv_data.size())
        recv_data >> code;
}

// --- Server Packets ---

size_t WorldPackets::Npc::GossipComplete::EstimateFinalSize() const
{
    return 0;
}

void WorldPackets::Npc::GossipComplete::AppendBodyTo(ByteBuffer& /*buffer*/) const
{
}

size_t WorldPackets::Npc::GossipMessage::EstimateFinalSize() const
{
    size_t size = sizeof(npcGuid) +
                  sizeof(textId) +
                  sizeof(uint32) + /*options count*/
                  sizeof(uint32);  /*quests count*/

    for (auto const& option : options)
    {
        size += sizeof(option.index) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
                sizeof(option.icon) +
                sizeof(uint8) + /*isCoded*/
#else
                sizeof(uint32) + /*icon*/
#endif
                option.message.size() + sizeof(char); /*null terminator*/
    }

    for (auto const& quest : quests)
    {
        size += sizeof(quest.questId) +
                sizeof(quest.icon) +
                sizeof(quest.level) +
                quest.title.size() + sizeof(char); /*null terminator*/
    }

    return size;
}

void WorldPackets::Npc::GossipMessage::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << npcGuid;
    buffer << textId;
    buffer << uint32(options.size());
    for (auto const& option : options)
    {
        buffer << option.index;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
        buffer << option.icon;
        buffer << uint8(option.isCoded ? 1 : 0);
#else
        buffer << uint32(option.icon);
#endif
        buffer << option.message;
    }
    buffer << uint32(quests.size());
    for (auto const& quest : quests)
    {
        buffer << quest.questId;
        buffer << quest.icon;
        buffer << quest.level;
        buffer << quest.title;
    }
}

size_t WorldPackets::Npc::GossipPoi::EstimateFinalSize() const
{
    return sizeof(flags) +
           sizeof(x) +
           sizeof(y) +
           sizeof(icon) +
           sizeof(data) +
           name.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Npc::GossipPoi::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << flags;
    buffer << x;
    buffer << y;
    buffer << icon;
    buffer << data;

    std::string shortName = name;
    utf8truncateBytes(shortName, 63);                       // client reads into 64 bytes, a longer name is shown empty
    buffer << shortName;
}

size_t WorldPackets::Npc::ShowBank::EstimateFinalSize() const
{
    return sizeof(bankerGuid);
}

void WorldPackets::Npc::ShowBank::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << bankerGuid;
}

size_t WorldPackets::Npc::ListStabledPetsResponse::EstimateFinalSize() const
{
    size_t size = sizeof(stableMasterGuid) +
                  sizeof(uint8) + /*pets count*/
                  sizeof(stableSlots);

    for (auto const& pet : pets)
    {
        size += sizeof(pet.petNumber) +
                sizeof(pet.creatureEntry) +
                sizeof(pet.level) +
                pet.name.size() + sizeof(char) + /*null terminator*/
                sizeof(pet.loyaltyLevel) +
                sizeof(pet.slot);
    }

    return size;
}

void WorldPackets::Npc::ListStabledPetsResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << stableMasterGuid;
    buffer << uint8(pets.size());
    buffer << stableSlots;
    for (auto const& pet : pets)
    {
        buffer << pet.petNumber;
        buffer << pet.creatureEntry;
        buffer << pet.level;
        buffer << pet.name;
        buffer << pet.loyaltyLevel;
        buffer << pet.slot;
    }
}

size_t WorldPackets::Npc::StableResult::EstimateFinalSize() const
{
    return sizeof(result);
}

void WorldPackets::Npc::StableResult::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << result;
}

size_t WorldPackets::Npc::TrainerListResponse::EstimateFinalSize() const
{
    return sizeof(trainerGuid) +
           sizeof(trainerType) +
           sizeof(uint32) + /*spells count*/
           spells.size() * (sizeof(TrainerListSpell::spellId) +
                            sizeof(TrainerListSpell::state) +
                            sizeof(TrainerListSpell::moneyCost) +
                            sizeof(TrainerListSpell::characterPointCost1) +
                            sizeof(TrainerListSpell::characterPointCost2) +
                            sizeof(TrainerListSpell::requiredLevel) +
                            sizeof(TrainerListSpell::requiredSkill) +
                            sizeof(TrainerListSpell::requiredSkillValue) +
                            sizeof(TrainerListSpell::requiredSpells)) +
           greeting.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Npc::TrainerListResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << trainerGuid;
    buffer << trainerType;
    buffer << uint32(spells.size());
    for (auto const& spell : spells)
    {
        buffer << spell.spellId;
        buffer << spell.state;
        buffer << spell.moneyCost;
        buffer << spell.characterPointCost1;
        buffer << spell.characterPointCost2;
        buffer << spell.requiredLevel;
        buffer << spell.requiredSkill;
        buffer << spell.requiredSkillValue;
        for (uint32 requiredSpell : spell.requiredSpells)
            buffer << requiredSpell;
    }
    buffer << greeting;
}

size_t WorldPackets::Npc::TrainerBuySucceeded::EstimateFinalSize() const
{
    return sizeof(trainerGuid) +
           sizeof(spellId);
}

void WorldPackets::Npc::TrainerBuySucceeded::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << trainerGuid;
    buffer << spellId;
}

size_t WorldPackets::Npc::TrainerBuyFailed::EstimateFinalSize() const
{
    return sizeof(trainerGuid) +
           sizeof(serviceId) +
           sizeof(errorCode);
}

void WorldPackets::Npc::TrainerBuyFailed::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << trainerGuid;
    buffer << serviceId;
    buffer << errorCode;
}

size_t WorldPackets::Npc::TabardVendorActivateResponse::EstimateFinalSize() const
{
    return sizeof(tabardVendorNpcGuid);
}

void WorldPackets::Npc::TabardVendorActivateResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << tabardVendorNpcGuid;
}

size_t WorldPackets::Npc::SpiritHealerConfirm::EstimateFinalSize() const
{
    return sizeof(spiritHealerGuid);
}

void WorldPackets::Npc::SpiritHealerConfirm::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << spiritHealerGuid;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
size_t WorldPackets::Npc::AreaSpiritHealerTime::EstimateFinalSize() const
{
    return sizeof(spiritHealerGuid) +
           sizeof(nextResurrectTime);
}

void WorldPackets::Npc::AreaSpiritHealerTime::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << spiritHealerGuid;
    buffer << nextResurrectTime;
}
#endif

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
size_t WorldPackets::Npc::BinderConfirm::EstimateFinalSize() const
{
    return sizeof(binderGuid);
}

void WorldPackets::Npc::BinderConfirm::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << binderGuid;
}
#endif
