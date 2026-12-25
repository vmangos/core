#ifndef MANGOS_PACKETS_NPC_H
#define MANGOS_PACKETS_NPC_H

#include "Packet.h"
#include "ObjectGuid.h"
#include <array>
#include <string>
#include <vector>

namespace WorldPackets { namespace Npc
{
    class GossipHello final : public ClientPacket
    {
    public:
        ObjectGuid npcGuid;

        explicit GossipHello() : ClientPacket(CMSG_GOSSIP_HELLO) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class NpcTextQuery final : public ClientPacket
    {
    public:
        uint32 textID = 0;
        ObjectGuid guid;

        explicit NpcTextQuery() : ClientPacket(CMSG_NPC_TEXT_QUERY) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class TrainerList final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit TrainerList() : ClientPacket(CMSG_TRAINER_LIST) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class TrainerBuySpell final : public ClientPacket
    {
    public:
        ObjectGuid guid;
        uint32 spellId = 0;

        explicit TrainerBuySpell() : ClientPacket(CMSG_TRAINER_BUY_SPELL) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class BinderActivate final : public ClientPacket
    {
    public:
        ObjectGuid npcGuid;

        explicit BinderActivate() : ClientPacket(CMSG_BINDER_ACTIVATE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class BankerActivate final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit BankerActivate() : ClientPacket(CMSG_BANKER_ACTIVATE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class TabardVendorActivate final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit TabardVendorActivate() : ClientPacket(MSG_TABARDVENDOR_ACTIVATE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SpiritHealerActivate final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit SpiritHealerActivate() : ClientPacket(CMSG_SPIRIT_HEALER_ACTIVATE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class RepairItem final : public ClientPacket
    {
    public:
        ObjectGuid npcGuid;
        ObjectGuid itemGuid;

        explicit RepairItem() : ClientPacket(CMSG_REPAIR_ITEM) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ListStabledPets final : public ClientPacket
    {
    public:
        ObjectGuid npcGuid;

        explicit ListStabledPets() : ClientPacket(MSG_LIST_STABLED_PETS) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class StablePet final : public ClientPacket
    {
    public:
        ObjectGuid npcGuid;

        explicit StablePet() : ClientPacket(CMSG_STABLE_PET) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class UnstablePet final : public ClientPacket
    {
    public:
        ObjectGuid npcGuid;
        uint32 petNumber = 0;

        explicit UnstablePet() : ClientPacket(CMSG_UNSTABLE_PET) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class BuyStableSlot final : public ClientPacket
    {
    public:
        ObjectGuid npcGuid;

        explicit BuyStableSlot() : ClientPacket(CMSG_BUY_STABLE_SLOT) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class StableSwapPet final : public ClientPacket
    {
    public:
        ObjectGuid npcGuid;
        uint32 petNumber = 0;

        explicit StableSwapPet() : ClientPacket(CMSG_STABLE_SWAP_PET) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class GossipSelectOption final : public ClientPacket
    {
    public:
        ObjectGuid  guid;
        uint32      gossipListId = 0;
        std::string code;

        explicit GossipSelectOption() : ClientPacket(CMSG_GOSSIP_SELECT_OPTION) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
    // --- Server Packets ---

    class GossipComplete final : public ServerPacket
    {
    public:
        explicit GossipComplete() : ServerPacket(SMSG_GOSSIP_COMPLETE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct GossipMessageOption
    {
        uint32 index = 0;
        uint8 icon = 0;
        bool isCoded = false; // shows a popup box to enter a password, only sent after 1.5.1
        std::string message;  // max 0x800 bytes in the client, including null terminator
    };

    struct GossipMessageQuest
    {
        uint32 questId = 0;
        uint32 icon = 0;
        uint32 level = 0;
        std::string title; // max 0x200 bytes in the client, including null terminator
    };

    class GossipMessage final : public ServerPacket
    {
    public:
        ObjectGuid npcGuid; // can also be a game object or an item
        uint32 textId = 0;
        std::vector<GossipMessageOption> options; // max 15 in the client
        std::vector<GossipMessageQuest> quests;   // max 32 in the client

        explicit GossipMessage() : ServerPacket(SMSG_GOSSIP_MESSAGE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class GossipPoi final : public ServerPacket
    {
    public:
        uint32 flags = 0;
        float x = 0.0f;
        float y = 0.0f;
        uint32 icon = 0;
        uint32 data = 0;  // importance
        std::string name; // max 0x40 bytes in the client, including null terminator

        explicit GossipPoi() : ServerPacket(SMSG_GOSSIP_POI) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ShowBank final : public ServerPacket
    {
    public:
        ObjectGuid bankerGuid;

        explicit ShowBank() : ServerPacket(SMSG_SHOW_BANK) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct StabledPet
    {
        uint32 petNumber = 0;
        uint32 creatureEntry = 0;
        uint32 level = 0;
        std::string name; // max 0x50 bytes in the client, including null terminator
        uint32 loyaltyLevel = 0;
        uint8 slot = 0; // 1 = current pet, 2 and higher = stable slots
    };

    class ListStabledPetsResponse final : public ServerPacket
    {
    public:
        ObjectGuid stableMasterGuid;
        uint8 stableSlots = 0; // number of bought slots
        std::vector<StabledPet> pets;

        explicit ListStabledPetsResponse() : ServerPacket(MSG_LIST_STABLED_PETS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class StableResult final : public ServerPacket
    {
    public:
        uint8 result = 0;

        explicit StableResult() : ServerPacket(SMSG_STABLE_RESULT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct TrainerListSpell
    {
        uint32 spellId = 0;
        uint8 state = 0; // 0 = available, 1 = unavailable, 2 = already known
        uint32 moneyCost = 0;
        uint32 characterPointCost1 = 0;
        uint32 characterPointCost2 = 0; // learning is confirmed in a dialog if set
        uint8 requiredLevel = 0;
        uint32 requiredSkill = 0;
        uint32 requiredSkillValue = 0;
        std::array<uint32, 3> requiredSpells = {}; // 0 if unused
    };

    class TrainerListResponse final : public ServerPacket
    {
    public:
        ObjectGuid trainerGuid;
        uint32 trainerType = 0;
        std::vector<TrainerListSpell> spells;
        std::string greeting; // max 0x200 bytes in the client, including null terminator

        explicit TrainerListResponse() : ServerPacket(SMSG_TRAINER_LIST) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class TrainerBuySucceeded final : public ServerPacket
    {
    public:
        ObjectGuid trainerGuid;
        uint32 spellId = 0;

        explicit TrainerBuySucceeded() : ServerPacket(SMSG_TRAINER_BUY_SUCCEEDED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class TrainerBuyFailed final : public ServerPacket
    {
    public:
        ObjectGuid trainerGuid;
        uint32 serviceId = 0;
        uint32 errorCode = 0;

        explicit TrainerBuyFailed() : ServerPacket(SMSG_TRAINER_BUY_FAILED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class TabardVendorActivateResponse final : public ServerPacket
    {
    public:
        ObjectGuid tabardVendorNpcGuid;

        explicit TabardVendorActivateResponse() : ServerPacket(MSG_TABARDVENDOR_ACTIVATE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpiritHealerConfirm final : public ServerPacket
    {
    public:
        ObjectGuid spiritHealerGuid;

        explicit SpiritHealerConfirm() : ServerPacket(SMSG_SPIRIT_HEALER_CONFIRM) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
    class AreaSpiritHealerTime final : public ServerPacket
    {
    public:
        ObjectGuid spiritHealerGuid;
        uint32 nextResurrectTime = 0; // time in ms until next resurrection

        explicit AreaSpiritHealerTime() : ServerPacket(SMSG_AREA_SPIRIT_HEALER_TIME) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    class BinderConfirm final : public ServerPacket
    {
    public:
        ObjectGuid binderGuid; // guid of the innkeeper or binder

        explicit BinderConfirm() : ServerPacket(SMSG_BINDER_CONFIRM) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

}} // namespace WorldPackets::Npc

#endif // MANGOS_PACKETS_NPC_H
