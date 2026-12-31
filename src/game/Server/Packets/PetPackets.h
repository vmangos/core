#ifndef MANGOS_PACKETS_PET_H
#define MANGOS_PACKETS_PET_H

#include "Packet.h"
#include "SharedDefines.h"
#include "ObjectGuid.h"
#include "SpellCastTargetsInfo.h"
#include "nonstd/optional.hpp"
#include "G3D/Vector3.h"
#include <string>

namespace WorldPackets { namespace Pet
{
    class QueryPetName final : public ClientPacket
    {
    public:
        uint32 petNumber;
        ObjectGuid petGuid;

        explicit QueryPetName() : ClientPacket(CMSG_PET_NAME_QUERY), petNumber(0) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class PetAction final : public ClientPacket
    {
    public:
        ObjectGuid petGuid;
        uint32 data;
        ObjectGuid targetGuid;

        explicit PetAction() : ClientPacket(CMSG_PET_ACTION), data(0) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class PetAbandon final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit PetAbandon() : ClientPacket(CMSG_PET_ABANDON) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class PetRename final : public ClientPacket
    {
    public:
        ObjectGuid petGuid;
        std::string name;

        explicit PetRename() : ClientPacket(CMSG_PET_RENAME) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    class PetStopAttack final : public ClientPacket
    {
    public:
        ObjectGuid petGuid;

        explicit PetStopAttack() : ClientPacket(CMSG_PET_STOP_ATTACK) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class PetUnlearn final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit PetUnlearn() : ClientPacket(CMSG_PET_UNLEARN) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
#endif

    class PetCancelAura final : public ClientPacket
    {
    public:
        ObjectGuid guid;
        uint32 spellId = 0;

        explicit PetCancelAura() : ClientPacket(CMSG_PET_CANCEL_AURA) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    class PetSpellAutocast final : public ClientPacket
    {
    public:
        ObjectGuid guid;
        uint32 spellId = 0;
        uint8 state = 0;

        explicit PetSpellAutocast() : ClientPacket(CMSG_PET_SPELL_AUTOCAST) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
#endif

    class PetSetAction final : public ClientPacket
    {
    public:
        struct ActionEntry
        {
            uint32 position = 0;
            uint32 data = 0;
        };

        ObjectGuid  petGuid;
        uint8       count = 0;
        ActionEntry actions[2];

        explicit PetSetAction() : ClientPacket(CMSG_PET_SET_ACTION) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    class PetCastSpell final : public ClientPacket
    {
    public:
        ObjectGuid           petGuid;
        uint32               spellId = 0;
        SpellCastTargets     targets;

        explicit PetCastSpell() : ClientPacket(CMSG_PET_CAST_SPELL) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
#endif

    // --- Server Packets ---

    class PetNameInvalid final : public ServerPacket
    {
    public:
        explicit PetNameInvalid() : ServerPacket(SMSG_PET_NAME_INVALID) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PetNameQueryResponse final : public ServerPacket
    {
    public:
        uint32 petNumber = 0;
        std::string name;
        uint32 nameTimestamp = 0;

        explicit PetNameQueryResponse() : ServerPacket(SMSG_PET_NAME_QUERY_RESPONSE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // SMSG_PET_BROKEN: empty body; sent when a pet loyalty drops to 0 and it runs away
    class PetBroken final : public ServerPacket
    {
    public:
        explicit PetBroken() : ServerPacket(SMSG_PET_BROKEN) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PetActionFeedback final : public ServerPacket
    {
    public:
        uint8 message = 0; // pet action feedback message code

        explicit PetActionFeedback() : ServerPacket(SMSG_PET_ACTION_FEEDBACK) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
    class PetActionSound final : public ServerPacket
    {
    public:
        ObjectGuid petGuid;
        uint32 soundId = 0; // pet talk sound ID

        explicit PetActionSound() : ServerPacket(SMSG_PET_ACTION_SOUND) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PetDismissSound final : public ServerPacket
    {
    public:
        uint32 modelId = 0;
        G3D::Vector3 position;

        explicit PetDismissSound() : ServerPacket(SMSG_PET_DISMISS_SOUND) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
    class PetMode final : public ServerPacket
    {
    public:
        ObjectGuid petGuid;
        uint8 reactState = 0;
        uint8 commandState = 0;
        uint8 flag1 = 0;        // always 0
        uint8 enabledFlags = 0; // 0x0 = enabled, 0x8 = disabled

        explicit PetMode() : ServerPacket(SMSG_PET_MODE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    class PetUnlearnConfirm final : public ServerPacket
    {
    public:
        ObjectGuid petGuid;
        uint32 cost = 0; // cost in copper to reset pet skills

        explicit PetUnlearnConfirm() : ServerPacket(SMSG_PET_UNLEARN_CONFIRM) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class PetTameFailure final : public ServerPacket
    {
    public:
        uint8 reason = 0; // PetTameFailureReason enum value

        explicit PetTameFailure() : ServerPacket(SMSG_PET_TAME_FAILURE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PetCastFailed final : public ServerPacket
    {
    public:
        uint32 spellId = 0;
        uint8 status = 0;  // SPELL_RESULT_STATUS_FAIL
        uint8 reason = 0;  // SpellCastResult enum value
        nonstd::optional<uint32> failureArg1; // optional argument 1
        nonstd::optional<uint32> failureArg2; // optional argument 2

        explicit PetCastFailed() : ServerPacket(SMSG_PET_CAST_FAILED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PetSpells final : public ServerPacket
    {
    public:
        struct PetSpellCooldown
        {
            PetSpellCooldown(uint16 spellId_, uint16 category_, int32 cooldown_, int32 categoryCooldown_) :
                spellId(spellId_), category(category_), cooldown(cooldown_), categoryCooldown(categoryCooldown_) {};
            uint16 spellId = 0;
            uint16 category = 0;
            int32 cooldown = 0;
            int32 categoryCooldown = 0;
        };

        ObjectGuid petGuid;
        uint32 timeLimit = 0;
        uint8 reactState = 0;
        uint8 commandState = 0;
        uint8 flag1 = 0;        // always 0
        uint8 enabledFlags = 0; // 0x0 = enabled, 0x8 = disabled

        std::array<uint32, 10> actionButtons = {};
        std::vector<uint32> actions;
        std::vector<PetSpellCooldown> cooldowns;

        explicit PetSpells() : ServerPacket(SMSG_PET_SPELLS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

}} // namespace WorldPackets::Pet

#endif // MANGOS_PACKETS_PET_H
