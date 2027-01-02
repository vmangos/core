#include "ItemPackets.h"
#include "ItemDefines.h"
#include "ItemPrototype.h"
#include "ObjectMgr.h"
#include "SpellEntry.h"
#include "SpellMgr.h"

void WorldPackets::Item::QueryItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> itemEntry;
    recv_data >> itemGuid;
}

void WorldPackets::Item::ReadItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> bag;
    recv_data >> slot;
}

void WorldPackets::Item::AutoEquipItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> srcbag;
    recv_data >> srcslot;
}

void WorldPackets::Item::AutoStoreBagItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> srcbag;
    recv_data >> srcslot;
    recv_data >> dstbag;
}

void WorldPackets::Item::SwapItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> dstbag;
    recv_data >> dstslot;
    recv_data >> srcbag;
    recv_data >> srcslot;
}

void WorldPackets::Item::SwapInvItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> srcslot;
    recv_data >> dstslot;
}

void WorldPackets::Item::SplitItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> srcbag;
    recv_data >> srcslot;
    recv_data >> dstbag;
    recv_data >> dstslot;
    recv_data >> count;
}

void WorldPackets::Item::AutoEquipItemSlot::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> itemGuid;
    recv_data >> dstslot;
}

void WorldPackets::Item::DestroyItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    uint8 data1, data2, data3;
    recv_data >> bag;
    recv_data >> slot;
    recv_data >> count;
    recv_data >> data1;
    recv_data >> data2;
    recv_data >> data3;
}

void WorldPackets::Item::AutoBankItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> srcbag;
    recv_data >> srcslot;
}

void WorldPackets::Item::AutoStoreBankItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> srcbag;
    recv_data >> srcslot;
}

void WorldPackets::Item::SetAmmo::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> item;
}

void WorldPackets::Item::SellItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> vendorGuid;
    recv_data >> itemGuid;
    recv_data >> count;
}

void WorldPackets::Item::ListInventory::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
}

void WorldPackets::Item::BuyBankSlot::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
}

void WorldPackets::Item::BuyItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> vendorGuid;
    recv_data >> item;
    recv_data >> count;
    recv_data >> unk1;
}

void WorldPackets::Item::BuyItemInSlot::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> vendorGuid;
    recv_data >> item;
    recv_data >> bagGuid;
    recv_data >> bagslot;
    recv_data >> count;
}

void WorldPackets::Item::WrapItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> giftBag;
    recv_data >> giftSlot;
    recv_data >> itemBag;
    recv_data >> itemSlot;
}

void WorldPackets::Item::BuybackItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> vendorGuid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
    recv_data >> slot;
#endif
}

void WorldPackets::Item::DropItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> srcBag;
    recv_data >> srcSlot;
    recv_data >> x;
    recv_data >> y;
    recv_data >> z;
}

size_t WorldPackets::Item::BuyBankSlotResult::EstimateFinalSize() const
{
    return sizeof(result);
}

void WorldPackets::Item::BuyBankSlotResult::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << result;
}

size_t WorldPackets::Item::ItemNameQueryResponse::EstimateFinalSize() const
{
    return sizeof(itemId) +
           name.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Item::ItemNameQueryResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << itemId;
    buffer << name;
}

size_t WorldPackets::Item::ReadItemOk::EstimateFinalSize() const
{
    return sizeof(itemGuid);
}

void WorldPackets::Item::ReadItemOk::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << itemGuid;
}

size_t WorldPackets::Item::ReadItemFailed::EstimateFinalSize() const
{
    return sizeof(itemGuid) +
           sizeof(reason) +
          (reason == 1 ? sizeof(delay) : 0);
}

void WorldPackets::Item::ReadItemFailed::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << itemGuid;
    buffer << reason;
    if (reason == 1)
        buffer << delay;
}

size_t WorldPackets::Item::ItemTimeUpdate::EstimateFinalSize() const
{
    return sizeof(itemGuid) +
           sizeof(duration);
}

void WorldPackets::Item::ItemTimeUpdate::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << itemGuid;
    buffer << duration;
}

size_t WorldPackets::Item::ItemEnchantTimeUpdate::EstimateFinalSize() const
{
    return sizeof(itemGuid) +
           sizeof(slot) +
           sizeof(duration)
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
           + sizeof(playerGuid)
#endif
           ;
}

void WorldPackets::Item::ItemEnchantTimeUpdate::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << itemGuid;
    buffer << slot;
    buffer << duration;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
    buffer << playerGuid;
#endif
}

size_t WorldPackets::Item::OpenContainer::EstimateFinalSize() const
{
    return sizeof(itemGuid);
}

void WorldPackets::Item::OpenContainer::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << itemGuid;
}

