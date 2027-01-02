#include "SpellPackets.h"
#include "Spells/Spell.h"
#include "SpellDefines.h"
#include "SpellAuraDefines.h"

void WorldPackets::Spell::CastSpell::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> spellId;
    recv_data >> targets;
}

void WorldPackets::Spell::UseItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> bagIndex;
    recv_data >> slot;
    recv_data >> spellSlot;
    recv_data >> targets;
}

void WorldPackets::Spell::OpenItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> bagIndex;
    recv_data >> slot;
}

void WorldPackets::Spell::CancelCast::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> spellId;
}

void WorldPackets::Spell::CancelAura::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> spellId;
}

void WorldPackets::Spell::CancelChanneling::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> spellId;
}

size_t WorldPackets::Spell::CastResult::EstimateFinalSize() const
{
    if (result != static_cast<uint8>(SPELL_RESULT_STATUS_FAIL))
        return sizeof(spellId) +
               sizeof(result);

    return sizeof(spellId) +
           sizeof(result) +
           sizeof(failureReason) +
           ((failureArg1 || failureArg2) ? sizeof(uint32) : 0) +
           (failureArg2 ? sizeof(uint32) : 0);
}

void WorldPackets::Spell::CastResult::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << spellId;
    buffer << result;
    if (result == static_cast<uint8>(SPELL_RESULT_STATUS_FAIL))
    {
        buffer << failureReason;
        if (failureArg1 || failureArg2)
            buffer << failureArg1.value_or(0);
        if (failureArg2)
            buffer << *failureArg2;
    }
}

size_t WorldPackets::Spell::PlaySpellVisual::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
           sizeof(spellVisualId);
}

void WorldPackets::Spell::PlaySpellVisual::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
    buffer << spellVisualId;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
size_t WorldPackets::Spell::PlaySpellImpact::EstimateFinalSize() const
{
    return sizeof(targetGuid) +
           sizeof(spellVisualId);
}

void WorldPackets::Spell::PlaySpellImpact::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << targetGuid;
    buffer << spellVisualId;
}
#endif

size_t WorldPackets::Spell::SpellLogMiss::EstimateFinalSize() const
{
    return sizeof(spellId) +
           sizeof(casterGuid) +
           sizeof(uint8) + /*useExtendedInfo*/
           sizeof(uint32) + /*miss entries count*/
           missEntries.size() * (sizeof(SpellLogMissEntry::targetGuid) +
                                 sizeof(uint8) /*miss info*/);
}

void WorldPackets::Spell::SpellLogMiss::AppendBodyTo(ByteBuffer& buffer) const
{
    bool constexpr useExtendedInfo = false; // Seems unused in client

    buffer << spellId;
    buffer << casterGuid;
    buffer << useExtendedInfo;
    buffer << static_cast<uint32>(missEntries.size());
    for (auto const& entry : missEntries)
    {
        buffer << entry.targetGuid;
        buffer << static_cast<uint8>(entry.missInfo);
        if (useExtendedInfo)
        {
            buffer << 0.0f;
            buffer << 0.0f;
        }
    }
}

#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_5_1
size_t WorldPackets::Spell::SpellReflect::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
           sizeof(targetGuid) +
           sizeof(spellId);
}

void WorldPackets::Spell::SpellReflect::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
    buffer << targetGuid;
    buffer << spellId;
}
#endif

size_t WorldPackets::Spell::ProcResist::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
           sizeof(targetGuid) +
           sizeof(spellId) +
           sizeof(uint8) +
          (rollInfo.has_value() ? sizeof(RollInfo) : 0);
}

void WorldPackets::Spell::ProcResist::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
    buffer << targetGuid;
    buffer << spellId;
    buffer << uint8(rollInfo.has_value());
    if (rollInfo.has_value())
    {
        buffer << rollInfo->rolled;
        buffer << rollInfo->needed;
    }
}

size_t WorldPackets::Spell::SpellOrDamageImmune::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
           sizeof(targetGuid) +
           sizeof(spellId) +
           sizeof(isPeriodic);
}

