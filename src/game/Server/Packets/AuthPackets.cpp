#include "AuthPackets.h"
#include "Compression/ZLib.h"
#include "SharedDefines.h"

void WorldPackets::Auth::AuthSession::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> clientBuild;
    recv_data >> serverId;
    recv_data >> account;
    recv_data >> clientSeed;
    recv_data.read(digest.data(), digest.size());

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
    if (recv_data.rpos() == recv_data.size())
        return;

    static constexpr uint32 MAX_ADDON_DATA_SIZE = 0xFFFFF;

    uint32 decompressedSize;
    recv_data >> decompressedSize;

    std::vector<uint8> compressedData(recv_data.size() - recv_data.rpos());
    if (!compressedData.empty())
        recv_data.read(compressedData.data(), compressedData.size());

    if (!decompressedSize || decompressedSize > MAX_ADDON_DATA_SIZE)
        return;

    nonstd::optional<std::vector<uint8>> const decompressedData = Compression::ZLib::Decompress(compressedData, decompressedSize);
    if (!decompressedData)
        return;

    ByteBuffer buffer;
    buffer.append(*decompressedData);

    AddonData data;
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_10_2
    buffer >> data.defaultPublicKeyVersion;
    buffer >> data.defaultPublicKeyCrc;
#endif
    while (buffer.rpos() < buffer.size())
    {
        SecureAddon addon;
        buffer >> addon.name;
        buffer >> addon.publicKeyVersion;
        buffer >> addon.publicKeyCrc;
        buffer >> addon.urlCrc;
        data.addons.push_back(std::move(addon));
    }
    addonData = std::move(data);
#endif
}

void WorldPackets::Auth::Ping::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> ping;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    recv_data >> latency;
#endif
}

size_t WorldPackets::Auth::AuthChallenge::EstimateFinalSize() const
{
    return sizeof(serverSeed);
}

void WorldPackets::Auth::AuthChallenge::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << serverSeed;
}

size_t WorldPackets::Auth::AuthResponse::EstimateFinalSize() const
{
    return sizeof(result) +
           (billingInfo ? sizeof(AuthBillingInfo) : 0) +
           (result == AUTH_WAIT_QUEUE ? sizeof(queuePosition) : 0);
}

void WorldPackets::Auth::AuthResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << result;
    if (billingInfo)
    {
        buffer << billingInfo->timeRemaining;
        buffer << billingInfo->planFlags;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
        buffer << billingInfo->timeRested;
#endif
    }
    if (result == AUTH_WAIT_QUEUE)
        buffer << queuePosition;
}

size_t WorldPackets::Auth::Pong::EstimateFinalSize() const
{
    return sizeof(ping);
}

void WorldPackets::Auth::Pong::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << ping;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
size_t WorldPackets::Auth::AddonInfo::EstimateFinalSize() const
{
    size_t size = 0;

#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_10_2
    size += sizeof(uint8); /*useDefaultPublicKey*/
    if (useDefaultPublicKey)
        size += sizeof(uint8) + /*has key*/
        (defaultPublicKey ? defaultPublicKey->size() : 0);
#endif

    for (auto const& addon : addons)
    {
        size += sizeof(addon.status) +
            sizeof(uint8) + /*hasInfo*/
            sizeof(uint8); /*has url*/
        if (addon.hasInfo)
            size += sizeof(uint8) + /*has key*/
            (addon.publicKey ? addon.publicKey->size() : 0) +
            sizeof(addon.revision);
        if (addon.url)
            size += addon.url->size() + sizeof(char); /*null terminator*/
    }

    return size;
}

void WorldPackets::Auth::AddonInfo::AppendBodyTo(ByteBuffer& buffer) const
{
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_10_2
    buffer << uint8(useDefaultPublicKey ? 1 : 0);
    if (useDefaultPublicKey)
    {
        buffer << uint8(defaultPublicKey ? 1 : 0);
        if (defaultPublicKey)
            buffer.append(defaultPublicKey->data(), defaultPublicKey->size());
    }
#endif

    for (auto const& addon : addons)
    {
        buffer << addon.status;
        buffer << uint8(addon.hasInfo ? 1 : 0);
        if (addon.hasInfo)
        {
            buffer << uint8(addon.publicKey ? 1 : 0);
            if (addon.publicKey)
                buffer.append(addon.publicKey->data(), addon.publicKey->size());
            buffer << addon.revision;
        }
        buffer << uint8(addon.url ? 1 : 0);
        if (addon.url)
            buffer << *addon.url;
    }
}
#endif
