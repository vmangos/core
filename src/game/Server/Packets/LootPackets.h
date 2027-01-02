#ifndef MANGOS_PACKETS_LOOT_H
#define MANGOS_PACKETS_LOOT_H

#include "Packet.h"
#include "ObjectGuid.h"
#include "SharedDefines.h"

#include <string>
#include <vector>

struct LootItem;

namespace WorldPackets { namespace Loot
{
    class AutoStoreLootItem final : public ClientPacket
    {
    public:
        uint8 lootSlot;

        explicit AutoStoreLootItem() : ClientPacket(CMSG_AUTOSTORE_LOOT_ITEM), lootSlot(0) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class LootUnit final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit LootUnit() : ClientPacket(CMSG_LOOT) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class LootRelease final : public ClientPacket
    {
    public:
        ObjectGuid guid; // not used by server (uses internally stored guid instead)

        explicit LootRelease() : ClientPacket(CMSG_LOOT_RELEASE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class LootRoll final : public ClientPacket
    {
    public:
        ObjectGuid lootedTarget;
        uint32 itemSlot = 0;
        uint8 rollType = 0;

        explicit LootRoll() : ClientPacket(CMSG_LOOT_ROLL) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class LootMasterGive final : public ClientPacket
    {
    public:
        ObjectGuid lootGuid;
        uint8 slotId = 0;
        ObjectGuid playerGuid;

        explicit LootMasterGive() : ClientPacket(CMSG_LOOT_MASTER_GIVE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class StoreLootInSlot final : public ClientPacket
    {
    public:
        uint8 dstBag = 0;
        uint8 dstSlot = 0;
        uint8 lootSlot = 0;

        explicit StoreLootInSlot() : ClientPacket(CMSG_STORE_LOOT_IN_SLOT) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class AutoStoreGroundItem final : public ClientPacket
    {
    public:
        ObjectGuid itemGuid;

        explicit AutoStoreGroundItem() : ClientPacket(CMSG_AUTOSTORE_GROUND_ITEM) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_9_4
    class SplitMoney final : public ClientPacket
    {
    public:
        uint32 amount = 0;

        explicit SplitMoney() : ClientPacket(MSG_SPLIT_MONEY) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
#endif

    // --- Server Packets ---

    class LootClearMoney final : public ServerPacket
    {
    public:
        explicit LootClearMoney() : ServerPacket(SMSG_LOOT_CLEAR_MONEY) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LootMoneyNotify final : public ServerPacket
    {
    public:
        uint32 amount = 0;

        explicit LootMoneyNotify() : ServerPacket(SMSG_LOOT_MONEY_NOTIFY) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LootStartRoll final : public ServerPacket
    {
    public:
        ObjectGuid lootedTargetGuid;         // creature guid being looted
        uint32 itemSlot = 0;                 // item slot in loot
        uint32 itemEntryId = 0;              // the itemEntryId for the item that shall be rolled for
        uint32 randomSuffix = 0;             // randomSuffix - not used
        uint32 itemRandomPropId = 0;         // item random property ID
        uint32 countdownTime = 0;            // the countdown time to choose "need" or "greed", only sent since 1.3

        explicit LootStartRoll() : ServerPacket(SMSG_LOOT_START_ROLL) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LootRollResponse final : public ServerPacket
    {
    public:
        ObjectGuid lootedTargetGuid;         // creature guid being looted
        uint32 itemSlot = 0;
        ObjectGuid rollerGuid;               // the player who rolled
        uint32 itemEntryId = 0;              // the itemEntryId for the item that shall be rolled for
        uint32 randomSuffix = 0;             // randomSuffix - not used
        uint32 itemRandomPropId = 0;         // Item random property ID
        uint8 rollNumber = 0;                // 0: "Need for..." > 127: "you passed on..."
        uint8 rollType = 0;                  // 0: need, 1: need roll, 2: greed roll, only sent since 1.7

        explicit LootRollResponse() : ServerPacket(SMSG_LOOT_ROLL) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LootRollWon final : public ServerPacket
    {
    public:
        ObjectGuid lootedTargetGuid;         // creature guid being looted
        uint32 itemSlot = 0;                 // item slot in loot
        uint32 itemEntryId = 0;              // the itemEntryId for the item that shall be rolled for
        uint32 randomSuffix = 0;             // randomSuffix - not used
        uint32 itemRandomPropId = 0;         // Item random property
        ObjectGuid winnerGuid;               // guid of the player who won
        uint8 rollNumber = 0;                // rollnumber related to SMSG_LOOT_ROLL, only sent since 1.9
        uint8 rollType = 0;                  // Rolltype related to SMSG_LOOT_ROLL, only sent since 1.9

        explicit LootRollWon() : ServerPacket(SMSG_LOOT_ROLL_WON) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LootAllPassed final : public ServerPacket
    {
    public:
        ObjectGuid lootedTargetGuid;         // creature guid being looted
        uint32 itemSlot = 0;                 // item slot in loot
        uint32 itemEntryId = 0;              // The itemEntryId for the item that shall be rolled for
        uint32 itemRandomPropId = 0;         // Item random property ID
        uint32 randomSuffixId = 0;           // Item random suffix ID - not used

        explicit LootAllPassed() : ServerPacket(SMSG_LOOT_ALL_PASSED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LootReleaseResponse final : public ServerPacket
    {
    public:
        ObjectGuid lootedGuid; // guid of the looted target
        uint8 result = 1;      // always 1

        explicit LootReleaseResponse() : ServerPacket(SMSG_LOOT_RELEASE_RESPONSE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LootRemoved final : public ServerPacket
    {
    public:
        uint8 lootSlot = 0; // slot of the removed loot item

        explicit LootRemoved() : ServerPacket(SMSG_LOOT_REMOVED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LootResponse final : public ServerPacket
    {
    public:
        struct LootSlotItem
        {
            uint8 idx = 0;
            uint32 itemId = 0;
            uint32 count = 0;
            uint32 displayId = 0;
            uint32 unk = 0; // client only uses it as the 4th number of the GetLootSlotLink item link
            uint32 randomPropertyId = 0;
            uint8 slotType = 0;
        };

        ObjectGuid lootedGuid; // guid of the looted target
        uint8 lootType = 0;
        uint8 lootError = 0;
        uint32 gold = 0;
        std::vector<LootSlotItem> items;
        void AddItem(uint8 idx, LootItem const& item, uint8 slotType);

        explicit LootResponse() : ServerPacket(SMSG_LOOT_RESPONSE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LootItemNotify final : public ServerPacket
    {
    public:
        ObjectGuid guid; // the client reads the whole packet but uses nothing of it, so the meaning of the fields is unknown
        uint8 unk1 = 0;
        uint8 unk2 = 0;
        uint32 unk3 = 0;
        std::string unk4; // client reads at most 64 bytes, including null terminator

        explicit LootItemNotify() : ServerPacket(SMSG_LOOT_ITEM_NOTIFY) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_9_4
    class SplitMoneyNotify final : public ServerPacket
    {
    public:
        ObjectGuid playerGuid; // player who split the money
        uint32 amount = 0;
        uint32 amountPerPlayer = 0;

        explicit SplitMoneyNotify() : ServerPacket(MSG_SPLIT_MONEY) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

}} // namespace WorldPackets::Loot

#endif // MANGOS_PACKETS_LOOT_H