void WorldPackets::Spell::SpellOrDamageImmune::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
    buffer << targetGuid;
    buffer << spellId;
    buffer << isPeriodic;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
size_t WorldPackets::Spell::SpellHealLog::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(targetGuid) + /*packed*/
           sizeof(uint8) + sizeof(healerGuid) + /*packed*/
           sizeof(spellId) +
           sizeof(healAmount) +
           sizeof(uint8) /*isCritical*/;
}

void WorldPackets::Spell::SpellHealLog::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << targetGuid.WriteAsPacked();
    buffer << healerGuid.WriteAsPacked();
    buffer << spellId;
    buffer << healAmount;
    buffer << isCritical;
}

size_t WorldPackets::Spell::SpellEnergizeLog::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(targetGuid) + /*packed*/
           sizeof(uint8) + sizeof(casterGuid) + /*packed*/
           sizeof(spellId) +
           sizeof(powerType) +
           sizeof(amount);
}

void WorldPackets::Spell::SpellEnergizeLog::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << targetGuid.WriteAsPacked();
    buffer << casterGuid.WriteAsPacked();
    buffer << spellId;
    buffer << powerType;
    buffer << amount;
}
#endif

size_t WorldPackets::Spell::SpellNonMeleeDamageLog::EstimateFinalSize() const
{
    size_t size = sizeof(uint8) + sizeof(targetGuid) + /*packed*/
                  sizeof(uint8) + sizeof(attackerGuid) + /*packed*/
                  sizeof(spellId) +
                  sizeof(damage) +
                  sizeof(school) +
                  sizeof(absorbedDamage) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
                  sizeof(resist) +
#endif
                  sizeof(uint8) + /*periodicLog*/
                  sizeof(uint8) + /*unused*/
                  sizeof(blocked) +
                  sizeof(hitTypeFlags) +
                  sizeof(uint8) /*extended data present*/;

    if (extendedData.has_value())
    {
        if (hitTypeFlags & SPELL_HIT_TYPE_CRIT_DEBUG)
            size += sizeof(ExtendedData::critRoll) +
                    sizeof(ExtendedData::critNeeded);
        if (hitTypeFlags & SPELL_HIT_TYPE_HIT_DEBUG)
            size += sizeof(ExtendedData::hitRoll) +
                    sizeof(ExtendedData::hitNeeded);
    }

    return size;
}

void WorldPackets::Spell::SpellNonMeleeDamageLog::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << targetGuid.WriteAsPackedClientBuildAware();
    buffer << attackerGuid.WriteAsPackedClientBuildAware();
    buffer << spellId;
    buffer << damage;
    buffer << school;
    buffer << absorbedDamage;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
    buffer << resist;
#endif
    buffer << periodicLog;
    buffer << unused;
    buffer << blocked;
    buffer << hitTypeFlags;
    buffer << uint8(extendedData.has_value());

    if (extendedData.has_value())
    {
        if (hitTypeFlags & SPELL_HIT_TYPE_CRIT_DEBUG)
        {
            buffer << extendedData->critRoll;
            buffer << extendedData->critNeeded;
        }
        if (hitTypeFlags & SPELL_HIT_TYPE_HIT_DEBUG)
        {
            buffer << extendedData->hitRoll;
            buffer << extendedData->hitNeeded;
        }
    }
}

size_t WorldPackets::Spell::SpellCooldown::EstimateFinalSize() const
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
    return sizeof(casterGuid) +
           cooldownEntries.size() * (sizeof(SpellCooldownEntry::spellId) +
                                     sizeof(SpellCooldownEntry::cooldown));
#else
    return sizeof(SpellCooldownEntry::spellId) +
           sizeof(casterGuid) +
           sizeof(SpellCooldownEntry::cooldown);
#endif
}

void WorldPackets::Spell::SpellCooldown::AppendBodyTo(ByteBuffer& buffer) const
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
    buffer << casterGuid;
    for (auto const& cooldownEntry : cooldownEntries)
    {
        buffer << cooldownEntry.spellId;
        buffer << cooldownEntry.cooldown;
    }
#else
    buffer << cooldownEntry.spellId;
    buffer << casterGuid;
    buffer << cooldownEntry.cooldown;
