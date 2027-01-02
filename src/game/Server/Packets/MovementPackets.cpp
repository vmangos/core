#include "MovementPackets.h"
#include "MoveSplineFlag.h"
#include "World.h"

static size_t GetMovementInfoSize(MovementInfo const& movementInfo)
{
    size_t size = sizeof(movementInfo.moveFlags) +
                  sizeof(movementInfo.stime) +
                  sizeof(float) * 4 + /*pos*/
                  sizeof(movementInfo.fallTime);

    if (movementInfo.HasMovementFlag(MOVEFLAG_ONTRANSPORT))
        size += sizeof(movementInfo.t_guid) + sizeof(float) * 4; /*t_pos*/
    if (movementInfo.HasMovementFlag(MOVEFLAG_SWIMMING))
        size += sizeof(movementInfo.s_pitch);
    if (movementInfo.HasMovementFlag(MOVEFLAG_JUMPING))
        size += sizeof(float) * 4; /*jump*/
    if (movementInfo.HasMovementFlag(MOVEFLAG_SPLINE_ELEVATION))
        size += sizeof(movementInfo.splineElevation);

    return size;
}

void WorldPackets::Movement::MovementPacket::ReadFromWorldPacket(WorldPacket& recv_data)
{
    opcode = recv_data.GetOpcode();
    recv_data >> movementInfo;
}

void WorldPackets::Movement::MoveTimeSkipped::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
    recv_data >> lag;
}

void WorldPackets::Movement::MoveTeleportAck::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    recv_data >> movementCounter;
#endif
    recv_data >> time;
}

void WorldPackets::Movement::MoveSpeedAck::ReadFromWorldPacket(WorldPacket& recv_data)
{
    opcode = recv_data.GetOpcode();
    recv_data >> guid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    recv_data >> movementCounter;
#endif
    recv_data >> movementInfo;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
    recv_data >> speed;
#endif
}

void WorldPackets::Movement::MoveFlagChangeAck::ReadFromWorldPacket(WorldPacket& recv_data)
{
    opcode = recv_data.GetOpcode();
    recv_data >> guid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    recv_data >> movementCounter;
#endif
    recv_data >> movementInfo;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
    uint32 applyInt;
    recv_data >> applyInt;
    apply = applyInt != 0u;
#endif
}

void WorldPackets::Movement::MoveRootAck::ReadFromWorldPacket(WorldPacket& recv_data)
{
    opcode = recv_data.GetOpcode();
    recv_data >> guid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    recv_data >> movementCounter;
#endif
    recv_data >> movementInfo;
}

void WorldPackets::Movement::MoveKnockBackAck::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> guid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    recv_data >> movementCounter;
#endif
    recv_data >> movementInfo;
}

void WorldPackets::Movement::MoveSplineDone::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> movementInfo;
    recv_data >> splineId;
    recv_data.read_skip<float>();
}

void WorldPackets::Movement::MoveNotActiveMover::ReadFromWorldPacket(WorldPacket& recv_data)
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    recv_data >> oldMoverGuid;
#endif
    recv_data >> movementInfo;
}

size_t WorldPackets::Movement::MountSpecialAnim::EstimateFinalSize() const
{
    return sizeof(mountedUnitGuid);
}

void WorldPackets::Movement::MountSpecialAnim::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << mountedUnitGuid;
}

size_t WorldPackets::Movement::MoveUpdate::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(moverGuid) + /*packed*/
           GetMovementInfoSize(movementInfo);
}

void WorldPackets::Movement::MoveUpdate::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << moverGuid.WriteAsPackedClientBuildAware();
    buffer << movementInfo;
}

size_t WorldPackets::Movement::MoveUpdateSpeed::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(moverGuid) + /*packed*/
           GetMovementInfoSize(movementInfo) +
           sizeof(speed);
}

void WorldPackets::Movement::MoveUpdateSpeed::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << moverGuid.WriteAsPackedClientBuildAware();
    buffer << movementInfo;
    buffer << speed;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
size_t WorldPackets::Movement::MoveSplineSetSpeed::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(moverGuid) + /*packed*/
           sizeof(speed);
}

void WorldPackets::Movement::MoveSplineSetSpeed::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << moverGuid.WriteAsPacked();
    buffer << speed;
}
#endif

size_t WorldPackets::Movement::MoveSetSpeed::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(moverGuid) + /*packed*/
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
           sizeof(movementCounter) +
#endif
           sizeof(speed);
}

void WorldPackets::Movement::MoveSetSpeed::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << moverGuid.WriteAsPackedClientBuildAware();
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    buffer << movementCounter;
#endif
    buffer << speed;
}

size_t WorldPackets::Movement::MoveSetFlag::EstimateFinalSize() const
{
    return sizeof(uint8) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
           sizeof(movementCounter) +
#endif
           sizeof(moverGuid); /*packed*/
}

void WorldPackets::Movement::MoveSetFlag::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << moverGuid.WriteAsPackedClientBuildAware();
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    buffer << movementCounter;
#endif
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
size_t WorldPackets::Movement::MoveSplineSetFlag::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(moverGuid); /*packed*/
}

