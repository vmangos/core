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

#include <regex>
#include <string>
#include <algorithm>

#include "Database/DatabaseEnv.h"
#include "Util.h"
#include "World.h"
#include "ChannelMgr.h"
#include "Chat.h"
#include "Anticheat.h"
#include "Antispam.h"
#include "Policies/SingletonImp.h"
#include "Log.h"
#include "IO/Multithreading/CreateThread.h"

INSTANTIATE_SINGLETON_1(Antispam);

static inline void ReplaceAll(std::string &str, const std::string& from, const std::string& to)
{
    size_t startPos = 0;
    while ((startPos = str.find(from, startPos)) != std::string::npos)
    {
        str.replace(startPos, from.length(), to);
        startPos += to.length();
    }
}

static inline void ReplaceAllW(std::wstring &str, const std::wstring& from, const std::wstring& to)
{
    size_t startPos = 0;
    while ((startPos = str.find(from, startPos)) != std::wstring::npos)
    {
        str.replace(startPos, from.length(), to);
        startPos += to.length();
    }
}

void AntispamAsyncWorker(Antispam *antispam)
{
    using namespace std::chrono_literals;
    LoginDatabase.ThreadStart();
    LogsDatabase.ThreadStart();
    auto prevNow = Clock::now();
    while (!sWorld.IsStopped())
    {
        auto currNow = Clock::now();
        auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(currNow - prevNow).count();
        if (antispam->IsEnabled())
            antispam->ProcessMessages(diff);
        prevNow = currNow;
        std::this_thread::sleep_for(50ms);
    }
    LogsDatabase.ThreadEnd();
    LoginDatabase.ThreadEnd();
}

Antispam::Antispam()
    : m_enabled(false), m_restrictionLevel(0), m_originalNormalizeMask(0), m_fullyNormalizeMask(0),
    m_threshold(0), m_mutetime(0), m_chatMask(0), m_worker(), m_banEnabled(false), m_detectThreshold(3),
    m_messageBlockSize(5), m_updateTimer(60000), m_messageRepeatCount(5), m_frequencyCount(5.0f), m_frequencyTime(6.0f),
    m_mergeAllWhispers(false)
{
    m_frequencyCoeff = m_frequencyCount / m_frequencyTime;
}

void Antispam::LoadFromDB()
{
    StringSet blackList;
    StringMap replacement;
    ScoreMap scores[MSG_TYPE_MAX];
    UnicodeMap unicode;

    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, "Loading table 'antispam_blacklist'");

    std::unique_ptr<QueryResult> result = LoginDatabase.Query("SELECT * FROM `antispam_blacklist`");
    if (result)
    {
        do
        {
            auto fields = result->Fetch();
            std::string word = fields[0].GetCppString();
            if (word.empty())
            {
                sLog.Out(LOG_ANTICHEAT, LOG_LVL_ERROR, "Empty word in `antispam_blacklist`.");
                continue;
            }

            blackList.insert(word);
        } while (result->NextRow());
    }

    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, ">> %u blacklist words loaded", blackList.size());
    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, "");

    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, "Loading table 'antispam_replacement'");

    result = LoginDatabase.Query("SELECT * FROM `antispam_replacement`");
    if (result)
    {
        do
        {
            auto fields = result->Fetch();
            std::string from = fields[0].GetCppString();
            if (from.empty())
            {
                sLog.Out(LOG_ANTICHEAT, LOG_LVL_ERROR, "Empty word in `antispam_replacement`.");
                continue;
            }

            replacement[from] = fields[1].GetCppString();
        } while (result->NextRow());
    }

    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, ">> %u replacements loaded", replacement.size());
    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, "");

    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, "Loading table 'antispam_scores'");

    result = LoginDatabase.Query("SELECT * FROM `antispam_scores`");
    if (result)
    {
        do
        {
            auto fields = result->Fetch();

            std::string word = fields[0].GetCppString();
            if (word.empty())
            {
                sLog.Out(LOG_ANTICHEAT, LOG_LVL_ERROR, "Empty word in `antispam_scores`.");
                continue;
            }

            uint8 type = fields[2].GetUInt8();
            if (type >= MSG_TYPE_MAX)
            {
                sLog.Out(LOG_ANTICHEAT, LOG_LVL_ERROR, "Invalid type %u in `antispam_scores`.", type);
                continue;
            }

            scores[type][word] = fields[1].GetInt32();
        } while (result->NextRow());
    }

    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, ">> %u scores loaded", scores[MSG_TYPE_NORMALIZED].size() + scores[MSG_TYPE_ORIGINAL].size());
    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, "");

    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, "Loading table 'antispam_unicode'");

    result = LoginDatabase.Query("SELECT * FROM `antispam_unicode`");
    if (result)
    {
        std::wostringstream wss;
        do
        {
            auto fields = result->Fetch();
            wss.str(std::wstring());
            wss << wchar_t(fields[0].GetUInt32());
            std::wstring key = wss.str();
            wss.str(std::wstring());
            wss << wchar_t(fields[1].GetUInt32());
            std::wstring value = wss.str();
            unicode[key] = value;
        } while (result->NextRow());
    }

    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, ">> %u unicode symbols loaded", unicode.size());
    sLog.Out(LOG_ANTICHEAT, LOG_LVL_BASIC, "");

    std::lock_guard<nonstd::shared_mutex> lock(m_dataMutex);
    m_blackList.swap(blackList);
    m_replacement.swap(replacement);
    m_unicode.swap(unicode);
    for (uint32 i = 0; i < MSG_TYPE_MAX; ++i)
        m_scores[i].swap(scores[i]);
}

