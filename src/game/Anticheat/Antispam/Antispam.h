/*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software
* Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

#ifndef ANTISPAM_H
#define ANTISPAM_H

#include <string>
#include <chrono>
#include <thread>
#include <mutex>
#include <atomic>

#include "Util.h"
#include "World.h"
#include "ChannelMgr.h"
#include "Anticheat.h"
#include "Policies/Singleton.h"
#include "nonstd/shared_mutex.hpp"

enum NormalizeFlags
{
    NF_CUT_COLOR = 0x001,
    NF_REPLACE_WORDS = 0x002,
    NF_CUT_SPACE = 0x004,
    NF_CUT_CTRL = 0x008,
    NF_CUT_PUNCT = 0x010,
    NF_CUT_NUMBERS = 0x020,
    NF_REPLACE_UNICODE = 0x040,
    NF_REMOVE_REPEATS = 0x080,
    NF_REMOVE_NON_LATIN = 0x100
};

enum MessageType
{
    MSG_TYPE_NORMALIZED,
    MSG_TYPE_ORIGINAL,
    MSG_TYPE_MAX
};

enum AntispamChatTypes
{
    A_CHAT_TYPE_SAY = 0,
    A_CHAT_TYPE_WHISPER = 1,
    A_CHAT_TYPE_CHANNEL = 2,
    A_CHAT_TYPE_MAX
};

enum DetectType
{
    DETECT_STANDARD = 0,
    DETECT_SEPARATED = 1,
    DETECT_FLOOD = 2
};

typedef std::unordered_set<std::string> StringSet;
typedef std::unordered_map<std::wstring, std::wstring> UnicodeMap;
typedef std::unordered_map<std::string, std::string> StringMap;
typedef std::unordered_map<std::string, int32> ScoreMap;
typedef std::unordered_set<uint32> MutedAccountsSet;

struct MessageBlock
{
    ObjectGuid fromGuid;
    uint32 fromAccount = 0;
    ObjectGuid toGuid;
    std::string msg;
    uint8 type = 0;
    uint8 count = 0;
    time_t time = 0;
};

struct MessageCounter
{
    uint32 count = 0;
    uint32 timeDiff = 0;
    time_t timeLast = 0;
    bool detectMarker = false;
};

struct pair_hash
{
    template <class T1, class T2>
    std::size_t operator()(const std::pair<T1, T2>& p) const
    {
        std::size_t h1 = std::hash<T1>{}(p.first);
        std::size_t h2 = std::hash<T2>{}(p.second);

        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

typedef std::queue<MessageBlock> MessageQueue;

typedef std::pair<uint32, uint32> LowGuidPair;
typedef std::unordered_map<LowGuidPair, MessageBlock, pair_hash> MessageBlocks;
typedef std::unordered_map<uint32, MessageCounter> MessageCounters;
typedef std::unordered_map<uint32, std::unordered_map<std::string, uint32>> MessageRepeats;

class Antispam
{
public:
    Antispam();
    ~Antispam()
    {
        Stop();
    }

    bool IsEnabled() const { return m_enabled; }
    // World thread, before the databases are stopped
    void Stop();

    void LoadFromDB();
    void LoadConfig();
    void LoadMuted();
    void UpdateDetectScores();

    std::string NormalizeMessage(const std::string& msg, uint32 mask);
    bool FilterMessage(const std::string &msg);

    void AddMessage(const std::string& msg, uint32 type, PlayerPointer from, PlayerPointer to);

    void ProcessMessages(uint32 diff);
    void ApplySanction(MessageBlock& messageBlock, uint32 detectType, uint32 repeats = 0);

    bool IsMuted(uint32 accountId, bool checkChatType = false, uint32 chatType = 0) const;
    void Mute(uint32 accountId);
    void Unmute(uint32 accountId);
    void ShowMuted(WorldSession* session);

    uint8 GetConvertedChatType(uint32 type) const
    {
        switch (type)
        {
            case CHAT_MSG_SAY:
            case CHAT_MSG_YELL:
                return A_CHAT_TYPE_SAY;
            case CHAT_MSG_WHISPER:
                return A_CHAT_TYPE_WHISPER;
            case CHAT_MSG_CHANNEL:
                return A_CHAT_TYPE_CHANNEL;
            default:
                return A_CHAT_TYPE_MAX;
        }
    }

private:
    std::atomic<bool> m_enabled;
    uint8 m_restrictionLevel;
    uint16 m_originalNormalizeMask;
    uint16 m_fullyNormalizeMask;
    uint32 m_threshold;
    uint32 m_mutetime;
    uint32 m_chatMask;
    uint8 m_messageBlockSize;
    uint32 m_updateTimer;
    uint32 m_messageRepeatCount;
    float m_frequencyCount;
    float m_frequencyTime;
    float m_frequencyCoeff;
    uint8 m_detectThreshold;
    bool m_banEnabled;
    bool m_mergeAllWhispers;

    // Word lists, replaced by a reload while the worker reads them
    mutable nonstd::shared_mutex m_dataMutex;
    StringSet m_blackList;
    StringMap m_replacement;
    ScoreMap m_scores[MSG_TYPE_MAX];
    UnicodeMap m_unicode;

    MutedAccountsSet m_mutedAccounts;
    mutable nonstd::shared_mutex m_mutedMutex;
    std::mutex m_messageMutex;

    void PushToMessageQueue(MessageBlock const& messageBlock);
    bool TryPopFromMessageQueue(MessageBlock& messageBlock);

    MessageQueue m_messageQueue;
    MessageBlocks m_messageBlocks[A_CHAT_TYPE_MAX];
    MessageCounters m_messageCounters[A_CHAT_TYPE_MAX];
    MessageRepeats m_messageRepeats[A_CHAT_TYPE_MAX];

    std::thread m_worker;
};

#define sAntispam MaNGOS::Singleton<Antispam>::Instance()

#endif