size_t WorldPackets::Item::ListInventoryResponse::EstimateFinalSize() const
{
    return sizeof(vendorGuid) +
           sizeof(uint8) + /*items count*/
           sizeof(emptyReason) +
           items.size() * (sizeof(ListInventoryItem::index) +
                           sizeof(ListInventoryItem::itemId) +
                           sizeof(ListInventoryItem::displayId) +
                           sizeof(ListInventoryItem::currentStock) +
                           sizeof(ListInventoryItem::price) +
                           sizeof(ListInventoryItem::maxDurability) +
                           sizeof(ListInventoryItem::buyCount));
}

void WorldPackets::Item::ListInventoryResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << vendorGuid;
    buffer << uint8(items.size());
    if (items.empty())
    {
        buffer << emptyReason;
        return;
    }

    for (auto const& item : items)
    {
        buffer << item.index;
        buffer << item.itemId;
        buffer << item.displayId;
        buffer << item.currentStock;
        buffer << item.price;
        buffer << item.maxDurability;
        buffer << item.buyCount;
    }
}

size_t WorldPackets::Item::BuyFailed::EstimateFinalSize() const
{
    return sizeof(vendorGuid) +
           sizeof(vendorSlot) +
           sizeof(reason);
}

void WorldPackets::Item::BuyFailed::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << vendorGuid;
    buffer << vendorSlot;
    buffer << reason;
}

size_t WorldPackets::Item::SellItemResponse::EstimateFinalSize() const
{
    return sizeof(vendorGuid) +
           sizeof(itemGuid) +
           sizeof(reason);
}

void WorldPackets::Item::SellItemResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << vendorGuid;
    buffer << itemGuid;
    buffer << reason;
}

size_t WorldPackets::Item::BuyItemResponse::EstimateFinalSize() const
{
    return sizeof(vendorGuid) +
           sizeof(vendorSlot) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
           sizeof(purchaseCount) +
#endif
           sizeof(newCount);
}

void WorldPackets::Item::BuyItemResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << vendorGuid;
    buffer << vendorSlot;
    buffer << newCount;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    buffer << purchaseCount;
#endif
}

size_t WorldPackets::Item::InventoryChangeFailure::EstimateFinalSize() const
{
    if (reason == static_cast<uint8>(EQUIP_ERR_OK))
        return sizeof(reason);

    return sizeof(reason) +
           ((reason == static_cast<uint8>(EQUIP_ERR_CANT_EQUIP_LEVEL_I)) ? sizeof(requiredLevel) : 0) +
           sizeof(item1Guid) +
           sizeof(item2Guid) +
           sizeof(bagSlot);
}

void WorldPackets::Item::InventoryChangeFailure::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << reason;
    if (reason != static_cast<uint8>(EQUIP_ERR_OK))
    {
        if (reason == static_cast<uint8>(EQUIP_ERR_CANT_EQUIP_LEVEL_I))
            buffer << requiredLevel;
        buffer << item1Guid;
        buffer << item2Guid;
        buffer << bagSlot;
    }
}

size_t WorldPackets::Item::ItemPushResult::EstimateFinalSize() const
{
    return sizeof(playerGuid) +
           sizeof(received) +
           sizeof(created) +
           sizeof(showInChat) +
           sizeof(bagSlot) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
           sizeof(itemSlot) +
#endif
           sizeof(itemEntry) +
           sizeof(suffixFactor) +
           sizeof(randomPropertyId)
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
           + sizeof(count)
#endif
           ;
}

void WorldPackets::Item::ItemPushResult::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << playerGuid;
    buffer << received;
    buffer << created;
    buffer << showInChat;
    buffer << bagSlot;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
    buffer << itemSlot;
#endif
    buffer << itemEntry;
    buffer << suffixFactor;
    buffer << randomPropertyId;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
    buffer << count;
#endif
}

size_t WorldPackets::Item::ItemCooldown::EstimateFinalSize() const
{
    return sizeof(itemGuid) +
           sizeof(spellId);
}

void WorldPackets::Item::ItemCooldown::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << itemGuid;
    buffer << spellId;
}

size_t WorldPackets::Item::EnchantmentLog::EstimateFinalSize() const
{
    return sizeof(ownerGuid) +
           sizeof(casterGuid) +
           sizeof(itemEntry) +
           sizeof(spellId) +
           sizeof(uint8) /*showAffiliation*/;
}

void WorldPackets::Item::EnchantmentLog::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << ownerGuid;
    buffer << casterGuid;
    buffer << itemEntry;
    buffer << spellId;
    buffer << uint8(showAffiliation ? 1 : 0);
}

