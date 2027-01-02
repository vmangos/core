#ifndef MANGOS_PACKETS_MISC_H
#define MANGOS_PACKETS_MISC_H

#include "Packet.h"
#include "ObjectGuid.h"
#include "SharedDefines.h"
#include "nonstd/optional.hpp"
#include <string>
#include <vector>
#include <array>

namespace WorldPackets { namespace Misc
{
    class WorldTeleport final : public ClientPacket
    {
    public:
        uint32 timeMs;
        WorldLocation location;

        explicit WorldTeleport() : ClientPacket(CMSG_WORLD_TELEPORT), timeMs(0) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class StandStateChange final : public ClientPacket
    {
    public:
        uint32 animState = 0;

        explicit StandStateChange() : ClientPacket(CMSG_STANDSTATECHANGE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class AreaTrigger final : public ClientPacket
    {
    public:
        uint32 triggerId = 0;

        explicit AreaTrigger() : ClientPacket(CMSG_AREATRIGGER) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class Inspect final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit Inspect() : ClientPacket(CMSG_INSPECT) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class GameObjectUse final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit GameObjectUse() : ClientPacket(CMSG_GAMEOBJ_USE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class Emote final : public ClientPacket
    {
    public:
        uint32 emote = 0;

        explicit Emote() : ClientPacket(CMSG_EMOTE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class TextEmote final : public ClientPacket
    {
    public:
        uint32 textEmote = 0;
        uint32 emoteNum = 0;
        ObjectGuid guid;

        explicit TextEmote() : ClientPacket(CMSG_TEXT_EMOTE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SetSelection final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit SetSelection() : ClientPacket(CMSG_SET_SELECTION) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SetTarget final : public ClientPacket
    {
    public:
        ObjectGuid guid;

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_6_1
        explicit SetTarget() : ClientPacket(CMSG_SET_TARGET_OBSOLETE) {}
#else
        explicit SetTarget() : ClientPacket(CMSG_SET_TARGET) {}
#endif
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };


    class FarSight final : public ClientPacket
    {
    public:
        uint8 op = 0;

        explicit FarSight() : ClientPacket(CMSG_FAR_SIGHT) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class TutorialFlag final : public ClientPacket
    {
    public:
        uint32 iFlag = 0;

        explicit TutorialFlag() : ClientPacket(CMSG_TUTORIAL_FLAG) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SetActionButton final : public ClientPacket
    {
    public:
        uint8 button = 0;
        uint32 packetData = 0;

        explicit SetActionButton() : ClientPacket(CMSG_SET_ACTION_BUTTON) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class InspectHonorStats final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit InspectHonorStats() : ClientPacket(MSG_INSPECT_HONOR_STATS) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SetActiveMover final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit SetActiveMover() : ClientPacket(CMSG_SET_ACTIVE_MOVER) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SetFactionAtWar final : public ClientPacket
    {
    public:
        uint32 repListId = 0;
        uint8 flag = 0;

        explicit SetFactionAtWar() : ClientPacket(CMSG_SET_FACTION_ATWAR) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    class SetFactionInactive final : public ClientPacket
    {
    public:
        uint32 replistid = 0;
        uint8 inactive = 0;

        explicit SetFactionInactive() : ClientPacket(CMSG_SET_FACTION_INACTIVE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
#endif

    class ZoneUpdate final : public ClientPacket
    {
    public:
        uint32 newZone = 0;

        explicit ZoneUpdate() : ClientPacket(CMSG_ZONEUPDATE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ReclaimCorpse final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit ReclaimCorpse() : ClientPacket(CMSG_RECLAIM_CORPSE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ChatIgnored final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit ChatIgnored() : ClientPacket(CMSG_CHAT_IGNORED) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ResurrectResponse final : public ClientPacket
    {
    public:
        ObjectGuid resurrectorGuid; // the guid of the player who rezzed me
        bool accept = false;

        explicit ResurrectResponse() : ClientPacket(CMSG_RESURRECT_RESPONSE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ItemTextQuery final : public ClientPacket
    {
    public:
        uint32 itemTextId = 0;
        ObjectGuid guid; // item or mail where client saw the text

        explicit ItemTextQuery() : ClientPacket(CMSG_ITEM_TEXT_QUERY) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SummonResponse final : public ClientPacket
    {
    public:
        ObjectGuid summonerGuid;

        explicit SummonResponse() : ClientPacket(CMSG_SUMMON_RESPONSE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class SetActionBarToggles final : public ClientPacket
    {
    public:
        uint8 actionBar = 0;

        explicit SetActionBarToggles() : ClientPacket(CMSG_SET_ACTIONBAR_TOGGLES) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class MeetingStoneJoin final : public ClientPacket
    {
    public:
        ObjectGuid guid;

        explicit MeetingStoneJoin() : ClientPacket(CMSG_MEETINGSTONE_JOIN) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class TeleportToUnit final : public ClientPacket
    {
    public:
        std::string playerName;

        explicit TeleportToUnit() : ClientPacket(CMSG_TELEPORT_TO_UNIT) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class RequestAccountData final : public ClientPacket
    {
    public:
        uint32 type = 0;

        explicit RequestAccountData() : ClientPacket(CMSG_REQUEST_ACCOUNT_DATA) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class UpdateAccountData final : public ClientPacket
    {
    public:
        uint32             type = 0;
        uint32             decompressedSize = 0;
        std::vector<uint8> compressedData;

        explicit UpdateAccountData() : ClientPacket(CMSG_UPDATE_ACCOUNT_DATA) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    class SetWatchedFaction final : public ClientPacket
    {
    public:
        int32 repId = 0;

        explicit SetWatchedFaction() : ClientPacket(CMSG_SET_WATCHED_FACTION) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
#endif

    class MoveSetRawPosition final : public ClientPacket
    {
    public:
        Position location;

        MoveSetRawPosition() : ClientPacket(OPCODE_WILL_BE_SET_IN_READ_FUNCTION) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class TogglePvP final : public ClientPacket
    {
    public:
        nonstd::optional<bool> targetState;

        explicit TogglePvP() : ClientPacket(CMSG_TOGGLE_PVP) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class Who final : public ClientPacket
    {
    public:
        // client limits
        static constexpr uint32 MaxZones = 10;
        static constexpr uint32 MaxStrings = 4;

        uint32                   levelMin = 0;
        uint32                   levelMax = 0;
        std::string              playerName;
        std::string              guildName;
        uint32                   raceMask = 0;
        uint32                   classMask = 0;
        std::vector<uint32>      zoneIds;
        std::vector<std::string> searchTerms;

        explicit Who() : ClientPacket(CMSG_WHO) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class Bug final : public ClientPacket
    {
    public:
        uint32      suggestion = 0;
        std::string content;
        std::string type;

        explicit Bug() : ClientPacket(CMSG_BUG) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
    class LookingForGroup final : public ClientPacket
    {
    public:
        uint32 slot = 0;    // what to search for, (type << 24) | entry. Always 0 from the original client, it combines type and entry incorrectly
        uint32 classId = 0; // 0 for any class

        explicit LookingForGroup() : ClientPacket(MSG_LOOKING_FOR_GROUP) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
#endif

    class SetLookingForGroup final : public ClientPacket
    {
    public:
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
        static constexpr uint32 MAX_SLOTS_COUNT = 3;

        std::array<uint32, MAX_SLOTS_COUNT> slots {}; // (type << 24) | entry, 0 if the slot is empty
        std::string comment;                          // at most 128 bytes, including null terminator
#else
        uint32 isLookingForGroup = 0;
#endif

        explicit SetLookingForGroup() : ClientPacket(CMSG_SET_LOOKING_FOR_GROUP) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

    class ZoneMap final : public ClientPacket
    {
    public:
        uint8 enabled = 0; // console command zoneBoundary

        explicit ZoneMap() : ClientPacket(CMSG_ZONE_MAP) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
    class MinigameMove final : public ClientPacket
    {
    public:
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        ObjectGuid gameGuid;
#endif
        uint8 moveType = 0;
        uint32 param = 0; // board cell for TicTacToe

        explicit MinigameMove() : ClientPacket(CMSG_MINIGAME_MOVE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
#endif

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    class BuyLotteryTicket final : public ClientPacket
    {
    public:
        uint32 randomTicketsCount = 0; // 0 if the player chose the numbers
        uint32 numbersMask = 0;        // the 4 chosen numbers, bit 0 is number 1. 0 for random tickets

        explicit BuyLotteryTicket() : ClientPacket(CMSG_BUY_LOTTERY_TICKET_OBSOLETE) {}
        void ReadFromWorldPacket(WorldPacket& recv_data) override;
    };
#endif

    // --- Server Packets ---

    // SMSG_MEETINGSTONE_MEMBER_ADDED: notifies group members that a new player was added via LFG
    class MeetingstoneMemberAdded final : public ServerPacket
    {
    public:
        ObjectGuid playerGuid; // guid of the player that was added

        explicit MeetingstoneMemberAdded() : ServerPacket(SMSG_MEETINGSTONE_MEMBER_ADDED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // SMSG_MEETINGSTONE_IN_PROGRESS: empty body; sent periodically while the LFG queue is still searching
    class MeetingstoneInProgress final : public ServerPacket
    {
    public:
        explicit MeetingstoneInProgress() : ServerPacket(SMSG_MEETINGSTONE_IN_PROGRESS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // SMSG_MEETINGSTONE_COMPLETE: empty body; sent when the LFG search completes successfully
    class MeetingstoneComplete final : public ServerPacket
    {
    public:
        explicit MeetingstoneComplete() : ServerPacket(SMSG_MEETINGSTONE_COMPLETE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LogoutComplete final : public ServerPacket
    {
    public:
        explicit LogoutComplete() : ServerPacket(SMSG_LOGOUT_COMPLETE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LogoutCancelAck final : public ServerPacket
    {
    public:
        explicit LogoutCancelAck() : ServerPacket(SMSG_LOGOUT_CANCEL_ACK) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class TutorialFlags final : public ServerPacket
    {
    public:
        static constexpr uint32 MAX_TUTORIAL_FLAGS_COUNT = 8;
        std::array<uint32, MAX_TUTORIAL_FLAGS_COUNT> flags {}; // bitmask of the tutorials already seen

        explicit TutorialFlags() : ServerPacket(SMSG_TUTORIAL_FLAGS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ActionButtons final : public ServerPacket
    {
    public:
        static constexpr uint32 MAX_ACTION_BUTTONS_COUNT = 120;
        std::array<uint32, MAX_ACTION_BUTTONS_COUNT> buttons {}; // packed action and type, 0 if the button is empty

        explicit ActionButtons() : ServerPacket(SMSG_ACTION_BUTTONS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class StandStateUpdate final : public ServerPacket
    {
    public:
        uint8 standState = 0;

        explicit StandStateUpdate() : ServerPacket(SMSG_STANDSTATE_UPDATE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
    class PlayTimeWarning final : public ServerPacket
    {
    public:
        uint32 flag = 0;
        int32 timeLeftInSeconds = 0;

        explicit PlayTimeWarning() : ServerPacket(SMSG_PLAY_TIME_WARNING) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class LogoutResponse final : public ServerPacket
    {
    public:
        uint32 reason = 0;
        uint8 instant = 0;

        explicit LogoutResponse() : ServerPacket(SMSG_LOGOUT_RESPONSE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PlayedTime final : public ServerPacket
    {
    public:
        uint32 totalPlayedTime = 0;
        uint32 levelPlayedTime = 0;

        explicit PlayedTime() : ServerPacket(SMSG_PLAYED_TIME) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class InspectResponse final : public ServerPacket
    {
    public:
        ObjectGuid guid;

        explicit InspectResponse() : ServerPacket(SMSG_INSPECT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct WhoListEntry
    {
        std::string playerName; // max 0x30 bytes in the client, including null terminator
        std::string guildName;  // max 0x60 bytes in the client, including null terminator
        uint32 level = 0;
        uint32 classId = 0;
        uint32 raceId = 0;
        uint32 zoneId = 0;
#if SUPPORTED_CLIENT_BUILD <= CLIENT_BUILD_1_8_4
        uint32 partyStatus = 0; // not actually displayed anywhere
#endif
    };

    class WhoResponse final : public ServerPacket
    {
    public:
        std::vector<WhoListEntry> players; // max 50 in the client
        uint32 onlineCount = 0;

        explicit WhoResponse() : ServerPacket(SMSG_WHO) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class WhoisResponse final : public ServerPacket
    {
    public:
        std::string message; // max CString length allowed: 256

        explicit WhoisResponse() : ServerPacket(SMSG_WHOIS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class UpdateAccountDataResponse final : public ServerPacket
    {
    public:
        uint32 type = 0;
        uint32 decompressedLength = 0;
        std::vector<uint8> compressedData;

        explicit UpdateAccountDataResponse() : ServerPacket(SMSG_UPDATE_ACCOUNT_DATA) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class AccountDataMd5 final : public ServerPacket
    {
    public:
        std::vector<std::array<uint8, 16>> hashes; // one per account data type: 5 up to 1.8.4, 8 in later clients

        explicit AccountDataMd5() : ServerPacket(SMSG_ACCOUNT_DATA_MD5) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class InspectHonorStatsResponse final : public ServerPacket
    {
    public:
        ObjectGuid playerGuid;
        uint8 highestRank = 0;          // Highest Rank
        uint32 sessionKills = 0;        // Today Honorable and Dishonorable Kills
        uint16 yesterdayHK = 0;         // Yesterday Honorable Kills
        uint16 unknownOld1 = 0;         // Unknown (deprecated, yesterday dishonourable?)
        uint16 lastWeekHK = 0;          // Last Week Honorable Kills
        uint16 unknownOld2 = 0;         // Unknown (deprecated, last week dishonourable?)
#if SUPPORTED_CLIENT_BUILD >= CLIENT_BUILD_1_6_1
        uint16 thisWeekHK = 0;          // This Week Honorable kills
        uint16 unknownOld3 = 0;         // Unknown (deprecated, this week dishonourable?)
#endif
        uint32 lifetimeHK = 0;          // Lifetime Honorable Kills
        uint32 lifetimeDHK = 0;         // Lifetime Dishonorable Kills
        uint32 yesterdayHonor = 0;      // Yesterday Honor
        uint32 lastWeekHonor = 0;       // Last Week Honor
#if SUPPORTED_CLIENT_BUILD >= CLIENT_BUILD_1_6_1
        uint32 thisWeekHonor = 0;       // This Week Honor
#endif
        uint32 lastWeekRank = 0;        // Last Week Standing
#if SUPPORTED_CLIENT_BUILD >= CLIENT_BUILD_1_6_1
        uint8 rankBar = 0;              // Rank progress bar
#endif

        explicit InspectHonorStatsResponse() : ServerPacket(MSG_INSPECT_HONOR_STATS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
    class WeatherUpdate final : public ServerPacket
    {
    public:
        uint32 weatherType = 0;
        float grade = 0.0f;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
        uint32 soundId = 0;
#endif
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        bool instantChange = false;     // true = instant change, false = smooth change
#endif

        explicit WeatherUpdate() : ServerPacket(SMSG_WEATHER) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class ServerMessage final : public ServerPacket
    {
    public:
        uint32 messageType = 0;
        std::string text;

        explicit ServerMessage() : ServerPacket(SMSG_SERVER_MESSAGE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_5_1
    class MeetingstoneJoinFailed final : public ServerPacket
    {
    public:
        uint8 reason = 0;

        explicit MeetingstoneJoinFailed() : ServerPacket(SMSG_MEETINGSTONE_JOINFAILED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class MeetingstoneSetQueue final : public ServerPacket
    {
    public:
        ObjectGuid meetingStoneGuid; // only sent up to 1.4, where empty means not in queue, and a new guid means joined the queue
        uint32 areaId = 0;
        uint8 status = 0;            // only sent since 1.5, see MeetingstoneQueueStatus

        explicit MeetingstoneSetQueue() : ServerPacket(SMSG_MEETINGSTONE_SETQUEUE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LookingForGroupResult final : public ServerPacket
    {
    public:
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_8_4
        struct PlayerEntry
        {
            static constexpr uint32 MAX_SLOTS_COUNT = 3;

            std::string name;     // client reads at most 48 bytes, including null terminator
            uint32 level = 0;
            uint32 classId = 0;
            std::array<uint32, MAX_SLOTS_COUNT> slots {}; // (type << 24) | entry, 0 if the slot is empty. Entry is a quest id for type 3, otherwise an id from LfgDungeons.dbc
            std::string comment;  // client reads at most 128 bytes, including null terminator
        };

        uint32 totalCount = 0;            // total number of matching players, can be more than are listed
        std::vector<PlayerEntry> players; // client shows at most 50
#else
        uint32 isLookingForGroup = 0; // own status of the player, 0 or 1
#endif

        explicit LookingForGroupResult() : ServerPacket(MSG_LOOKING_FOR_GROUP) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PvpCredit final : public ServerPacket
    {
    public:
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_2_4
        int32 honor = 0;          // Amount of honor gained
#else
        float honor = 0.0f;       // Amount of honor gained
#endif
        ObjectGuid victimGuid;    // GUID of the killed unit (empty if no victim), only sent since 1.4
        int32 victimRank = 0;     // Rank of the victim (0 = no rank, 19 = racial leader), only sent since 1.4

        explicit PvpCredit() : ServerPacket(SMSG_PVP_CREDIT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct ForcedReactionEntry
    {
        uint32 factionId = 0;       // Faction ID (Faction.dbc)
        uint32 reputationRank = 0;  // Reputation rank
    };

    class SetForcedReactions final : public ServerPacket
    {
    public:
        std::vector<ForcedReactionEntry> forcedReactions;

        explicit SetForcedReactions() : ServerPacket(SMSG_SET_FORCED_REACTIONS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct FactionStandingEntry
    {
        uint32 reputationListId = 0; // Reputation list ID
        int32 standing = 0;          // Reputation standing
    };

    class SetFactionStanding final : public ServerPacket  // last check 2.4.0
    {
    public:
        std::vector<FactionStandingEntry> factionStandings;

        explicit SetFactionStanding() : ServerPacket(SMSG_SET_FACTION_STANDING) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct FactionInitEntry
    {
        uint8 flags = 0;    // Faction flags
        int32 standing = 0; // Reputation standing
    };

    class InitializeFactions final : public ServerPacket
    {
    public:
        static constexpr uint32 MAX_FACTION_COUNT = 64;
        std::array<FactionInitEntry, MAX_FACTION_COUNT> factions;

        explicit InitializeFactions() : ServerPacket(SMSG_INITIALIZE_FACTIONS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SetFactionVisible final : public ServerPacket
    {
    public:
        uint32 reputationListId = 0;

        explicit SetFactionVisible() : ServerPacket(SMSG_SET_FACTION_VISIBLE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PlayMusic final : public ServerPacket
    {
    public:
        uint32 musicId = 0;

        explicit PlayMusic() : ServerPacket(SMSG_PLAY_MUSIC) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PlaySound final : public ServerPacket
    {
    public:
        uint32 soundId = 0;

        explicit PlaySound() : ServerPacket(SMSG_PLAY_SOUND) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class Notification final : public ServerPacket
    {
    public:
        std::string message; // Notification message

        explicit Notification() : ServerPacket(SMSG_NOTIFICATION) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class AreaTriggerMessage final : public ServerPacket
    {
    public:
        std::string message;

        explicit AreaTriggerMessage() : ServerPacket(SMSG_AREA_TRIGGER_MESSAGE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    /** Tell a client to invalidate all cached entries for a given player (like the name) */
    class InvalidatePlayer final : public ServerPacket
    {
    public:
        ObjectGuid playerGuid;

        explicit InvalidatePlayer() : ServerPacket(SMSG_INVALIDATE_PLAYER) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class AiReaction final : public ServerPacket
    {
    public:
        ObjectGuid unitGuid;
        uint32 reaction = 0; // AIReactionType enum value

        explicit AiReaction() : ServerPacket(SMSG_AI_REACTION) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ZoneUnderAttack final : public ServerPacket
    {
    public:
        uint32 areaId = 0; // area id that is under attack

        explicit ZoneUnderAttack() : ServerPacket(SMSG_ZONE_UNDER_ATTACK) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    class DefenseMessage final : public ServerPacket
    {
    public:
        uint32 zoneId = 0;
        std::string message;

        explicit DefenseMessage() : ServerPacket(SMSG_DEFENSE_MESSAGE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class PlayObjectSound final : public ServerPacket
    {
    public:
        uint32 soundId = 0;
        ObjectGuid sourceGuid; // object that is playing the sound

        explicit PlayObjectSound() : ServerPacket(SMSG_PLAY_OBJECT_SOUND) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class GameObjectSpawnAnim final : public ServerPacket
    {
    public:
        ObjectGuid gameObjectGuid;

        explicit GameObjectSpawnAnim() : ServerPacket(SMSG_GAMEOBJECT_SPAWN_ANIM) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class GameObjectDespawnAnim final : public ServerPacket
    {
    public:
        ObjectGuid gameObjectGuid;

        explicit GameObjectDespawnAnim() : ServerPacket(SMSG_GAMEOBJECT_DESPAWN_ANIM) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class GameObjectCustomAnim final : public ServerPacket
    {
    public:
        ObjectGuid gameObjectGuid;
        uint32 animId = 0; // custom animation index (0-3)

        explicit GameObjectCustomAnim() : ServerPacket(SMSG_GAMEOBJECT_CUSTOM_ANIM) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class GameObjectResetState final : public ServerPacket
    {
    public:
        ObjectGuid gameObjectGuid;

        explicit GameObjectResetState() : ServerPacket(SMSG_GAMEOBJECT_RESET_STATE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class GameObjectPageText final : public ServerPacket
    {
    public:
        ObjectGuid gameObjectGuid;

        explicit GameObjectPageText() : ServerPacket(SMSG_GAMEOBJECT_PAGETEXT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class FishNotHooked final : public ServerPacket
    {
    public:
        explicit FishNotHooked() : ServerPacket(SMSG_FISH_NOT_HOOKED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class FishEscaped final : public ServerPacket
    {
    public:
        explicit FishEscaped() : ServerPacket(SMSG_FISH_ESCAPED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class StartMirrorTimer final : public ServerPacket
    {
    public:
        uint32 timerType = 0;   // mirror timer type (breath, fatigue, environmental)
        uint32 remaining = 0;   // remaining time in ms
        uint32 duration = 0;    // full timer duration in ms
        int32 scale = 0;        // rate of change (-1 = decreasing, 10 = increasing)
        bool paused = false;
        uint32 spellId = 0;     // spell causing the timer (nullptr if no spell)

        explicit StartMirrorTimer() : ServerPacket(SMSG_START_MIRROR_TIMER) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class StopMirrorTimer final : public ServerPacket
    {
    public:
        uint32 timerType = 0; // mirror timer type to stop

        explicit StopMirrorTimer() : ServerPacket(SMSG_STOP_MIRROR_TIMER) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // Note: Default UI handler for this is bugged, args don't match.
    // Use StartMirrorTimer (SMSG_START_MIRROR_TIMER) to avoid lua errors.
    class PauseMirrorTimer final : public ServerPacket
    {
    public:
        uint32 timerType = 0; // mirror timer type to pause/unpause
        bool paused = false;

        explicit PauseMirrorTimer() : ServerPacket(SMSG_PAUSE_MIRROR_TIMER) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    struct TransferPendingTransportInfo
    {
        TransferPendingTransportInfo(uint32 transport, uint32 map) : transportEntry(transport), oldMapId(map) {};
        uint32 transportEntry = 0;
        uint32 oldMapId = 0;
    };

    class TransferPending final : public ServerPacket
    {
    public:
        uint32 mapId = 0;
        nonstd::optional<TransferPendingTransportInfo> transportInfo;

        explicit TransferPending() : ServerPacket(SMSG_TRANSFER_PENDING) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class NewWorld final : public ServerPacket
    {
    public:
        WorldLocation location;

        explicit NewWorld() : ServerPacket(SMSG_NEW_WORLD) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LogXpGain final : public ServerPacket
    {
    public:
        ObjectGuid victimGuid;   // empty if non-kill xp
        uint32 totalXp = 0;      // total xp given (including rested bonus)
        uint8 xpType = 0;        // 0=kill xp, 1=non-kill xp
        uint32 baseXp = 0;       // xp without rested bonus (only if kill xp)
        float groupBonus = 1.0f; // group bonus factor (1=none, 0=100% group bonus; only if kill xp)

        explicit LogXpGain() : ServerPacket(SMSG_LOG_XPGAIN) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LevelUpInfo final : public ServerPacket
    {
    public:
        uint32 level = 0;
        uint32 healthGain = 0;
        uint32 powerGains[5] = {}; // up to 5 powers
        uint32 statGains[5] = {};  // stat gains for STRENGTH..SPIRIT

        explicit LevelUpInfo() : ServerPacket(SMSG_LEVELUP_INFO) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class TriggerCinematic final : public ServerPacket
    {
    public:
        uint32 cinematicSequenceId = 0;

        explicit TriggerCinematic() : ServerPacket(SMSG_TRIGGER_CINEMATIC) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PlayerSkinned final : public ServerPacket
    {
    public:
        uint8 freeRepop = 0; // always 0 (whether player can repop for free)

        explicit PlayerSkinned() : ServerPacket(SMSG_PLAYER_SKINNED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // SMSG_DURABILITY_DAMAGE_DEATH: empty body; sent when player loses durability on death
    class DurabilityDamageDeath final : public ServerPacket
    {
    public:
        explicit DurabilityDamageDeath() : ServerPacket(SMSG_DURABILITY_DAMAGE_DEATH) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // SMSG_CANCEL_AUTO_REPEAT: empty body; tells client to cancel auto-repeat
    class CancelAutoRepeat final : public ServerPacket
    {
    public:
        explicit CancelAutoRepeat() : ServerPacket(SMSG_CANCEL_AUTO_REPEAT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ExplorationExperience final : public ServerPacket
    {
    public:
        uint32 areaId = 0;
        uint32 experience = 0;

        explicit ExplorationExperience() : ServerPacket(SMSG_EXPLORATION_EXPERIENCE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    class FactionAtWarChange final : public ServerPacket
    {
    public:
        uint32 reputationId = 0;
        uint8 flags = 0; // FACTION_FLAG_AT_WAR or 0 to clear

        explicit FactionAtWarChange() : ServerPacket(SMSG_SET_FACTION_ATWAR) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class MountResult final : public ServerPacket
    {
    public:
        uint32 result = 0; // UnitMountResult enum value

        explicit MountResult() : ServerPacket(SMSG_MOUNTRESULT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class DismountResult final : public ServerPacket
    {
    public:
        uint32 result = 0; // UnitDismountResult enum value

        explicit DismountResult() : ServerPacket(SMSG_DISMOUNTRESULT) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class RaidGroupOnly final : public ServerPacket
    {
    public:
        uint32 timer = 0;     // countdown timer; 0 means show error immediately
        uint32 errorCode = 0; // error used only when timer = 0, only sent since 1.4

        explicit RaidGroupOnly() : ServerPacket(SMSG_RAID_GROUP_ONLY) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SetRestStart final : public ServerPacket
    {
    public:
        uint32 restStateTime = 0; // rest state time (always 0 in original code)

        explicit SetRestStart() : ServerPacket(SMSG_SET_REST_START) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class BindpointUpdate final : public ServerPacket
    {
    public:
        WorldLocation location;
        uint32 areaId = 0;

        explicit BindpointUpdate() : ServerPacket(SMSG_BINDPOINTUPDATE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class PlayerBound final : public ServerPacket
    {
    public:
        ObjectGuid binderGuid;
        uint32 areaId = 0;

        explicit PlayerBound() : ServerPacket(SMSG_PLAYERBOUND) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class LoginSetTimeSpeed final : public ServerPacket
    {
    public:
        uint32 gameTime = 0;
        float gameSpeedMinutesPerSecond = 0.0f; // game speed

        explicit LoginSetTimeSpeed() : ServerPacket(SMSG_LOGIN_SETTIMESPEED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class TransferAborted final : public ServerPacket
    {
    public:
        uint8 reason = 0; // transfer abort reason, only sent since 1.3

        explicit TransferAborted() : ServerPacket(SMSG_TRANSFER_ABORTED) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class SummonRequest final : public ServerPacket
    {
    public:
        ObjectGuid summonerGuid;
        uint32 zoneId = 0;           // summoner's zone
        uint32 autoDeclineDelay = 0; // time in ms before auto decline

        explicit SummonRequest() : ServerPacket(SMSG_SUMMON_REQUEST) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class CorpseReclaimDelay final : public ServerPacket
    {
    public:
        uint32 delayMs = 0; // delay in milliseconds before corpse can be reclaimed

        explicit CorpseReclaimDelay() : ServerPacket(SMSG_CORPSE_RECLAIM_DELAY) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // SMSG_EMOTE: sent to broadcast a unit's emote animation to nearby clients
    class EmoteNotify final : public ServerPacket
    {
    public:
        uint32 emoteId = 0;
        ObjectGuid unitGuid;

        explicit EmoteNotify() : ServerPacket(SMSG_EMOTE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    // SMSG_TEXT_EMOTE: sent to show the chat text of an emote to nearby clients
    class TextEmoteNotify final : public ServerPacket
    {
    public:
        ObjectGuid sourceGuid;  // player who does the emote
        uint32 textEmote = 0;   // id from EmotesText.dbc
        uint32 emoteNum = 0;
        std::string targetName; // empty if there is no target

        explicit TextEmoteNotify() : ServerPacket(SMSG_TEXT_EMOTE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    class ClientControlUpdate final : public ServerPacket
    {
    public:
        ObjectGuid moverGuid; // guid of the unit the player should control
        uint8 allowMove = 0;  // whether movement is allowed

        explicit ClientControlUpdate() : ServerPacket(SMSG_CLIENT_CONTROL_UPDATE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class UpdateWorldState final : public ServerPacket
    {
    public:
        uint32 field = 0;  // world state field id (will be uint16 on older clients)
        uint32 value = 0;  // new value (will be uint16 on older clients)

        explicit UpdateWorldState() : ServerPacket(SMSG_UPDATE_WORLD_STATE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class InitWorldStates final : public ServerPacket
    {
    public:
        uint32 mapId = 0;  // only sent since 1.5
        uint32 zoneId = 0; // only sent since 1.12
        std::vector<std::pair<uint32, int32>> states;
        void AddWorldState(uint32 state, int32 value) { states.push_back({ state, value }); }

        explicit InitWorldStates() : ServerPacket(SMSG_INIT_WORLD_STATES) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class RWhoisResponse final : public ServerPacket
    {
    public:
        struct Account
        {
            std::string name;                        // client reads at most 64 bytes, including null terminator
            uint32 currentCharacterIndex = 0;        // index in characterNames
            std::vector<std::string> characterNames; // client reads at most 48 bytes each, including null terminator
        };

        bool failed = false; // accounts are not sent if set
        std::vector<Account> accounts;

        explicit RWhoisResponse() : ServerPacket(SMSG_RWHOIS) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class BindZoneReply final : public ServerPacket
    {
    public:
        uint32 mapId = 0;
        uint32 areaId = 0; // not used by the client

        explicit BindZoneReply() : ServerPacket(SMSG_BINDZONEREPLY) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ForceActionShow final : public ServerPacket
    {
    public:
        uint32 unk1 = 0; // read but not used by the client
        uint32 unk2 = 0; // read but not used by the client

        explicit ForceActionShow() : ServerPacket(SMSG_FORCEACTIONSHOW) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class GodMode final : public ServerPacket
    {
    public:
        uint8 enabled = 0;

        explicit GodMode() : ServerPacket(SMSG_GODMODE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class GameSpeedSet final : public ServerPacket
    {
    public:
        float gameSpeedMinutesPerSecond = 0.0f;

        explicit GameSpeedSet() : ServerPacket(SMSG_GAMESPEED_SET) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class GameTimeSet final : public ServerPacket
    {
    public:
        uint32 gameTime = 0;

        explicit GameTimeSet() : ServerPacket(SMSG_GAMETIME_SET) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class GameTimeUpdate final : public ServerPacket
    {
    public:
        uint32 gameTime = 0;

        explicit GameTimeUpdate() : ServerPacket(SMSG_GAMETIME_UPDATE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ServerTime final : public ServerPacket
    {
    public:
        uint32 gameTime = 0; // client only prints it to the console

        explicit ServerTime() : ServerPacket(SMSG_SERVERTIME) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
    class MinigameSetup final : public ServerPacket
    {
    public:
        static constexpr uint8 STATUS_ENDED = 2;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        static constexpr uint32 BOARD_SIZE = 64;
        static constexpr uint8 EMPTY_CELL = 0xFF;
#endif

        ObjectGuid gameGuid;
        uint8 gameType = 1; // 1: TicTacToe, the client crashes on any other type
        uint8 status = 0;
        std::array<ObjectGuid, 2> playerGuids;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        std::array<uint8, BOARD_SIZE> board {}; // index of the player who owns the cell or EMPTY_CELL. TicTacToe uses the first 9 cells
#endif
        uint8 winner = 0; // only sent if status is STATUS_ENDED

        explicit MinigameSetup() : ServerPacket(SMSG_MINIGAME_SETUP) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
    class MinigameState final : public ServerPacket
    {
    public:
        static constexpr uint32 CELLS_COUNT = 9;

        std::array<uint8, CELLS_COUNT> cells {}; // index of the player who owns the cell or 0xFF if it is empty
        uint8 currentPlayer = 0;                 // index of the player whose turn it is

        explicit MinigameState() : ServerPacket(SMSG_MINIGAME_STATE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_11_2
    class LotteryQueryResult final : public ServerPacket
    {
    public:
        static constexpr uint32 NUMBERS_PER_DRAW = 4;

        struct Prize
        {
            uint32 money = 0;
            uint32 itemId = 0;
            uint32 itemDisplayId = 0;
        };

        struct Draw
        {
            std::array<uint32, NUMBERS_PER_DRAW> numbers {};
            uint32 age = 0; // seconds since the draw
        };

        uint32 isVendorActive = 0;
        uint32 vendorTimeLeft = 0; // in seconds, nothing after this field is sent if 0
        uint32 timeToNextDraw = 0; // in seconds
        uint32 unk1 = 0;
        uint32 unk2 = 0;
        std::array<Prize, 4> prizes; // the last one is the jackpot
        std::array<Draw, 4> draws;

        explicit LotteryQueryResult() : ServerPacket(SMSG_LOTTERY_QUERY_RESULT_OBSOLETE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };
#endif

    class DBLookupResult final : public ServerPacket
    {
    public:
        static constexpr size_t TEXT_SIZE = 64;

        struct Result
        {
            uint32 id = 0;
            std::array<std::string, 3> texts; // sent with a fixed size of 64 bytes each, including null terminator
        };

        std::vector<Result> results;

        explicit DBLookupResult() : ServerPacket(SMSG_DBLOOKUP) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class QueryObjectPositionResponse final : public ServerPacket
    {
    public:
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float orientation = 0.0f;

        explicit QueryObjectPositionResponse() : ServerPacket(SMSG_QUERY_OBJECT_POSITION) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class QueryObjectRotationResponse final : public ServerPacket
    {
    public:
        float facing = 0.0f; // in radians
        float anchor = 0.0f; // in radians

        explicit QueryObjectRotationResponse() : ServerPacket(SMSG_QUERY_OBJECT_ROTATION) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ZoneMapResponse final : public ServerPacket
    {
    public:
        struct Run
        {
            uint8 zoneId = 0;
            uint32 count = 0; // number of consecutive cells with this zone id
        };

        std::vector<Run> runs; // run-length encoded map of 256 * 256 cells, which the counts must add up to. No runs count is sent

        explicit ZoneMapResponse() : ServerPacket(SMSG_ZONE_MAP) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class DebugAIState final : public ServerPacket
    {
    public:
        ObjectGuid guid;
        std::vector<std::string> messages; // client reads at most 128 bytes each, including null terminator

        explicit DebugAIState() : ServerPacket(SMSG_DEBUG_AISTATE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class ScriptMessage final : public ServerPacket
    {
    public:
        std::string message; // client reads at most 1024 bytes, including null terminator

        explicit ScriptMessage() : ServerPacket(SMSG_SCRIPT_MESSAGE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

    class StandStateChangeFailure final : public ServerPacket
    {
    public:
        uint32 standState = 0; // only sent up to 1.10, later clients use the stand state of the player instead

        explicit StandStateChangeFailure() : ServerPacket(SMSG_STANDSTATE_CHANGE_FAILURE) {}
        size_t EstimateFinalSize() const override;
        void AppendBodyTo(ByteBuffer& buffer) const override;
    };

}} // namespace WorldPackets::Misc

#endif // MANGOS_PACKETS_MISC_H