#endif
}

size_t WorldPackets::Spell::ClearCooldown::EstimateFinalSize() const
{
    return sizeof(spellId) +
           sizeof(targetGuid);
}

void WorldPackets::Spell::ClearCooldown::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << spellId;
    buffer << targetGuid;
}

size_t WorldPackets::Spell::CooldownCheat::EstimateFinalSize() const
{
    return sizeof(targetGuid);
}

void WorldPackets::Spell::CooldownCheat::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << targetGuid;
}

size_t WorldPackets::Spell::CooldownEvent::EstimateFinalSize() const
{
    return sizeof(spellId) +
           sizeof(casterGuid);
}

void WorldPackets::Spell::CooldownEvent::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << spellId;
    buffer << casterGuid;
}

size_t WorldPackets::Spell::SupercededSpell::EstimateFinalSize() const
{
    return sizeof(uint16) + /*oldSpellId*/
           sizeof(uint16) /*newSpellId*/;
}

void WorldPackets::Spell::SupercededSpell::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << static_cast<uint16>(oldSpellId);
    buffer << static_cast<uint16>(newSpellId);
}

size_t WorldPackets::Spell::LearnedSpell::EstimateFinalSize() const
{
    return sizeof(uint16) + /*spellId*/
           sizeof(int16) /*actionBarSlot*/;
}

void WorldPackets::Spell::LearnedSpell::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << static_cast<uint16>(spellId);
    buffer << static_cast<int16>(actionBarSlot); // not used
}

size_t WorldPackets::Spell::RemovedSpell::EstimateFinalSize() const
{
    return sizeof(uint16) /*spellId*/;
}

void WorldPackets::Spell::RemovedSpell::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << static_cast<uint16>(spellId);
}

size_t WorldPackets::Spell::SetSpellModifier::EstimateFinalSize() const
{
    return sizeof(effectIndex) +
           sizeof(modOp) +
           sizeof(value);
}

void WorldPackets::Spell::SetSpellModifier::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << effectIndex;
    buffer << modOp;
    buffer << value;
}

size_t WorldPackets::Spell::SpellStart::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(casterGuid) + /*packed*/
           sizeof(uint8) + sizeof(unitCasterGuid) + /*packed*/
           sizeof(spellId) +
           sizeof(castFlags) +
           sizeof(castTimer) +
           // Cast targets: mask, up to two packed guids and a source and destination location.
           sizeof(uint16) +
           (sizeof(uint8) + sizeof(uint64)) * 2 +
           sizeof(float) * 6 +
           ((castFlags & CAST_FLAG_AMMO) ? (sizeof(ammoDisplayId) + sizeof(ammoInventoryType)) : 0);
}

void WorldPackets::Spell::SpellStart::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid.WriteAsPackedClientBuildAware();
    buffer << unitCasterGuid.WriteAsPackedClientBuildAware();

    buffer << spellId;
    buffer << castFlags;
    buffer << castTimer;
    buffer << targets;

    if (castFlags & CAST_FLAG_AMMO)
    {
        buffer << ammoDisplayId;
        buffer << ammoInventoryType;
    }
}

size_t WorldPackets::Spell::SpellGo::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(casterGuid) + /*packed*/
           sizeof(uint8) + sizeof(unitCasterGuid) + /*packed*/
           sizeof(spellId) +
           sizeof(castFlags) +
           sizeof(uint8) + /*hit targets count*/
           hitTargets.size() * sizeof(ObjectGuid) +
           sizeof(uint8) + /*miss targets count*/
           missTargets.size() * (sizeof(SpellGoMissTarget::targetGuid) +
                                 sizeof(SpellGoMissTarget::missCondition) +
                                 sizeof(SpellGoMissTarget::reflectResult)) +
           // Cast targets: mask, up to two packed guids and a source and destination location.
           sizeof(uint16) +
           (sizeof(uint8) + sizeof(uint64)) * 2 +
           sizeof(float) * 6 +
           ((castFlags & CAST_FLAG_AMMO) ? (sizeof(ammoDisplayId) + sizeof(ammoInventoryType)) : 0);
}

