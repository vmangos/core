#ifndef MANGOS_PACKETS_MOVEMENT_H
#define MANGOS_PACKETS_MOVEMENT_H

#include "Packet.h"
#include "MovementInfo.h"
#include "G3D/Vector3.h"
#include <vector>

namespace WorldPackets { namespace Movement
{
    class MovementPacket final : public ClientPacket
    {
    public:
        MovementInfo movementInfo;

        MovementPacket() : ClientPacket(OPCODE_WILL_BE_SET_IN_READ_FUNCTION) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class MoveTimeSkipped final : public ClientPacket
    {
    public:
        ObjectGuid guid;
        uint32     lag = 0;

        MoveTimeSkipped() : ClientPacket(CMSG_MOVE_TIME_SKIPPED) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class MoveTeleportAck final : public ClientPacket
    {
    public:
        ObjectGuid guid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        uint32     movementCounter = 0;
#endif
        uint32     time = 0;

        MoveTeleportAck() : ClientPacket(MSG_MOVE_TELEPORT_ACK) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    // Used for CMSG_FORCE_RUN_SPEED_CHANGE_ACK, CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK,
    // CMSG_FORCE_SWIM_SPEED_CHANGE_ACK, CMSG_FORCE_WALK_SPEED_CHANGE_ACK,
    // CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK, CMSG_FORCE_TURN_RATE_CHANGE_ACK
    class MoveSpeedAck final : public ClientPacket
    {
    public:
        ObjectGuid   guid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        uint32       movementCounter = 0;
#endif
        MovementInfo movementInfo;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
        float        speed = 0.0f;
#endif

        MoveSpeedAck() : ClientPacket(OPCODE_WILL_BE_SET_IN_READ_FUNCTION) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    // Used for CMSG_MOVE_HOVER_ACK, CMSG_MOVE_FEATHER_FALL_ACK, CMSG_MOVE_WATER_WALK_ACK
    class MoveFlagChangeAck final : public ClientPacket
    {
    public:
        ObjectGuid   guid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        uint32       movementCounter = 0;
#endif
        MovementInfo movementInfo;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
        bool         apply = false;
#endif

        MoveFlagChangeAck() : ClientPacket(OPCODE_WILL_BE_SET_IN_READ_FUNCTION) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    // Used for CMSG_FORCE_MOVE_ROOT_ACK, CMSG_FORCE_MOVE_UNROOT_ACK
    class MoveRootAck final : public ClientPacket
    {
    public:
        ObjectGuid   guid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        uint32       movementCounter = 0;
#endif
        MovementInfo movementInfo;

        MoveRootAck() : ClientPacket(OPCODE_WILL_BE_SET_IN_READ_FUNCTION) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class MoveKnockBackAck final : public ClientPacket
    {
    public:
        ObjectGuid   guid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        uint32       movementCounter = 0;
#endif
        MovementInfo movementInfo;

        MoveKnockBackAck() : ClientPacket(CMSG_MOVE_KNOCK_BACK_ACK) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class MoveSplineDone final : public ClientPacket
    {
    public:
        MovementInfo movementInfo;
        uint32       splineId = 0;

        MoveSplineDone() : ClientPacket(CMSG_MOVE_SPLINE_DONE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class MoveNotActiveMover final : public ClientPacket
    {
    public:
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        ObjectGuid   oldMoverGuid;
#endif
        MovementInfo movementInfo;

        MoveNotActiveMover() : ClientPacket(CMSG_MOVE_NOT_ACTIVE_MOVER) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    // --- Server Packets ---

    class MountSpecialAnim final : public ServerPacket
    {
    public:
        ObjectGuid mountedUnitGuid;

        MountSpecialAnim() : ServerPacket(SMSG_MOUNTSPECIAL_ANIM) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // Used for all MSG_MOVE_* opcodes that only consist of the movement info, like MSG_MOVE_HEARTBEAT, MSG_MOVE_STOP,
    // MSG_MOVE_TELEPORT, MSG_MOVE_FALL_LAND, MSG_MOVE_ROOT, MSG_MOVE_UNROOT, MSG_MOVE_WATER_WALK, MSG_MOVE_HOVER,
    // MSG_MOVE_FEATHER_FALL, MSG_MOVE_SET_RUN_MODE, MSG_MOVE_SET_WALK_MODE and the ones relayed from other players
    class MoveUpdate final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid;
        MovementInfo movementInfo;

        explicit MoveUpdate(uint16 opcode) : ServerPacket(opcode) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // Used for MSG_MOVE_SET_WALK_SPEED, MSG_MOVE_SET_RUN_SPEED, MSG_MOVE_SET_RUN_BACK_SPEED,
    // MSG_MOVE_SET_SWIM_SPEED, MSG_MOVE_SET_SWIM_BACK_SPEED, MSG_MOVE_SET_TURN_RATE
    class MoveUpdateSpeed final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid;
        MovementInfo movementInfo;
        float speed = 0.0f; // yards per second, or radians per second for the turn rate

        explicit MoveUpdateSpeed(uint16 opcode) : ServerPacket(opcode) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    // Used for SMSG_SPLINE_SET_WALK_SPEED, SMSG_SPLINE_SET_RUN_SPEED, SMSG_SPLINE_SET_RUN_BACK_SPEED,
    // SMSG_SPLINE_SET_SWIM_SPEED, SMSG_SPLINE_SET_SWIM_BACK_SPEED, SMSG_SPLINE_SET_TURN_RATE
    class MoveSplineSetSpeed final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid;
        float speed = 0.0f; // yards per second, or radians per second for the turn rate

        explicit MoveSplineSetSpeed(uint16 opcode) : ServerPacket(opcode) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    // Used for SMSG_FORCE_WALK_SPEED_CHANGE, SMSG_FORCE_RUN_SPEED_CHANGE, SMSG_FORCE_RUN_BACK_SPEED_CHANGE,
    // SMSG_FORCE_SWIM_SPEED_CHANGE, SMSG_FORCE_SWIM_BACK_SPEED_CHANGE, SMSG_FORCE_TURN_RATE_CHANGE
    class MoveSetSpeed final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        uint32 movementCounter = 0; // sent back by the client in the ack
#endif
        float speed = 0.0f; // yards per second, or radians per second for the turn rate

        explicit MoveSetSpeed(uint16 opcode) : ServerPacket(opcode) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // Used for SMSG_FORCE_MOVE_ROOT, SMSG_FORCE_MOVE_UNROOT, SMSG_MOVE_WATER_WALK, SMSG_MOVE_LAND_WALK,
    // SMSG_MOVE_SET_HOVER, SMSG_MOVE_UNSET_HOVER, SMSG_MOVE_FEATHER_FALL, SMSG_MOVE_NORMAL_FALL
    class MoveSetFlag final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        uint32 movementCounter = 0; // sent back by the client in the ack
#endif

        explicit MoveSetFlag(uint16 opcode) : ServerPacket(opcode) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    // Used for SMSG_SPLINE_MOVE_ROOT, SMSG_SPLINE_MOVE_UNROOT, SMSG_SPLINE_MOVE_WATER_WALK, SMSG_SPLINE_MOVE_LAND_WALK,
    // SMSG_SPLINE_MOVE_FEATHER_FALL, SMSG_SPLINE_MOVE_NORMAL_FALL, SMSG_SPLINE_MOVE_SET_HOVER, SMSG_SPLINE_MOVE_UNSET_HOVER,
    // SMSG_SPLINE_MOVE_START_SWIM, SMSG_SPLINE_MOVE_STOP_SWIM, SMSG_SPLINE_MOVE_SET_RUN_MODE, SMSG_SPLINE_MOVE_SET_WALK_MODE
    class MoveSplineSetFlag final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid;

        explicit MoveSplineSetFlag(uint16 opcode) : ServerPacket(opcode) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class MoveTeleport final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        uint32 movementCounter = 0; // sent back by the client in the ack
#endif
        MovementInfo movementInfo; // contains the destination

        explicit MoveTeleport() : ServerPacket(MSG_MOVE_TELEPORT_ACK) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class MoveKnockBack final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid; // only sent since 1.4, older clients always move the own player
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        uint32 movementCounter = 0; // sent back by the client in the ack
#endif
        float vcos = 0.0f;    // x direction
        float vsin = 0.0f;    // y direction
        float speedXY = 0.0f; // horizontal speed
        float speedZ = 0.0f;  // vertical speed, negative is up

        explicit MoveKnockBack() : ServerPacket(SMSG_MOVE_KNOCK_BACK) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class MoveUpdateKnockBack final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid;
        MovementInfo movementInfo;
        float vcos = 0.0f;    // x direction
        float vsin = 0.0f;    // y direction
        float speedXY = 0.0f; // horizontal speed
        float speedZ = 0.0f;  // vertical speed, negative is up

        explicit MoveUpdateKnockBack() : ServerPacket(MSG_MOVE_KNOCK_BACK) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    class MoveSkipTime final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid;
        uint32 lag = 0; // in milliseconds

        explicit MoveSkipTime() : ServerPacket(MSG_MOVE_TIME_SKIPPED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    enum MonsterMoveType : uint8
    {
        MONSTER_MOVE_NORMAL        = 0,
        MONSTER_MOVE_STOP          = 1,
        MONSTER_MOVE_FACING_SPOT   = 2,
        MONSTER_MOVE_FACING_TARGET = 3,
        MONSTER_MOVE_FACING_ANGLE  = 4
    };

    // Used for SMSG_MONSTER_MOVE and SMSG_MONSTER_MOVE_TRANSPORT
    class MonsterMove final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid;
        ObjectGuid transportGuid; // only SMSG_MONSTER_MOVE_TRANSPORT, all positions are relative to the transport then
        G3D::Vector3 startPosition;
        uint32 splineId = 0;
        MonsterMoveType moveType = MONSTER_MOVE_NORMAL;
        G3D::Vector3 facingSpot; // only MONSTER_MOVE_FACING_SPOT
        ObjectGuid facingTarget; // only MONSTER_MOVE_FACING_TARGET
        float facingAngle = 0.0f; // only MONSTER_MOVE_FACING_ANGLE

        // The fields below are not sent for MONSTER_MOVE_STOP.
        uint32 splineFlags = 0; // MoveSplineFlag
        uint32 duration = 0; // in milliseconds
        std::vector<G3D::Vector3> points; // without the start position, last one is the destination

        explicit MonsterMove(uint16 opcode) : ServerPacket(opcode) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
    class CompressedMoves final : public ServerPacket
    {
    public:
        uint32 uncompressedSize = 0;
        ByteBuffer compressedData; // zlib stream of the batched packets, each one is uint8 size (with opcode), uint16 opcode, body

        explicit CompressedMoves() : ServerPacket(SMSG_COMPRESSED_MOVES) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

}} // namespace WorldPackets::Movement

#endif // MANGOS_PACKETS_MOVEMENT_H