void Antispam::LoadMuted()
{
    MutedAccountsSet mutedAccounts;
    std::unique_ptr<QueryResult> result = LoginDatabase.Query("SELECT `id` FROM `antispam_detected` WHERE `unmute_time` > UNIX_TIMESTAMP()");
    if (result)
    {
        do
        {
            auto fields = result->Fetch();
            mutedAccounts.insert(fields[0].GetUInt32());
        } while (result->NextRow());
    }

    std::lock_guard<nonstd::shared_mutex> lock(m_mutedMutex);
    std::swap(m_mutedAccounts, mutedAccounts);
}

void Antispam::UpdateDetectScores()
{
    // Gradually decay detection scores.
    LoginDatabase.Execute("UPDATE `antispam_detected` SET `detect_score` = `detect_score` - 1, `detect_time` = UNIX_TIMESTAMP() WHERE `detect_score` > 0 AND `detect_score` < 3 AND (UNIX_TIMESTAMP() - `detect_time`) > 7200");
    
    // Remove expired detection records.
    LoginDatabase.Execute("DELETE FROM `antispam_detected` WHERE `detect_score` <= 0 AND `unmute_time` <= UNIX_TIMESTAMP()");
}

void Antispam::LoadConfig()
{
    m_enabled = sWorld.getConfig(CONFIG_BOOL_AC_ANTISPAM_ENABLED);
    if (!m_enabled)
        return;

    LoadFromDB();
    LoadMuted();

    m_restrictionLevel = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_MAX_RESTRICTION_LEVEL);
    m_originalNormalizeMask = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_ORIGINAL_NORMALIZE_MASK);
    m_fullyNormalizeMask = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_FULLY_NORMALIZE_MASK);
    m_threshold = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_SCORE_THRESHOLD);
    m_mutetime = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_MUTETIME);
    m_chatMask = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_CHAT_MASK);

    m_mergeAllWhispers = sWorld.getConfig(CONFIG_BOOL_AC_ANTISPAM_MERGE_ALL_WHISPERS);
    m_banEnabled = sWorld.getConfig(CONFIG_BOOL_AC_ANTISPAM_BAN_ENABLED);
    m_detectThreshold = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_DETECT_THRESHOLD);
    m_messageRepeatCount = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_REPEAT_COUNT);
    m_messageBlockSize = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_MESSAGE_BLOCK_SIZE);
    m_frequencyTime = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_FREQUENCY_TIME);
    m_frequencyCount = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_FREQUENCY_COUNT);
    m_frequencyCoeff = m_frequencyCount / m_frequencyTime;

    if (!m_worker.joinable())
    {
        m_updateTimer = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_UPDATE_TIMER);
        m_worker = IO::Multithreading::CreateThread("Antispam", [this]() { AntispamAsyncWorker(this); });
    }
}

void Antispam::Stop()
{
    if (m_worker.joinable())
        m_worker.join();
}

void Antispam::PushToMessageQueue(MessageBlock const& messageBlock)
{
    std::lock_guard<std::mutex> lock(m_messageMutex);
    m_messageQueue.push(messageBlock);
}