void WorldPackets::Spell::SpellGo::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid.WriteAsPackedClientBuildAware();
    buffer << unitCasterGuid.WriteAsPackedClientBuildAware();

    buffer << spellId;
    buffer << castFlags;

    uint8 const hitTargetCount = (uint8)std::min<size_t>(UINT8_MAX, hitTargets.size());
    buffer << hitTargetCount;
    for (uint8 i = 0; i < hitTargetCount; ++i)
        buffer << hitTargets[i];

    uint8 const missTargetsCount = (uint8)std::min<size_t>(UINT8_MAX, missTargets.size());
    buffer << missTargetsCount;
    for (uint8 i = 0; i < missTargetsCount; ++i)
    {
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
        buffer << missTargets[i].targetGuid;
        buffer << missTargets[i].missCondition;
        if (missTargets[i].missCondition == SPELL_MISS_REFLECT)
            buffer << missTargets[i].reflectResult;
#else
        // some types not supported by earlier clients
        uint8 missInfo = missTargets[i].missCondition;
        if (missInfo == SPELL_MISS_REFLECT)
            missInfo = SPELL_MISS_NONE; // shows no message, SMSG_SPELL_REFLECT does that
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_4_2
        else if (missInfo > SPELL_MISS_IMMUNE2)
            missInfo = SPELL_MISS_RESIST;
#endif
        buffer << missInfo;
        buffer << missTargets[i].targetGuid;
#endif
    }
    
    buffer << targets;

    if (castFlags & CAST_FLAG_AMMO)
    {
        buffer << ammoDisplayId;
        buffer << ammoInventoryType;
    }
}

size_t WorldPackets::Spell::SpellLogExecute::EstimateFinalSize() const
{
    size_t size = sizeof(uint8) + sizeof(casterGuid) + /*packed*/
                  sizeof(uint32) + /*spell id*/
                  sizeof(uint32) /*effect count*/;

    for (auto const& executeLogInfo : executeLogInfos)
    {
        if (executeLogInfo.empty())
            continue;

        // The largest effect block is a target guid followed by three values.
        size += sizeof(uint32) + /*effect*/
                sizeof(uint32) + /*info count*/
                executeLogInfo.size() * (sizeof(ObjectGuid) + sizeof(uint32) * 3);
    }

    return size;
}

