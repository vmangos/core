#include "AuthPackets.h"
#include "SharedDefines.h"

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