bool Antispam::TryPopFromMessageQueue(MessageBlock& messageBlock)
{
    std::lock_guard<std::mutex> lock(m_messageMutex);
    if (m_messageQueue.empty())
        return false;
    messageBlock = m_messageQueue.front();
    m_messageQueue.pop();
    return true;
}

void Antispam::AddMessage(const std::string& msg, uint32 type, PlayerPointer from, PlayerPointer to)
{
    if (!m_enabled || from->IsGameMaster())
        return;

    if (from->GetLevel() > m_restrictionLevel)
        return;

    uint8 chatType = GetConvertedChatType(type);

    if (chatType == A_CHAT_TYPE_MAX)
        return;

    if (m_chatMask && (m_chatMask & (1 << chatType)) == 0)
        return;

    MessageBlock messageBlock;
    messageBlock.fromGuid = from->GetObjectGuid();
    messageBlock.fromAccount = from->GetSession()->GetAccountId();
    messageBlock.toGuid = (to && !m_mergeAllWhispers ? to->GetObjectGuid() : ObjectGuid());
    messageBlock.msg = msg;
    messageBlock.type = chatType;
    messageBlock.count = 1;
    messageBlock.time = time(nullptr);

    PushToMessageQueue(messageBlock);
}

void Antispam::ProcessMessages(uint32 diff)
{
    if (m_updateTimer <= diff)
    {
        m_updateTimer = sWorld.getConfig(CONFIG_UINT32_AC_ANTISPAM_UPDATE_TIMER);

        for (auto i = 0; i < A_CHAT_TYPE_MAX; ++i)
        {
            m_messageBlocks[i].clear();
            m_messageCounters[i].clear();
            m_messageRepeats[i].clear();
        }

        LoadMuted();
        UpdateDetectScores();
    }
    else
        m_updateTimer -= diff;

    MessageBlock messageBlock;
    while (TryPopFromMessageQueue(messageBlock))
    {
        if (IsMuted(messageBlock.fromAccount))
            continue;

        auto type = messageBlock.type;
        auto guidFrom = messageBlock.fromGuid.GetCounter();
        auto guidTo = messageBlock.toGuid.GetCounter();

        LowGuidPair lowGuidPair(guidFrom, guidTo);

        // Track occurrences of each unique message.
        auto& messageRepeats = m_messageRepeats[type][guidFrom][messageBlock.msg];
        ++messageRepeats;

        auto counter = m_messageCounters[type].find(guidFrom);
        auto hasCounter = counter != m_messageCounters[type].end();

        if (hasCounter)
        {
            counter->second.count++;
            counter->second.timeDiff += messageBlock.time - counter->second.timeLast;
            counter->second.timeLast = messageBlock.time;
        }
        else
        {
            MessageCounter messageCounter;
            messageCounter.count = 1;
            messageCounter.timeDiff = 0;
            messageCounter.timeLast = messageBlock.time;
            messageCounter.detectMarker = false;

            m_messageCounters[type][guidFrom] = messageCounter;
        }

        if (hasCounter)
        {
            // Check whether this exact message exceeds the repeat threshold.
            if (messageRepeats > m_messageRepeatCount)
            {
                ApplySanction(messageBlock, DETECT_FLOOD, messageRepeats);
                continue;
            }

            if (counter->second.detectMarker || !m_frequencyCount ||
                ((counter->second.count >= m_frequencyCount) &&
                ((counter->second.count / m_frequencyCoeff) > counter->second.timeDiff)))
            {
                counter->second.detectMarker = true;

                auto itr = m_messageBlocks[type].find(lowGuidPair);
                if (itr != m_messageBlocks[type].end())
                {
                    itr->second.msg.append(messageBlock.msg);
                    itr->second.count++;

                    if (FilterMessage(itr->second.msg))
                    {
                        ApplySanction(itr->second, DETECT_SEPARATED);
                        m_messageBlocks[type].erase(itr);
                        continue;
                    }

                    if (itr->second.count == m_messageBlockSize)
                        m_messageBlocks[type].erase(itr);
                }
                else if (FilterMessage(messageBlock.msg))
                    ApplySanction(messageBlock, DETECT_STANDARD);
                else
                    m_messageBlocks[type][lowGuidPair] = messageBlock;
            }
            else if (FilterMessage(messageBlock.msg))
                ApplySanction(messageBlock, DETECT_STANDARD);
        }
        else if (FilterMessage(messageBlock.msg))
            ApplySanction(messageBlock, DETECT_STANDARD);
        else if (!m_frequencyCount)
            m_messageBlocks[type][lowGuidPair] = messageBlock;
    }
}

