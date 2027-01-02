#include "TradePackets.h"

#include "SharedDefines.h"

void WorldPackets::Trade::InitiateTrade::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> tradeTargetGuid;
}

void WorldPackets::Trade::SetTradeGold::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> gold;
}

void WorldPackets::Trade::SetTradeItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> tradeSlot;
    recv_data >> bag;
    recv_data >> slot;
}

void WorldPackets::Trade::ClearTradeItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> tradeSlot;
}

void WorldPackets::Trade::AcceptTrade::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> stateIndex;
}

size_t WorldPackets::Trade::TradeStatus::EstimateFinalSize() const
{
    switch (status)
    {
        case TRADE_STATUS_BEGIN_TRADE:
            return sizeof(status) +
                   sizeof(playerGuid);
        case TRADE_STATUS_CLOSE_WINDOW:
            return sizeof(status) +
                   sizeof(closeResult) +
                   sizeof(closeUnk) +
                   sizeof(closeItemLimitCategory);
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
        case TRADE_STATUS_ONLY_CONJURED:
            return sizeof(status) +
                   sizeof(slot);
#endif
        default:
            return sizeof(status);
    }
}

void WorldPackets::Trade::TradeStatus::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << status;
    switch (status)
    {
        case TRADE_STATUS_BEGIN_TRADE:
            buffer << playerGuid;
            break;
        case TRADE_STATUS_CLOSE_WINDOW:
            buffer << closeResult;
            buffer << closeUnk;
            buffer << closeItemLimitCategory;
            break;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
        case TRADE_STATUS_ONLY_CONJURED:
            buffer << slot;
            break;
#endif
        default:
            break;
    }
}

size_t WorldPackets::Trade::TradeStatusExtended::EstimateFinalSize() const
{
    return sizeof(uint8) + /*isTraderData*/
           sizeof(ownOfferCounter) +
           sizeof(stateIndex) +
           sizeof(money) +
           sizeof(spellId) +
           items.size() * (sizeof(TradeWindowItem::slot) +
                           sizeof(TradeWindowItem::itemId) +
                           sizeof(TradeWindowItem::displayId) +
                           sizeof(TradeWindowItem::stackCount) +
                           sizeof(TradeWindowItem::isWrapped) +
                           sizeof(TradeWindowItem::giftCreatorGuid) +
                           sizeof(TradeWindowItem::enchantmentId) +
                           sizeof(TradeWindowItem::creatorGuid) +
                           sizeof(TradeWindowItem::spellCharges) +
                           sizeof(TradeWindowItem::suffixFactor) +
                           sizeof(TradeWindowItem::randomPropertyId) +
                           sizeof(TradeWindowItem::lockId) +
                           sizeof(TradeWindowItem::maxDurability) +
                           sizeof(TradeWindowItem::durability));
}

void WorldPackets::Trade::TradeStatusExtended::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << uint8(isTraderData ? 1 : 0);
    buffer << ownOfferCounter;
    buffer << stateIndex;
    buffer << money;
    buffer << spellId;
    for (auto const& item : items)
    {
        buffer << item.slot;
        buffer << item.itemId;
        buffer << item.displayId;
        buffer << item.stackCount;
        buffer << item.isWrapped;
        buffer << item.giftCreatorGuid;
        buffer << item.enchantmentId;
        buffer << item.creatorGuid;
        buffer << item.spellCharges;
        buffer << item.suffixFactor;
        buffer << item.randomPropertyId;
        buffer << item.lockId;
        buffer << item.maxDurability;
        buffer << item.durability;
    }
}