void WorldPackets::Spell::SpellLogExecute::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid.WriteAsPackedClientBuildAware();
    buffer << uint32(pSpellEntry->Id);

    uint32 effectCount = 0;

    for (const auto& i : executeLogInfos)
    {
        if (!i.empty())
            effectCount++;
    }

    buffer << uint32(effectCount);

    for (uint8 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        if (executeLogInfos[i].empty())
            continue;

        buffer << uint32(pSpellEntry->Effect[i]);
        buffer << uint32(executeLogInfos[i].size());

        for (uint32 j = 0; j < executeLogInfos[i].size(); ++j)
        {
            auto info = executeLogInfos[i][j];
            switch (pSpellEntry->Effect[i])
            {
                case SPELL_EFFECT_POWER_DRAIN:
                    buffer << info.targetGuid;
                    buffer << info.powerDrain.amount;
                    buffer << info.powerDrain.power;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
                    buffer << info.powerDrain.multiplier;
#endif
                    break;
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_9_4
                case SPELL_EFFECT_HEAL:
                case SPELL_EFFECT_HEAL_MAX_HEALTH:
                    buffer << info.targetGuid;
                    buffer << info.heal.amount;
                    buffer << info.heal.critical;
                    break;
                case SPELL_EFFECT_ENERGIZE:
                    buffer << info.targetGuid;
                    buffer << info.energize.amount;
                    buffer << info.energize.powerType;
                    break;
#endif
                case SPELL_EFFECT_ADD_EXTRA_ATTACKS:
                    buffer << info.targetGuid;
                    buffer << info.extraAttacks.count;
                    break;
                case SPELL_EFFECT_CREATE_ITEM:
                    buffer << info.createItem.itemEntry;
                    break;
                case SPELL_EFFECT_INTERRUPT_CAST:
                    buffer << info.targetGuid;
                    buffer << info.interruptCast.spellId;
                    break;
                case SPELL_EFFECT_FEED_PET:
                    buffer << info.feedPet.itemEntry;
                    break;
                case SPELL_EFFECT_DURABILITY_DAMAGE:
                    buffer << info.targetGuid;
                    buffer << info.durabilityDamage.itemEntry;
                    buffer << info.durabilityDamage.unk;
                    break;
                case SPELL_EFFECT_INSTAKILL:
                case SPELL_EFFECT_RESURRECT:
                case SPELL_EFFECT_DISPEL:
                case SPELL_EFFECT_THREAT:
                case SPELL_EFFECT_DISTRACT:
                case SPELL_EFFECT_SANCTUARY:
                case SPELL_EFFECT_THREAT_ALL:
                case SPELL_EFFECT_DISPEL_MECHANIC:
                case SPELL_EFFECT_RESURRECT_NEW:
                case SPELL_EFFECT_ATTACK_ME:
                case SPELL_EFFECT_SKIN_PLAYER_CORPSE:
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
                case SPELL_EFFECT_MODIFY_THREAT_PERCENT:
                case SPELL_EFFECT_126:
#endif
                case SPELL_EFFECT_OPEN_LOCK:
                case SPELL_EFFECT_OPEN_LOCK_ITEM:
                case SPELL_EFFECT_DISMISS_PET:
                    buffer << info.targetGuid;
                    break;
                // The client reads no data for these effects, a guid here shifts the next effect block.
                case SPELL_EFFECT_TRANS_DOOR:
                case SPELL_EFFECT_SUMMON:
                case SPELL_EFFECT_SUMMON_PET:
                case SPELL_EFFECT_SUMMON_WILD:
                case SPELL_EFFECT_SUMMON_GUARDIAN:
                case SPELL_EFFECT_SUMMON_TOTEM_SLOT1:
                case SPELL_EFFECT_SUMMON_TOTEM_SLOT2:
                case SPELL_EFFECT_SUMMON_TOTEM_SLOT3:
                case SPELL_EFFECT_SUMMON_TOTEM_SLOT4:
                case SPELL_EFFECT_SUMMON_POSSESSED:
                case SPELL_EFFECT_SUMMON_TOTEM:
                case SPELL_EFFECT_SUMMON_CRITTER:
                case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                case SPELL_EFFECT_SUMMON_OBJECT_SLOT1:
                case SPELL_EFFECT_SUMMON_OBJECT_SLOT2:
                case SPELL_EFFECT_SUMMON_OBJECT_SLOT3:
                case SPELL_EFFECT_SUMMON_OBJECT_SLOT4:
                case SPELL_EFFECT_SUMMON_DEMON:
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_11_2
                case SPELL_EFFECT_MODIFY_THREAT_PERCENT:
                case SPELL_EFFECT_126:
#endif
                    break;
                // Every effect that can add execute log info is handled above.
                // Bailing out here would send a half written effect block.
                default:
                    break;
            }
        }
    }
}

size_t WorldPackets::Spell::SpellFailedOther::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
           sizeof(spellId);
}

void WorldPackets::Spell::SpellFailedOther::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
    buffer << spellId;
}

size_t WorldPackets::Spell::SpellDispelLog::EstimateFinalSize() const
{
#if SUPPORTED_CLIENT_BUILD >= CLIENT_BUILD_1_12_1
    return sizeof(uint8) + sizeof(victimGuid) + /*packed*/
           sizeof(uint8) + sizeof(casterGuid) + /*packed*/
#else
    return sizeof(victimGuid) +
#endif
           sizeof(uint32) + /*dispelled spells count*/
           dispelledSpellIds.size() * sizeof(uint32);
}

void WorldPackets::Spell::SpellDispelLog::AppendBodyTo(ByteBuffer& buffer) const
{
#if SUPPORTED_CLIENT_BUILD >= CLIENT_BUILD_1_12_1
    buffer << victimGuid.WriteAsPacked();
    buffer << casterGuid.WriteAsPacked();
#else
    buffer << victimGuid;
#endif
    buffer << uint32(dispelledSpellIds.size());
    for (uint32 spellId : dispelledSpellIds)
        buffer << spellId;
}