static size_t EstimateItemInfoSize(nonstd::expected<ItemPrototype const*, uint32> const& maybeItemPrototype)
{
    if (!maybeItemPrototype.has_value())
        return sizeof(uint32);

    // Only an estimate, the localized strings may have a different length.
    ItemPrototype const* itemPrototype = maybeItemPrototype.value();

    return sizeof(ItemPrototype::ItemId) +
           sizeof(ItemPrototype::Class) +
           sizeof(ItemPrototype::SubClass) +
           strlen(itemPrototype->Name1) + sizeof(char) + /*null terminator*/
           sizeof(char) + /*name2*/
           sizeof(char) + /*name3*/
           sizeof(char) + /*name4*/
           sizeof(ItemPrototype::DisplayInfoID) +
           sizeof(ItemPrototype::Quality) +
           sizeof(ItemPrototype::Flags) +
           sizeof(ItemPrototype::BuyPrice) +
           sizeof(ItemPrototype::SellPrice) +
           sizeof(ItemPrototype::InventoryType) +
           sizeof(ItemPrototype::AllowableClass) +
           sizeof(ItemPrototype::AllowableRace) +
           sizeof(ItemPrototype::ItemLevel) +
           sizeof(ItemPrototype::RequiredLevel) +
           sizeof(ItemPrototype::RequiredSkill) +
           sizeof(ItemPrototype::RequiredSkillRank) +
           sizeof(ItemPrototype::RequiredSpell) +
           sizeof(ItemPrototype::RequiredHonorRank) +
           sizeof(ItemPrototype::RequiredCityRank) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
           sizeof(ItemPrototype::RequiredReputationFaction) +
           sizeof(ItemPrototype::RequiredReputationRank) +
#endif
           sizeof(ItemPrototype::MaxCount) +
           sizeof(ItemPrototype::Stackable) +
           sizeof(ItemPrototype::ContainerSlots) +
           sizeof(ItemPrototype::ItemStat) +
           sizeof(ItemPrototype::Damage) +
           sizeof(ItemPrototype::Armor) +
           sizeof(ItemPrototype::HolyRes) +
           sizeof(ItemPrototype::FireRes) +
           sizeof(ItemPrototype::NatureRes) +
           sizeof(ItemPrototype::FrostRes) +
           sizeof(ItemPrototype::ShadowRes) +
           sizeof(ItemPrototype::ArcaneRes) +
           sizeof(ItemPrototype::Delay) +
           sizeof(ItemPrototype::AmmoType) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
           sizeof(ItemPrototype::RangedModRange) +
#endif
           sizeof(ItemPrototype::Spells) +
           sizeof(ItemPrototype::Bonding) +
           strlen(itemPrototype->Description) + sizeof(char) + /*null terminator*/
           sizeof(ItemPrototype::PageText) +
           sizeof(ItemPrototype::LanguageID) +
           sizeof(ItemPrototype::PageMaterial) +
           sizeof(ItemPrototype::StartQuest) +
           sizeof(ItemPrototype::LockID) +
           sizeof(ItemPrototype::Material) +
           sizeof(ItemPrototype::Sheath) +
           sizeof(ItemPrototype::RandomProperty) +
           sizeof(ItemPrototype::Block) +
           sizeof(ItemPrototype::ItemSet) +
           sizeof(ItemPrototype::MaxDurability) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
           sizeof(ItemPrototype::Area) +
#endif
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
           sizeof(ItemPrototype::Map) +
#endif
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
           sizeof(ItemPrototype::BagFamily) +
#endif
           0;
}

