#ifndef MANGOS_PACKETS_AUTH_H
#define MANGOS_PACKETS_AUTH_H

#include "Crypto/Hash/SHA1.h"
#include "Packet.h"
#include "nonstd/optional.hpp"
#include <array>
#include <string>
#include <vector>

namespace WorldPackets { namespace Auth
{
    class AuthSession final : public ClientPacket
    {
    public:
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
        struct SecureAddon
        {
            std::string name;
            uint8 publicKeyVersion = 0; // 0 if the addon has no own public key
            uint32 publicKeyCrc = 0;
            uint32 urlCrc = 0;
        };

        struct AddonData
        {
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_10_2
            uint8 defaultPublicKeyVersion = 0;
            uint32 defaultPublicKeyCrc = 0;
#endif
            std::vector<SecureAddon> addons; // no count is sent
        };
#endif

        uint32 clientBuild = 0;
        uint32 serverId = 0;
        std::string account;
        uint32 clientSeed = 0;
        Crypto::Hash::SHA1::Digest digest {};
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
        nonstd::optional<AddonData> addonData; // not set if the addon data is missing, too big or can't be decompressed
#endif

        explicit AuthSession() : ClientPacket(CMSG_AUTH_SESSION) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class Ping final : public ClientPacket
    {
    public:
        uint32 ping = 0; // sequence number, sent back in SMSG_PONG
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
        uint32 latency = 0; // round trip time of the previous ping in ms
#endif

        explicit Ping() : ClientPacket(CMSG_PING) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    // --- Server Packets ---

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