size_t WorldPackets::Spell::DispelFailed::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
           sizeof(victimGuid) +
           failedSpellIds.size() * sizeof(uint32);
}

void WorldPackets::Spell::DispelFailed::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
    buffer << victimGuid;
    for (uint32 spellId : failedSpellIds)
        buffer << spellId;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
size_t WorldPackets::Spell::SpellInstakillLog::EstimateFinalSize() const
{
    return sizeof(victimGuid) +
           sizeof(spellId);
}

void WorldPackets::Spell::SpellInstakillLog::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << victimGuid;
    buffer << spellId;
}
#endif

size_t WorldPackets::Spell::ChannelStart::EstimateFinalSize() const
{
    return sizeof(spellId) +
           sizeof(duration);
}

void WorldPackets::Spell::ChannelStart::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << spellId;
    buffer << duration;
}

size_t WorldPackets::Spell::ChannelUpdate::EstimateFinalSize() const
{
    return sizeof(duration);
}

void WorldPackets::Spell::ChannelUpdate::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << duration;
}

size_t WorldPackets::Spell::UpdateAuraDuration::EstimateFinalSize() const
{
    return sizeof(auraSlot) +
           sizeof(duration);
}

void WorldPackets::Spell::UpdateAuraDuration::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << auraSlot;
    buffer << duration;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
size_t WorldPackets::Spell::SpellUpdateChainTargets::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
           sizeof(spellId) +
           sizeof(uint32) + /*targets count*/
           targets.size() * sizeof(ObjectGuid);
}

void WorldPackets::Spell::SpellUpdateChainTargets::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
    buffer << spellId;
    buffer << uint32(targets.size());
    for (auto const& target : targets)
        buffer << target;
}
#endif

size_t WorldPackets::Spell::ResurrectRequest::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
           sizeof(uint32) + /*caster name length*/
           casterName.size() + sizeof(char) + /*null terminator*/
#endif
           sizeof(uint8) + /*sickness*/
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_2_4
           sizeof(uint8) /*delayed*/;
#else
           sizeof(uint32) /*delayed*/;
#endif
}

void WorldPackets::Spell::ResurrectRequest::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    buffer << uint32(casterName.length() + 1);
    buffer << casterName;
#endif
    buffer << uint8(sickness);
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_2_4
    buffer << uint8(delayed);
#else
    buffer << uint32(delayed);
#endif
}

size_t WorldPackets::Spell::SpellDelayed::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
           sizeof(delayTime);
}

void WorldPackets::Spell::SpellDelayed::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
    buffer << delayTime;
}

size_t WorldPackets::Spell::InitialSpells::EstimateFinalSize() const
{
    return sizeof(talentSpec) +
           sizeof(uint16) + /*known spells count*/
           knownSpells.size() * (sizeof(KnownSpell::spellId) +
                                 sizeof(KnownSpell::unk)) +
           sizeof(uint16) + /*cooldowns count*/
           cooldowns.size() * (sizeof(CurrentCooldown::spellId) +
                               sizeof(CurrentCooldown::itemId) +
                               sizeof(CurrentCooldown::category) +
                               sizeof(CurrentCooldown::recoveryTime) +
                               sizeof(CurrentCooldown::categoryRecoveryTime));
}

void WorldPackets::Spell::InitialSpells::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << talentSpec;
    buffer << uint16(knownSpells.size());
    for (auto const& itr : knownSpells)
    {
        buffer << itr.spellId;
        buffer << itr.unk;
    }
    buffer << uint16(cooldowns.size());
    for (auto const& itr : cooldowns)
    {
        buffer << itr.spellId;
        buffer << itr.itemId;
        buffer << itr.category;
        buffer << itr.recoveryTime;
        buffer << itr.categoryRecoveryTime;
    }
}

