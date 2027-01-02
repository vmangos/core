#ifndef MANGOS_PACKETS_TRADE_H
#define MANGOS_PACKETS_TRADE_H

#include "Packet.h"
#include "ObjectGuid.h"
#include <vector>

namespace WorldPackets { namespace Trade
{
    class InitiateTrade final : public ClientPacket
    {
    public:
        ObjectGuid tradeTargetGuid;

        explicit InitiateTrade() : ClientPacket(CMSG_INITIATE_TRADE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SetTradeGold final : public ClientPacket
    {
    public:
        uint32 gold = 0;

        explicit SetTradeGold() : ClientPacket(CMSG_SET_TRADE_GOLD) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SetTradeItem final : public ClientPacket
    {
    public:
        uint8 tradeSlot = 0;
        uint8 bag = 0;
        uint8 slot = 0;

        explicit SetTradeItem() : ClientPacket(CMSG_SET_TRADE_ITEM) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ClearTradeItem final : public ClientPacket
    {
    public:
        uint8 tradeSlot = 0;

        explicit ClearTradeItem() : ClientPacket(CMSG_CLEAR_TRADE_ITEM) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class AcceptTrade final : public ClientPacket
    {
    public:
        // 1 from TRADE_STATUS_OPEN_WINDOW, then the state index of the last partner-side SMSG_TRADE_STATUS_EXTENDED
        uint32 stateIndex = 0;

        explicit AcceptTrade() : ClientPacket(CMSG_ACCEPT_TRADE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
    // --- Server Packets ---

    class TradeStatus final : public ServerPacket
    {
    public:
        uint32 status = 0;
        // BEGIN_TRADE: guid of the player initiating trade
        ObjectGuid playerGuid;
        // CLOSE_WINDOW extra fields
        uint32 closeResult = 0; // InventoryResult, the client prints its error message
        uint8 closeUnk = 0; // Read as bool, picks whose error is shown for three results: 
                            // EQUIP_ERR_BAG_FULL 0 = trade target's bag full 1 = own bag full
                            // EQUIP_ERR_CANT_CARRY_MORE_OF_THIS 0 = own, 1 = target's
                            // EQUIP_ERR_MISSING_REAGENT 0 = message, 1 = none
        uint32 closeItemLimitCategory = 0;
        // ONLY_CONJURED extra field, only sent since 1.12
        uint8 slot = 0;

        explicit TradeStatus() : ServerPacket(SMSG_TRADE_STATUS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct TradeWindowItem
    {
        uint8 slot = 0;
        uint32 itemId = 0;
        uint32 displayId = 0;
        uint32 stackCount = 0;
        uint32 isWrapped = 0; // hides the stats and shows the gift creator
        ObjectGuid giftCreatorGuid;
        uint32 enchantmentId = 0;
        ObjectGuid creatorGuid;
        int32 spellCharges = 0;
        uint32 suffixFactor = 0;
        int32 randomPropertyId = 0;
        uint32 lockId = 0;
        uint32 maxDurability = 0;
        uint32 durability = 0;
    };

    class TradeStatusExtended final : public ServerPacket
    {
    public:
        bool isTraderData = false;    // true = offer of the trade partner, false = own offer
        uint32 ownOfferCounter = 0;   // the client ignores the own offer if this is lower than its count of money and item changes
        uint32 stateIndex = 0;        // the one from the partner's offer is sent back in CMSG_ACCEPT_TRADE
        uint32 money = 0;
        uint32 spellId = 0;           // spell cast on the item in the lowest slot
        std::vector<TradeWindowItem> items; // no count is sent, the client reads until the end of the packet

        explicit TradeStatusExtended() : ServerPacket(SMSG_TRADE_STATUS_EXTENDED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

}} // namespace WorldPackets::Trade

#endif // MANGOS_PACKETS_TRADE_H
