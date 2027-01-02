#include "InstancePackets.h"

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
size_t WorldPackets::Instance::InstanceReset::EstimateFinalSize() const
{
    return sizeof(mapId);
}
void WorldPackets::Instance::InstanceReset::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << mapId;
}

size_t WorldPackets::Instance::InstanceResetFailed::EstimateFinalSize() const
{
    return
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
           sizeof(reason) +
#endif
           sizeof(mapId);
}
void WorldPackets::Instance::InstanceResetFailed::AppendBodyTo(ByteBuffer& buffer) const
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    buffer << reason;
#endif
    buffer << mapId;
}

size_t WorldPackets::Instance::UpdateInstanceOwnership::EstimateFinalSize() const
{
    return sizeof(hasBeenSaved);
}
void WorldPackets::Instance::UpdateInstanceOwnership::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << hasBeenSaved;
}

size_t WorldPackets::Instance::UpdateLastInstance::EstimateFinalSize() const
{
    return sizeof(mapId);
}
void WorldPackets::Instance::UpdateLastInstance::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << mapId;
}
#endif

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
size_t WorldPackets::Instance::RaidInstanceMessage::EstimateFinalSize() const
{
    return sizeof(messageType) +
           sizeof(mapId) +
           sizeof(resetTime);
}
void WorldPackets::Instance::RaidInstanceMessage::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << messageType;
    buffer << mapId;
    buffer << resetTime;
}
#endif

size_t WorldPackets::Instance::RaidInstanceInfo::EstimateFinalSize() const
{
    return sizeof(uint32) + /*count*/
           resetInfos.size() * (sizeof(InstanceResetInfo::mapId) + sizeof(InstanceResetInfo::resetTime) + sizeof(InstanceResetInfo::instanceId));
}

void WorldPackets::Instance::RaidInstanceInfo::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << uint32(resetInfos.size());
    for (auto const& itr : resetInfos)
    {
        buffer << itr.mapId;
        buffer << itr.resetTime;
        buffer << itr.instanceId;
    }
}

size_t WorldPackets::Instance::InstanceSaveCreated::EstimateFinalSize() const
{
    return sizeof(debugLock);
}

void WorldPackets::Instance::InstanceSaveCreated::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << debugLock;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
size_t WorldPackets::Instance::SetDungeonDifficultyResponse::EstimateFinalSize() const
{
    return sizeof(success);
}

void WorldPackets::Instance::SetDungeonDifficultyResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << success;
}
#endif
