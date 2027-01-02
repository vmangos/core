#ifndef MANGOS_PACKETS_SKILL_H
#define MANGOS_PACKETS_SKILL_H

#include "Packet.h"
#include "SharedDefines.h"
#include "ObjectGuid.h"
#include <vector>

namespace WorldPackets { namespace Skill
{
    class LearnTalent final : public ClientPacket
    {
    public:
        uint32 talent_id;
        uint32 requested_rank;


        explicit LearnTalent() : ClientPacket(CMSG_LEARN_TALENT), talent_id(0), requested_rank(0) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class UnlearnSkill final : public ClientPacket
    {
    public:
        uint32 skillId = 0;

        explicit UnlearnSkill() : ClientPacket(CMSG_UNLEARN_SKILL) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class TalentWipeConfirm final : public ClientPacket
    {
    public:
        ObjectGuid trainerGuid;

        explicit TalentWipeConfirm() : ClientPacket(MSG_TALENT_WIPE_CONFIRM) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SkillBuyStep final : public ClientPacket
    {
    public:
        uint32 skillId = 0;

        explicit SkillBuyStep() : ClientPacket(CMSG_SKILL_BUY_STEP) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SkillBuyRank final : public ClientPacket
    {
    public:
        struct SkillRanks
        {
            uint32 skillId = 0;
            uint32 ranksToBuy = 0;
        };

        std::vector<SkillRanks> skills;

        explicit SkillBuyRank() : ClientPacket(CMSG_SKILL_BUY_RANK) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    // --- Server Packets ---

    class TalentWipeConfirmResponse final : public ServerPacket
    {
    public:
        ObjectGuid trainerGuid = 0; // guid of talent master (0 if player has no talents to reset)
        uint32 cost = 0; // cost in copper to reset talents

        explicit TalentWipeConfirmResponse() : ServerPacket(MSG_TALENT_WIPE_CONFIRM) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SetProficiency final : public ServerPacket
    {
    public:
        uint8 itemClass = 0;         // ItemClass enum value
        uint32 itemSubclassMask = 0; // bitmask of allowed subclasses

        explicit SetProficiency() : ServerPacket(SMSG_SET_PROFICIENCY) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
}} // namespace WorldPackets::Skill

#endif // MANGOS_PACKETS_SKILL_H
