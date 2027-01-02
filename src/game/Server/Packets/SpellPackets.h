#ifndef MANGOS_PACKETS_SPELL_H
#define MANGOS_PACKETS_SPELL_H

#include "Duration.h"
#include "Packet.h"
#include "SpellCastTargetsInfo.h"
#include "ObjectGuid.h"
#include "SpellDefines.h"
#include "nonstd/optional.hpp"
#include <vector>

class SpellEntry;

namespace WorldPackets { namespace Spell
{
    class CastSpell final : public ClientPacket
    {
    public:
        uint32               spellId = 0;
        SpellCastTargets     targets;

        explicit CastSpell() : ClientPacket(CMSG_CAST_SPELL) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class UseItem final : public ClientPacket
    {
    public:
        uint8 bagIndex;
        uint8 slot;
        uint8 spellSlot; // the position of the spell id on the item template
        SpellCastTargets targets;

        explicit UseItem() : ClientPacket(CMSG_USE_ITEM), bagIndex(0), slot(0), spellSlot(0) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class OpenItem final : public ClientPacket
    {
    public:
        uint8 bagIndex = 0;
        uint8 slot = 0;

        explicit OpenItem() : ClientPacket(CMSG_OPEN_ITEM) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class CancelCast final : public ClientPacket
    {
    public:
        uint32 spellId = 0;

        explicit CancelCast() : ClientPacket(CMSG_CANCEL_CAST) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class CancelAura final : public ClientPacket
    {
    public:
        uint32 spellId = 0;

        explicit CancelAura() : ClientPacket(CMSG_CANCEL_AURA) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class CancelChanneling final : public ClientPacket
    {
    public:
        uint32 spellId = 0; // not used by server

        explicit CancelChanneling() : ClientPacket(CMSG_CANCEL_CHANNELLING) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
    // --- Server Packets ---

    class CastResult final : public ServerPacket
    {
    public:
        uint32 spellId = 0;
        uint8 result = 0;
        uint8 failureReason = 0;
        nonstd::optional<uint32> failureArg1; // optional argument 1
        nonstd::optional<uint32> failureArg2; // optional argument 2

        explicit CastResult() : ServerPacket(SMSG_CAST_RESULT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PlaySpellVisual final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        uint32 spellVisualId = 0; // SpellVisualKit.dbc index

        explicit PlaySpellVisual() : ServerPacket(SMSG_PLAY_SPELL_VISUAL) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    class PlaySpellImpact final : public ServerPacket
    {
    public:
        ObjectGuid targetGuid;
        uint32 spellVisualId = 0; // spell visual id

        explicit PlaySpellImpact() : ServerPacket(SMSG_PLAY_SPELL_IMPACT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    struct SpellLogMissEntry
    {
        ObjectGuid targetGuid;
        SpellMissInfo missInfo = SPELL_MISS_NONE;
    };

    class SpellLogMiss final : public ServerPacket
    {
    public:
        uint32 spellId = 0;
        ObjectGuid casterGuid;
        std::vector<SpellLogMissEntry> missEntries;

        explicit SpellLogMiss() : ServerPacket(SMSG_SPELLLOGMISS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_5_1
    class SpellReflect final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        ObjectGuid targetGuid; // unit that reflected the spell
        uint32 spellId = 0;

        explicit SpellReflect() : ServerPacket(SMSG_SPELL_REFLECT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class ProcResist final : public ServerPacket
    {
    public:
        struct RollInfo
        {
            float rolled = 0.0f;
            float needed = 0.0f;
        };
        ObjectGuid casterGuid;
        ObjectGuid targetGuid;
        uint32 spellId = 0;
        nonstd::optional<RollInfo> rollInfo;

        explicit ProcResist() : ServerPacket(SMSG_PROCRESIST) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpellOrDamageImmune final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        ObjectGuid targetGuid;
        uint32 spellId = 0;
        bool isPeriodic = 0;

        explicit SpellOrDamageImmune() : ServerPacket(SMSG_SPELLORDAMAGE_IMMUNE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    class SpellHealLog final : public ServerPacket
    {
    public:
        ObjectGuid targetGuid;
        ObjectGuid healerGuid;
        uint32 spellId = 0;
        uint32 healAmount = 0;
        bool isCritical = false;

        explicit SpellHealLog() : ServerPacket(SMSG_SPELLHEALLOG) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpellEnergizeLog final : public ServerPacket
    {
    public:
        ObjectGuid targetGuid;
        ObjectGuid casterGuid;
        uint32 spellId = 0;
        uint32 powerType = 0; // Powers enum value
        uint32 amount = 0;

        explicit SpellEnergizeLog() : ServerPacket(SMSG_SPELLENERGIZELOG) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class SpellNonMeleeDamageLog final : public ServerPacket
    {
    public:
        struct ExtendedData
        {
            // Only if SPELL_HIT_TYPE_CRIT_DEBUG set
            float critRoll = 0.0f;
            float critNeeded = 0.0f;
            // Only if SPELL_HIT_TYPE_HIT_DEBUG set
            float hitRoll = 0.0f;
            float hitNeeded = 0.0f;
        };
        ObjectGuid targetGuid;
        ObjectGuid attackerGuid;
        uint32 spellId = 0;
        uint32 damage = 0;
        uint8 school = 0;       // damage school
        uint32 absorbedDamage = 0;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
        int32 resist = 0;
#endif
        bool periodicLog = false; // if true, client shows spell name in log
        bool unused = false;
        uint32 blocked = 0;
        uint32 hitTypeFlags = 0; // enum SpellHitType
        nonstd::optional<ExtendedData> extendedData;

        explicit SpellNonMeleeDamageLog() : ServerPacket(SMSG_SPELLNONMELEEDAMAGELOG) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpellCooldown final : public ServerPacket
    {
    public:
        struct SpellCooldownEntry
        {
            SpellCooldownEntry(uint32 spell, uint32 ms) : spellId(spell), cooldown(ms) {};
            uint32 spellId = 0;
            uint32 cooldown = 0; // ms
        };

        ObjectGuid casterGuid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
        std::vector<SpellCooldownEntry> cooldownEntries;
#else
        SpellCooldownEntry cooldownEntry { 0, 0 };
#endif

        explicit SpellCooldown() : ServerPacket(SMSG_SPELL_COOLDOWN) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ClearCooldown final : public ServerPacket
    {
    public:
        uint32 spellId = 0;
        ObjectGuid targetGuid;

        explicit ClearCooldown() : ServerPacket(SMSG_CLEAR_COOLDOWN) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class CooldownCheat final : public ServerPacket
    {
    public:
        ObjectGuid targetGuid;

        explicit CooldownCheat() : ServerPacket(SMSG_COOLDOWN_CHEAT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class CooldownEvent final : public ServerPacket
    {
    public:
        uint32 spellId = 0;
        ObjectGuid casterGuid;

        explicit CooldownEvent() : ServerPacket(SMSG_COOLDOWN_EVENT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SupercededSpell final : public ServerPacket
    {
    public:
        uint32 oldSpellId = 0; // spell being replaced/superseded
        uint32 newSpellId = 0; // new spell that supersedes it

        explicit SupercededSpell() : ServerPacket(SMSG_SUPERCEDED_SPELL) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LearnedSpell final : public ServerPacket
    {
    public:
        uint32 spellId = 0;       // sent as uint16
        uint16 actionBarSlot = 0; // unused on client

        explicit LearnedSpell() : ServerPacket(SMSG_LEARNED_SPELL) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class RemovedSpell final : public ServerPacket
    {
    public:
        uint32 spellId = 0;    // sent as uint16

        explicit RemovedSpell() : ServerPacket(SMSG_REMOVED_SPELL) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // SMSG_SET_FLAT_SPELL_MODIFIER / SMSG_SET_PCT_SPELL_MODIFIER
    class SetSpellModifier final : public ServerPacket
    {
    public:
        uint8 effectIndex = 0; // which spell effect index (0-63)
        uint8 modOp = 0;       // SpellModOp enum value
        int32 value = 0;       // flat or percent modifier value

        explicit SetSpellModifier(uint16 opcode) : ServerPacket(opcode) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpellStart final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        ObjectGuid unitCasterGuid;
        uint32 spellId = 0;
        uint16 castFlags = 0;
        uint32 castTimer = 0;
        SpellCastTargets targets;
        uint32 ammoDisplayId = 0;
        uint32 ammoInventoryType = 0;

        explicit SpellStart() : ServerPacket(SMSG_SPELL_START) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpellGo final : public ServerPacket
    {
    public:
        struct SpellGoMissTarget
        {
            SpellGoMissTarget(ObjectGuid target, uint8 miss, uint8 reflect) : targetGuid(target), missCondition(miss), reflectResult(reflect) {};
            ObjectGuid targetGuid;
            uint8 missCondition = 0;
            uint8 reflectResult = 0;
        };

        ObjectGuid casterGuid;
        ObjectGuid unitCasterGuid;
        uint32 spellId = 0;
        uint16 castFlags = 0;
        std::vector<ObjectGuid> hitTargets;
        std::vector<SpellGoMissTarget> missTargets;
        SpellCastTargets targets;
        uint32 ammoDisplayId = 0;
        uint32 ammoInventoryType = 0;

        explicit SpellGo() : ServerPacket(SMSG_SPELL_GO) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpellLogExecute final : public ServerPacket
    {
    public:
        struct ExecuteLogInfo
        {
            ExecuteLogInfo() {}
            ExecuteLogInfo(ObjectGuid _targetGuid) : targetGuid(_targetGuid) {}

            ObjectGuid targetGuid;

            union
            {
                struct
                {
                    uint32 power;
                    uint32 amount;
                    float multiplier;
                } powerDrain;

                struct
                {
                    uint32 count;
                } extraAttacks;

                struct
                {
                    uint32 itemEntry;
                } createItem;

                struct
                {
                    uint32 spellId;
                } interruptCast;

                struct
                {
                    uint32 itemEntry;
                } feedPet;

                struct
                {
                    // if both fields are -1 it logs the loss on all items
                    int32 itemEntry;
                    int32 unk;
                } durabilityDamage;

                struct
                {
                    uint32 amount;
                    uint8 critical;
                } heal;

                struct
                {
                    uint32 amount;
                    uint32 powerType;
                } energize;
            };
        };

        ObjectGuid casterGuid;
        SpellEntry const* pSpellEntry = nullptr;
        std::vector<WorldPackets::Spell::SpellLogExecute::ExecuteLogInfo> executeLogInfos[MAX_EFFECT_INDEX];

        explicit SpellLogExecute() : ServerPacket(SMSG_SPELLLOGEXECUTE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpellFailedOther final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        uint32 spellId = 0;

        explicit SpellFailedOther() : ServerPacket(SMSG_SPELL_FAILED_OTHER) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpellDispelLog final : public ServerPacket
    {
    public:
        ObjectGuid victimGuid;
#if SUPPORTED_CLIENT_BUILD >= CLIENT_BUILD_1_12_1
        ObjectGuid casterGuid;
#endif
        std::vector<uint32> dispelledSpellIds;

        explicit SpellDispelLog() : ServerPacket(SMSG_SPELLDISPELLOG) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class DispelFailed final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        ObjectGuid victimGuid;
        std::vector<uint32> failedSpellIds; // no count is sent, the client reads until the end of the packet

        explicit DispelFailed() : ServerPacket(SMSG_DISPEL_FAILED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    class SpellInstakillLog final : public ServerPacket
    {
    public:
        ObjectGuid victimGuid;
        uint32 spellId = 0;

        explicit SpellInstakillLog() : ServerPacket(SMSG_SPELLINSTAKILLLOG) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class ChannelStart final : public ServerPacket
    {
    public:
        uint32 spellId = 0;
        uint32 duration = 0;

        explicit ChannelStart() : ServerPacket(MSG_CHANNEL_START) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ChannelUpdate final : public ServerPacket
    {
    public:
        uint32 duration = 0;

        explicit ChannelUpdate() : ServerPacket(MSG_CHANNEL_UPDATE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class UpdateAuraDuration final : public ServerPacket
    {
    public:
        uint8 auraSlot = 0;
        int32 duration = 0; // remaining time in ms

        explicit UpdateAuraDuration() : ServerPacket(SMSG_UPDATE_AURA_DURATION) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    class SpellUpdateChainTargets final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        uint32 spellId = 0;
        std::vector<ObjectGuid> targets;

        explicit SpellUpdateChainTargets() : ServerPacket(SMSG_SPELL_UPDATE_CHAIN_TARGETS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class ResurrectRequest final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        std::string casterName; // only sent since 1.7
        bool sickness = false; // warns it will cause ressurrection sickness
        bool delayed = false; // if false ignore delay sent with SMSG_CORPSE_RECLAIM_DELAY

        explicit ResurrectRequest() : ServerPacket(SMSG_RESURRECT_REQUEST) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpellDelayed final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        uint32 delayTime = 0;

        explicit SpellDelayed() : ServerPacket(SMSG_SPELL_DELAYED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class InitialSpells final : public ServerPacket
    {
    public:
        struct KnownSpell
        {
            KnownSpell(uint16 spellId_, int16 unk_) : spellId(spellId_), unk(unk_) {};
            uint16 spellId = 0;
            int16 unk = 0; // passed to the client's learn function, which never reads it
        };
        struct CurrentCooldown
        {
            CurrentCooldown(uint16 spellId_, uint16 itemId_, uint16 category_, int32 recoveryTime_, int32 categoryRecoveryTime_) :
                spellId(spellId_), itemId(itemId_), category(category_), recoveryTime(recoveryTime_), categoryRecoveryTime(categoryRecoveryTime_) {};
            uint16 spellId = 0;
            uint16 itemId = 0;
            uint16 category = 0;
            int32 recoveryTime = 0;
            int32 categoryRecoveryTime = 0;
        };
        uint8 talentSpec = 0; // always 0, unused in client
        std::vector<KnownSpell> knownSpells;
        std::vector<CurrentCooldown> cooldowns;

        explicit InitialSpells() : ServerPacket(SMSG_INITIAL_SPELLS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct PeriodicAuraLogEffect
    {
        // Which of the fields below are sent depends on the aura type, the client does not know other types than these.
        uint32 auraType = 0;     // AuraType
        uint32 amount = 0;
        uint32 school = 0;       // only PERIODIC_DAMAGE and PERIODIC_DAMAGE_PERCENT
        uint32 absorb = 0;       // only PERIODIC_DAMAGE and PERIODIC_DAMAGE_PERCENT
        int32 resist = 0;        // only PERIODIC_DAMAGE and PERIODIC_DAMAGE_PERCENT after 1.5.1
        uint32 powerType = 0;    // only OBS_MOD_MANA, PERIODIC_ENERGIZE and PERIODIC_MANA_LEECH
        float multiplier = 0.0f; // only PERIODIC_MANA_LEECH, part of the amount that the caster gains
    };

    class PeriodicAuraLog final : public ServerPacket
    {
    public:
        ObjectGuid targetGuid;
        ObjectGuid casterGuid;
        uint32 spellId = 0;
        std::vector<PeriodicAuraLogEffect> effects;

        explicit PeriodicAuraLog() : ServerPacket(SMSG_PERIODICAURALOG) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SpellFailure final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        uint32 spellId = 0;
        uint8 reason = 0; // SpellCastResult

        explicit SpellFailure() : ServerPacket(SMSG_SPELL_FAILURE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    class SpellStealLog final : public ServerPacket
    {
    public:
        ObjectGuid victimGuid;
        ObjectGuid casterGuid;
        std::vector<uint32> stolenSpellIds;

        explicit SpellStealLog() : ServerPacket(SMSG_SPELLSTEALLOG) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class ResistLog final : public ServerPacket
    {
    public:
        ObjectGuid casterGuid;
        ObjectGuid targetGuid;
        uint32 spellId = 0;
        float rolled = 0.0f;
        float needed = 0.0f;
        uint32 flags = 0; // 0x1: resisted, 0x2: check was caused by damage, otherwise by the heartbeat
        uint32 castLevel = 0;

        explicit ResistLog() : ServerPacket(SMSG_RESISTLOG) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class DamageCalcLog final : public ServerPacket
    {
    public:
        struct Step
        {
            std::string name;  // client reads at most 30 bytes, including null terminator
            uint32 stepId = 0; // index in the client's list of calculation steps
            float value = 0.0f;
            float total = 0.0f;
        };

        ObjectGuid attackerGuid;
        ObjectGuid targetGuid;
        uint32 sourceType = 0;
        uint32 spellId = 0;
        std::vector<Step> steps;

        explicit DamageCalcLog() : ServerPacket(SMSG_DAMAGE_CALC_LOG) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

}} // namespace WorldPackets::Spell

#endif // MANGOS_PACKETS_SPELL_H