std::string Antispam::NormalizeMessage(const std::string& msg, uint32 mask)
{
    auto newMsg = msg;
    std::shared_lock<nonstd::shared_mutex> lock(m_dataMutex);

    if (mask & NF_CUT_COLOR)
    {
        static std::regex regex1("(\\|c\\w{8})");
        static std::regex regex2("(\\|H[\\w|\\W]{1,}\\|h)");
        newMsg = std::regex_replace(newMsg, regex1, "");
        ReplaceAll(newMsg, "|h|r", "");
        newMsg = std::regex_replace(newMsg, regex2, "");
    }

    if (mask & NF_REPLACE_WORDS)
        for (auto& e : m_replacement)
            ReplaceAll(newMsg, e.first, e.second);

    if (mask & NF_CUT_CTRL)
    {
        static std::regex regex4("([[:cntrl:]]+)");
        newMsg = std::regex_replace(newMsg, regex4, "");
    }

    if (mask & NF_CUT_PUNCT)
    {
        static std::regex regex5("([[:punct:]]+)");
        newMsg = std::regex_replace(newMsg, regex5, "");
    }

    if (mask & NF_CUT_SPACE)
    {
        static std::regex regex6("(\\s+|_)");
        newMsg = std::regex_replace(newMsg, regex6, "");
    }

    if (mask & NF_CUT_NUMBERS)
    {
        static std::regex regex3("(\\d+)");
        newMsg = std::regex_replace(newMsg, regex3, "");
    }

    if (mask & NF_REPLACE_UNICODE)
    {
        std::wstring w_tempMsg, w_tempMsg2;
        Utf8toWStr(newMsg, w_tempMsg);
        wstrToUpper(w_tempMsg);

        if (!isBasicLatinString(w_tempMsg, true))
        {
            for (auto& s : m_unicode)
                ReplaceAllW(w_tempMsg, s.first, s.second);

            if (mask & NF_REMOVE_NON_LATIN)
            {
                for (size_t i = 0; i < w_tempMsg.size(); ++i)
                    if (isBasicLatinCharacter(w_tempMsg[i]) || isNumeric(w_tempMsg[i]))
                        w_tempMsg2.push_back(w_tempMsg[i]);
            }
            else
                w_tempMsg2 = w_tempMsg;
        }
        else
            w_tempMsg2 = w_tempMsg;

        WStrToUtf8(w_tempMsg2, newMsg);
    }
    else
        std::transform(newMsg.begin(), newMsg.end(), newMsg.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    if (mask & NF_REMOVE_REPEATS)
        newMsg.erase(std::unique(newMsg.begin(), newMsg.end()), newMsg.end());

    return newMsg;
}

bool Antispam::FilterMessage(const std::string &msg)
{
    auto normMsg = NormalizeMessage(msg, m_fullyNormalizeMask);
    auto origMsg = NormalizeMessage(msg, m_originalNormalizeMask);
    std::shared_lock<nonstd::shared_mutex> lock(m_dataMutex);

    bool block = false;
    uint32 score = 0;

    for (auto& word : m_blackList)
    {
        if (origMsg.find(word) != std::string::npos ||
            normMsg.find(word) != std::string::npos)
        {
            block = true;
            break;
        }
    }

    if (!block)
    {
        for (auto& word : m_scores[MSG_TYPE_NORMALIZED])
            if (normMsg.find(word.first) != std::string::npos)
                score += word.second;

        for (auto& word : m_scores[MSG_TYPE_ORIGINAL])
            if (origMsg.find(word.first) != std::string::npos)
                score += word.second;

        if (score > m_threshold)
            block = true;
    }

    return block;
}

void Antispam::ApplySanction(MessageBlock& messageBlock, uint32 detectType, uint32 repeats)
{
    std::string reason;
    switch (detectType)
    {
        case DETECT_STANDARD:
            reason = "DETECT_STANDARD";
            break;
        case DETECT_SEPARATED:
            reason = "DETECT_SEPARATED";
            break;
        case DETECT_FLOOD:
            reason = "DETECT_FLOOD, " + std::to_string(repeats) + " repeats";
            break;
    }
    reason += ", chatType " + std::to_string(messageBlock.type);

    {
        std::lock_guard<nonstd::shared_mutex> lock(m_mutedMutex);
        m_mutedAccounts.insert(messageBlock.fromAccount);
    }

    static SqlStatementID insDetect;
    SqlStatement stmt = LoginDatabase.CreateStatement(insDetect, "INSERT INTO `antispam_detected` (`id`, `detect_score`, `detect_time`, `unmute_time`) VALUES (?, 1, ?, ?) "
        "ON DUPLICATE KEY UPDATE `detect_score` = `detect_score` + 1, `detect_time` = ?, `unmute_time` = ?");
    time_t currentTime = time(nullptr);
    time_t unmuteTime = currentTime + m_mutetime;
    stmt.addUInt32(messageBlock.fromAccount);
    stmt.addUInt64(currentTime);
    stmt.addUInt64(unmuteTime);
    stmt.addUInt64(currentTime);
    stmt.addUInt64(unmuteTime);
    stmt.DirectExecute();

    bool ban = false;
    std::unique_ptr<QueryResult> result = LoginDatabase.PQuery("SELECT `detect_score` FROM `antispam_detected` WHERE `id` = %u", messageBlock.fromAccount);
    if (result && result->Fetch()[0].GetUInt32() >= m_detectThreshold)
    {
        reason += ", BAN SANCTION";
        ban = m_banEnabled;
    }

    // The worker must not touch channels and sessions
    sWorld.GetMessager().AddMessage([guid = messageBlock.fromGuid, account = messageBlock.fromAccount, msg = messageBlock.msg, reason, ban](World* world)
    {
        sLog.Player(account, LOG_CHAT, "Spam", LOG_LVL_MINIMAL, "[%s] guid %u : %s", reason.c_str(), guid.GetCounter(), msg.c_str());
        ChannelMgr::AnnounceBothFactionsChannel("ChatSpam", guid, msg.c_str());

        if (ban)
        {
            world->BanAccount(account, 0, "Spam detect. See details in logs", "Antispam");
            sAntispam.Unmute(account);
        }
    });
}

bool Antispam::IsMuted(uint32 accountId, bool checkChatType, uint32 chatType) const
{
    if (checkChatType)
    {
        uint8 type = GetConvertedChatType(chatType);
        if (type == A_CHAT_TYPE_MAX || (m_chatMask && (m_chatMask & (1 << type)) == 0))
            return false;
    }

    std::shared_lock<nonstd::shared_mutex> lock(m_mutedMutex);
    auto itr = m_mutedAccounts.find(accountId);
    if (itr != m_mutedAccounts.end())
        return true;

    return false;
}

void Antispam::Mute(uint32 accountId)
{
    uint64 const currentTime = time(nullptr);
    uint64 const unmuteTime = currentTime + m_mutetime;

    // Written at once, LoadMuted replaces the set with the table. Score 0: a manual mute is no detection.
    LoginDatabase.DirectPExecute("INSERT INTO `antispam_detected` (`id`, `detect_score`, `detect_time`, `unmute_time`) VALUES (%u, 0, " UI64FMTD ", " UI64FMTD ") "
        "ON DUPLICATE KEY UPDATE `unmute_time` = " UI64FMTD, accountId, currentTime, unmuteTime, unmuteTime);

    std::lock_guard<nonstd::shared_mutex> lock(m_mutedMutex);
    m_mutedAccounts.insert(accountId);
}

void Antispam::Unmute(uint32 accountId)
{
    LoginDatabase.DirectPExecute("DELETE FROM `antispam_detected` WHERE `id` = %u", accountId);

    std::lock_guard<nonstd::shared_mutex> lock(m_mutedMutex);
    m_mutedAccounts.erase(accountId);
}

void Antispam::ShowMuted(WorldSession* session)
{
    std::shared_lock<nonstd::shared_mutex> lock(m_mutedMutex);
    if (m_mutedAccounts.empty())
    {
        ChatHandler(session).SendSysMessage("No muted spamers");
        return;
    }

    ChatHandler(session).SendSysMessage("Muted spamers accounts list:");
    for (auto const& e : m_mutedAccounts)
        ChatHandler(session).SendSysMessage(std::to_string(e).c_str());
}