size_t WorldPackets::Spell::PeriodicAuraLog::EstimateFinalSize() const
{
    // Only an estimate, not all fields are sent for every aura type.
    return sizeof(uint8) + sizeof(targetGuid) + /*packed*/
           sizeof(uint8) + sizeof(casterGuid) + /*packed*/
           sizeof(spellId) +
           sizeof(uint32) + /*effects count*/
           effects.size() * (sizeof(PeriodicAuraLogEffect::auraType) +
                             sizeof(PeriodicAuraLogEffect::amount) +
                             sizeof(PeriodicAuraLogEffect::school) +
                             sizeof(PeriodicAuraLogEffect::absorb) +
                             sizeof(PeriodicAuraLogEffect::resist));
}

void WorldPackets::Spell::PeriodicAuraLog::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << targetGuid.WriteAsPackedClientBuildAware();
    buffer << casterGuid.WriteAsPackedClientBuildAware();
    buffer << spellId;
    buffer << uint32(effects.size());
    for (auto const& effect : effects)
    {
        buffer << effect.auraType;
        switch (effect.auraType)
        {
            case SPELL_AURA_PERIODIC_DAMAGE:
            case SPELL_AURA_PERIODIC_DAMAGE_PERCENT:
                buffer << effect.amount;
                buffer << effect.school;
                buffer << effect.absorb;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
                buffer << effect.resist;
#endif
                break;
            case SPELL_AURA_PERIODIC_HEAL:
            case SPELL_AURA_OBS_MOD_HEALTH:
                buffer << effect.amount;
                break;
            case SPELL_AURA_OBS_MOD_MANA:
            case SPELL_AURA_PERIODIC_ENERGIZE:
                buffer << effect.powerType;
                buffer << effect.amount;
                break;
            case SPELL_AURA_PERIODIC_MANA_LEECH:
                buffer << effect.powerType;
                buffer << effect.amount;
                buffer << effect.multiplier;
                break;
        }
    }
}

size_t WorldPackets::Spell::SpellFailure::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
           sizeof(spellId) +
           sizeof(reason);
}

void WorldPackets::Spell::SpellFailure::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
    buffer << spellId;
    buffer << reason;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
size_t WorldPackets::Spell::SpellStealLog::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(victimGuid) + /*packed*/
           sizeof(uint8) + sizeof(casterGuid) + /*packed*/
           sizeof(uint32) + /*stolen spells count*/
           stolenSpellIds.size() * sizeof(uint32);
}

void WorldPackets::Spell::SpellStealLog::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << victimGuid.WriteAsPacked();
    buffer << casterGuid.WriteAsPacked();
    buffer << uint32(stolenSpellIds.size());
    for (uint32 spellId : stolenSpellIds)
        buffer << spellId;
}
#endif

size_t WorldPackets::Spell::ResistLog::EstimateFinalSize() const
{
    return sizeof(casterGuid) +
           sizeof(targetGuid) +
           sizeof(spellId) +
           sizeof(rolled) +
           sizeof(needed) +
           sizeof(flags) +
           sizeof(castLevel);
}

void WorldPackets::Spell::ResistLog::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << casterGuid;
    buffer << targetGuid;
    buffer << spellId;
    buffer << rolled;
    buffer << needed;
    buffer << flags;
    buffer << castLevel;
}

size_t WorldPackets::Spell::DamageCalcLog::EstimateFinalSize() const
{
    size_t size = sizeof(attackerGuid) +
                  sizeof(targetGuid) +
                  sizeof(sourceType) +
                  sizeof(spellId) +
                  sizeof(uint32); /*steps count*/
    for (auto const& step : steps)
    {
        size += step.name.size() + sizeof(char) + /*null terminator*/
                sizeof(step.stepId) +
                sizeof(step.value) +
                sizeof(step.total);
    }
    return size;
}

void WorldPackets::Spell::DamageCalcLog::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << attackerGuid;
    buffer << targetGuid;
    buffer << sourceType;
    buffer << spellId;
    buffer << uint32(steps.size());
    for (auto const& step : steps)
    {
        buffer << step.name;
        buffer << step.stepId;
        buffer << step.value;
        buffer << step.total;
    }
}