static void AppendItemInfo(ByteBuffer& buffer, nonstd::expected<ItemPrototype const*, uint32> const& maybeItemPrototype, int sessionDbLocaleIndex)
{
    if (!maybeItemPrototype.has_value())
    {
        uint32 const entry = maybeItemPrototype.error();
        buffer << (entry | 0x80000000);
        return;
    }

    ItemPrototype const* itemPrototype = maybeItemPrototype.value();
    char const* name = itemPrototype->Name1;
    char const* description = itemPrototype->Description;

    int const locIdx = sessionDbLocaleIndex;
    if (locIdx >= 0)
    {
        if (ItemLocale const* itemLocale = sObjectMgr.GetItemLocale(itemPrototype->ItemId))
        {
            if (itemLocale->Name.size() > static_cast<size_t>(locIdx) && !itemLocale->Name[locIdx].empty())
                name = itemLocale->Name[locIdx].c_str();
            if (itemLocale->Description.size() > static_cast<size_t>(locIdx) && !itemLocale->Description[locIdx].empty())
                description = itemLocale->Description[locIdx].c_str();
        }
    }

    buffer << itemPrototype->ItemId;
    buffer << itemPrototype->Class;
    // client known only 0 subclass (and 1-2 obsolute subclasses)
    buffer << (itemPrototype->Class == ITEM_CLASS_CONSUMABLE ? uint32(0) : itemPrototype->SubClass);
    buffer << name; // max length of any of 4 names: 256 bytes
    buffer << ""; // name2
    buffer << ""; // name3
    buffer << ""; // name4
    buffer << itemPrototype->DisplayInfoID;
    buffer << itemPrototype->Quality;
    buffer << itemPrototype->Flags;
    buffer << itemPrototype->BuyPrice;
    buffer << itemPrototype->SellPrice;
    buffer << itemPrototype->InventoryType;
    buffer << itemPrototype->AllowableClass;
    buffer << itemPrototype->AllowableRace;
    buffer << itemPrototype->ItemLevel;
    buffer << itemPrototype->RequiredLevel;
    buffer << itemPrototype->RequiredSkill;
    buffer << itemPrototype->RequiredSkillRank;
    buffer << itemPrototype->RequiredSpell;
    buffer << itemPrototype->RequiredHonorRank;
    buffer << itemPrototype->RequiredCityRank;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    buffer << itemPrototype->RequiredReputationFaction;
    buffer << (itemPrototype->RequiredReputationFaction > 0 ? itemPrototype->RequiredReputationRank : uint32(0)); // send value only if reputation faction id setted (needed for some items)
#endif
    buffer << itemPrototype->MaxCount;
    buffer << itemPrototype->Stackable;
    buffer << itemPrototype->ContainerSlots;
    for (auto const& stat : itemPrototype->ItemStat)
    {
        buffer << stat.ItemStatType;
        buffer << stat.ItemStatValue;
    }
    for (auto const& damage : itemPrototype->Damage)
    {
        buffer << damage.DamageMin;
        buffer << damage.DamageMax;
        buffer << damage.DamageType;
    }
    buffer << itemPrototype->Armor;
    buffer << itemPrototype->HolyRes;
    buffer << itemPrototype->FireRes;
    buffer << itemPrototype->NatureRes;
    buffer << itemPrototype->FrostRes;
    buffer << itemPrototype->ShadowRes;
    buffer << itemPrototype->ArcaneRes;
    buffer << itemPrototype->Delay;
    buffer << itemPrototype->AmmoType;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    buffer << itemPrototype->RangedModRange;
#endif
    for (auto const& itemSpell : itemPrototype->Spells)
    {
        // send DBC data for cooldowns in same way as it used in Spell::SendSpellCooldown
        // use `item_template` or if not set then only use spell cooldowns
        if (SpellEntry const* spellEntry = sSpellMgr.GetSpellEntry(itemSpell.SpellId))
        {
            buffer << itemSpell.SpellId;
            buffer << itemSpell.SpellTrigger;

            // let the database control the sign here.  negative means that the item should be consumed once the charges are consumed.
            buffer << itemSpell.SpellCharges;

            if (itemSpell.SpellCooldown >= 0 || itemSpell.SpellCategoryCooldown >= 0)
            {
                buffer << uint32(itemSpell.SpellCooldown);
                buffer << uint32(itemSpell.SpellCategory);
                buffer << uint32(itemSpell.SpellCategoryCooldown);
            }
            else
            {
                buffer << uint32(spellEntry->RecoveryTime);
                buffer << uint32(spellEntry->Category);
                buffer << uint32(spellEntry->CategoryRecoveryTime);
            }
        }
        else
        {
            buffer << uint32(0);
            buffer << uint32(0);
            buffer << uint32(0);
            buffer << uint32(-1);
            buffer << uint32(0);
            buffer << uint32(-1);
        }
    }
    buffer << itemPrototype->Bonding;
    buffer << description;
    buffer << itemPrototype->PageText;
    buffer << itemPrototype->LanguageID;
    buffer << itemPrototype->PageMaterial;
    buffer << itemPrototype->StartQuest;
    buffer << itemPrototype->LockID;
    buffer << itemPrototype->Material;
    buffer << itemPrototype->Sheath;
    buffer << itemPrototype->RandomProperty;
    buffer << itemPrototype->Block;
    buffer << itemPrototype->ItemSet;
    buffer << itemPrototype->MaxDurability;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    buffer << itemPrototype->Area;
#endif
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
    buffer << itemPrototype->Map;
#endif
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    buffer << itemPrototype->BagFamily;
#endif
}

size_t WorldPackets::Item::ItemQuerySingleResponse::EstimateFinalSize() const
{
    return EstimateItemInfoSize(maybeItemPrototype);
}

void WorldPackets::Item::ItemQuerySingleResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    AppendItemInfo(buffer, maybeItemPrototype, sessionDbLocaleIndex);
}

size_t WorldPackets::Item::ItemQueryMultipleResponse::EstimateFinalSize() const
{
    size_t size = sizeof(uint8); /*items count*/
    for (auto const& item : items)
        size += EstimateItemInfoSize(item);
    return size;
}

void WorldPackets::Item::ItemQueryMultipleResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << uint8(items.size());
    for (auto const& item : items)
        AppendItemInfo(buffer, item, sessionDbLocaleIndex);
}