void WorldPackets::Movement::MoveSplineSetFlag::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << moverGuid.WriteAsPacked();
}
#endif

size_t WorldPackets::Movement::MoveTeleport::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(moverGuid) + /*packed*/
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
           sizeof(movementCounter) +
#endif
           GetMovementInfoSize(movementInfo);
}

void WorldPackets::Movement::MoveTeleport::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << moverGuid.WriteAsPackedClientBuildAware();
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    buffer << movementCounter;
#endif
    buffer << movementInfo;
}

size_t WorldPackets::Movement::MoveKnockBack::EstimateFinalSize() const
{
    return
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_3_1
           sizeof(uint8) + sizeof(moverGuid) + /*packed*/
#endif
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
           sizeof(movementCounter) +
#endif
           sizeof(vcos) +
           sizeof(vsin) +
           sizeof(speedXY) +
           sizeof(speedZ);
}

void WorldPackets::Movement::MoveKnockBack::AppendBodyTo(ByteBuffer& buffer) const
{
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_3_1
    buffer << moverGuid.WriteAsPackedClientBuildAware();
#endif
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    buffer << movementCounter;
#endif
    buffer << vcos;
    buffer << vsin;
    buffer << speedXY;
    buffer << speedZ;
}

size_t WorldPackets::Movement::MoveUpdateKnockBack::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(moverGuid) + /*packed*/
           GetMovementInfoSize(movementInfo) +
           sizeof(vcos) +
           sizeof(vsin) +
           sizeof(speedXY) +
           sizeof(speedZ);
}

void WorldPackets::Movement::MoveUpdateKnockBack::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << moverGuid.WriteAsPackedClientBuildAware();
    buffer << movementInfo;
    buffer << vcos;
    buffer << vsin;
    buffer << speedXY;
    buffer << speedZ;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
size_t WorldPackets::Movement::MoveSkipTime::EstimateFinalSize() const
{
    return sizeof(uint8) + sizeof(moverGuid) + /*packed*/
           sizeof(lag);
}

void WorldPackets::Movement::MoveSkipTime::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << moverGuid.WriteAsPacked();
    buffer << lag;
}
#endif

size_t WorldPackets::Movement::MonsterMove::EstimateFinalSize() const
{
    // Only an estimate, not all fields are sent for every type.
    return sizeof(uint8) + sizeof(moverGuid) + /*packed*/
           sizeof(uint8) + sizeof(transportGuid) + /*packed*/
           sizeof(startPosition) +
           sizeof(splineId) +
           sizeof(moveType) +
           sizeof(facingSpot) +
           sizeof(splineFlags) +
           sizeof(duration) +
           sizeof(uint32) + /*points count*/
           points.size() * sizeof(G3D::Vector3);
}

void WorldPackets::Movement::MonsterMove::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << moverGuid.WriteAsPackedClientBuildAware();
    if (opcode == SMSG_MONSTER_MOVE_TRANSPORT)
        buffer << transportGuid.WriteAsPackedClientBuildAware();
    buffer << startPosition.x << startPosition.y << startPosition.z;
    buffer << splineId;
    buffer << uint8(moveType);

    switch (moveType)
    {
        case MONSTER_MOVE_NORMAL:
            break;
        case MONSTER_MOVE_STOP:
            return; // end of packet
        case MONSTER_MOVE_FACING_SPOT:
            buffer << facingSpot.x << facingSpot.y << facingSpot.z;
            break;
        case MONSTER_MOVE_FACING_TARGET:
            buffer << facingTarget;
            break;
        case MONSTER_MOVE_FACING_ANGLE:
            buffer << facingAngle;
            break;
    }

    buffer << splineFlags;
    buffer << duration;
    buffer << uint32(points.size());
    if (points.empty())
        return;

    if (splineFlags & ::Movement::MoveSplineFlag::Mask_CatmullRom)
    {
        for (auto const& point : points)
            buffer << point.x << point.y << point.z;
        return;
    }

    // Linear paths start with the destination, followed by the packed offsets of the other points to it.
    G3D::Vector3 const& destination = points.back();
    buffer << destination.x << destination.y << destination.z;
    for (size_t i = 0; i + 1 < points.size(); ++i)
    {
        G3D::Vector3 offset = destination - points[i];
        // [-ZERO] The client freezes when it gets a zero offset.
        if (fabs(offset.x) < 0.25 && fabs(offset.y) < 0.25 && fabs(offset.z) < 0.25)
        {
            if (offset.z < 0)
                offset.z += 0.51f;
            else
                offset.z += 0.26f;
        }
        buffer.appendPackXYZ(offset.x, offset.y, offset.z);
    }
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
size_t WorldPackets::Movement::CompressedMoves::EstimateFinalSize() const
{
    return sizeof(uncompressedSize) +
           compressedData.size();
}

void WorldPackets::Movement::CompressedMoves::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << uncompressedSize;
    buffer.append(compressedData);
}
#endif
