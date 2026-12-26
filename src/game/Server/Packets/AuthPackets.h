#ifndef MANGOS_PACKETS_AUTH_H
#define MANGOS_PACKETS_AUTH_H

#include "Packet.h"
#include "nonstd/optional.hpp"

namespace WorldPackets { namespace Auth
{
    class AuthChallenge final : public ServerPacket
    {
    public:
        uint32 serverSeed = 0; // hashed by the client into the digest of CMSG_AUTH_SESSION

        explicit AuthChallenge() : ServerPacket(SMSG_AUTH_CHALLENGE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct AuthBillingInfo
    {
        uint32 timeRemaining = 0;
        uint8 planFlags = 0; // BillingPlanFlags
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
        uint32 timeRested = 0;
#endif
    };

    class AuthResponse final : public ServerPacket
    {
    public:
        uint8 result = 0; // ResponseCodes
        nonstd::optional<AuthBillingInfo> billingInfo; // only read by the client for AUTH_OK and AUTH_WAIT_QUEUE
        uint32 queuePosition = 0; // only AUTH_WAIT_QUEUE

        explicit AuthResponse() : ServerPacket(SMSG_AUTH_RESPONSE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class Pong final : public ServerPacket
    {
    public:
        uint32 ping = 0; // sequence number from CMSG_PING

        explicit Pong() : ServerPacket(SMSG_PONG) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    using AddonPublicKey = std::array<uint8, 256>;

    struct AddonInfoEntry
    {
        uint8 status = 0; // AddonStatus
        bool hasInfo = false; // the public key and revision are only sent if this is set
        nonstd::optional<AddonPublicKey> publicKey;
        uint32 revision = 0;
        nonstd::optional<std::string> url; // max 0x100 bytes in the client, including null terminator
    };

    class AddonInfo final : public ServerPacket
    {
    public:
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_10_2
        bool useDefaultPublicKey = false; // for addons without an own key
        nonstd::optional<AddonPublicKey> defaultPublicKey; // only sent if the above is set, the client saves it and keeps the saved one if empty
#endif
        std::vector<AddonInfoEntry> addons; // in the order of CMSG_AUTH_SESSION, no count is sent

        explicit AddonInfo() : ServerPacket(SMSG_ADDON_INFO) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

}} // namespace WorldPackets::Auth

#endif // MANGOS_PACKETS_AUTH_H
