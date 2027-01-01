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

#include "scriptPCH.h"
#include "Utilities/EventMap.h"

// ---------------------------------------
// Npc:   Belnistrasz
// Quest: Extinguishing the Idol (id:3525)
// ---------------------------------------

enum Belnistrasz : uint32
{
    QUEST_EXTINGUISHING_THE_IDOL = 3525,

    SAY_BELNISTRASZ_READY        = 4493,
    SAY_BELNISTRASZ_START_RITUAL = 4501,
    SAY_BELNISTRASZ_3_MIN        = 4504,
    SAY_BELNISTRASZ_2_MIN        = 4505,
    SAY_BELNISTRASZ_1_MIN        = 4506,
    SAY_BELNISTRASZ_FINISH       = 4507,
    SAY_BELNISTRASZ_ATTACKED_1   = 9005,
    SAY_BELNISTRASZ_ATTACKED_2   = 9006,
    SAY_BELNISTRASZ_ATTACKED_3   = 9007,
    SAY_BELNISTRASZ_ATTACKED_4   = 9008,

    NPC_IDOL_ROOM_SPAWNER        = 8611,

    GO_IDOL_OVEN_FIRE            = 151951,
    GO_IDOL_CUP_FIRE             = 151952,
    GO_IDOL_MOUTH_FIRE           = 151973,
    GO_BELNISTRASZ_BRAZIER       = 152097,

    SPELL_BELNISTRASZ_DUMMY      = 12728,
    SPELL_IDOL_SHUTDOWN          = 12774,   // channel, its end shakes the room (12816)
    SPELL_IDOL_ROOM_SPAWN        = 12694,   // Withered Battle Boars, triggers Death's Head Geomancer (14802) and Withered Quilguard (14801)
    SPELL_IDOL_ROOM_SPAWN_BOSS   = 12949,   // Plaguemaw the Rotting

    POINT_IDOL                   = 24,
    MAX_RITUAL_WAVES             = 7
};

enum BelnistraszEvents : uint32
{
    EVENT_RITUAL_START = 1,
    EVENT_RITUAL_WAVE  = 2,
    EVENT_RITUAL_TEXT  = 3,
    EVENT_RITUAL_END   = 4
};

static uint32 const RitualTexts[] = { SAY_BELNISTRASZ_3_MIN, SAY_BELNISTRASZ_2_MIN, SAY_BELNISTRASZ_1_MIN, SAY_BELNISTRASZ_FINISH };
static uint32 const MAX_RITUAL_TEXTS = sizeof(RitualTexts) / sizeof(RitualTexts[0]);

static Position const SpawnerPositions[] =
{
    { 2582.79f, 954.392f, 52.4821f, 3.78736f },
    { 2569.42f, 956.380f, 52.2732f, 5.42797f },
    { 2570.62f, 942.393f, 53.7433f, 0.71558f }
};
static uint32 const MAX_SPAWNER_POSITIONS = sizeof(SpawnerPositions) / sizeof(SpawnerPositions[0]);

struct npc_belnistraszAI : public npc_escortAI
{
    explicit npc_belnistraszAI(Creature* pCreature) : npc_escortAI(pCreature)
    {
        npc_belnistraszAI::Reset();
    }

    EventMap m_events;
    uint32 m_wave;
    uint32 m_textIndex;
    bool m_attackedInRitual;

    bool IsInRitual() const
    {
        return HasEscortState(STATE_ESCORT_PAUSED);
    }

    void Reset() override
    {
        // An evade does not stop the ritual.
        if (IsInRitual())
        {
            return;
        }

        m_events.Reset();
        m_wave = 0;
        m_textIndex = 0;
        m_attackedInRitual = false;
    }

    // He does not interrupt the ritual to fight back.
    void AttackedBy(Unit* pAttacker) override
    {
        if (!IsInRitual())
        {
            npc_escortAI::AttackedBy(pAttacker);
            return;
        }

        if (!m_attackedInRitual)
        {
            m_attackedInRitual = true;
            DoScriptText(urand(SAY_BELNISTRASZ_ATTACKED_1, SAY_BELNISTRASZ_ATTACKED_4), m_creature, pAttacker);
        }
    }

    void AttackStart(Unit* pWho) override
    {
        if (!IsInRitual())
        {
            npc_escortAI::AttackStart(pWho);
        }
    }

    void WaypointReached(uint32 uiPointId) override
    {
        if (uiPointId == POINT_IDOL)
        {
            SetEscortPaused(true);
            m_events.ScheduleEvent(EVENT_RITUAL_START, Seconds(1));
        }
    }

    void SummonSpawner()
    {
        Position const& pos = SpawnerPositions[urand(0, MAX_SPAWNER_POSITIONS - 1)];
        m_creature->SummonCreature(NPC_IDOL_ROOM_SPAWNER, pos.x, pos.y, pos.z, pos.o, TEMPSUMMON_TIMED_DESPAWN, 4000);
    }

    void JustSummoned(Creature* pSummoned) override
    {
        if (pSummoned->GetEntry() == NPC_IDOL_ROOM_SPAWNER)
        {
            pSummoned->CastSpell(pSummoned, m_wave > MAX_RITUAL_WAVES ? SPELL_IDOL_ROOM_SPAWN_BOSS : SPELL_IDOL_ROOM_SPAWN, true);
        }
    }

    void EndRitual()
    {
        if (Player* pPlayer = GetPlayerForEscort())
        {
            pPlayer->GroupEventHappens(QUEST_EXTINGUISHING_THE_IDOL, m_creature);
        }

        m_creature->InterruptNonMeleeSpells(false, SPELL_IDOL_SHUTDOWN);
        m_creature->SummonGameObject(GO_BELNISTRASZ_BRAZIER, 2577.196f, 947.0781f, 53.16757f, 2.356195f, 0, 0, 0.9238796f, 0.3826832f, 3600, false);

        std::list<GameObject*> fires;
        GetGameObjectListWithEntryInGrid(fires, m_creature, { GO_IDOL_OVEN_FIRE, GO_IDOL_CUP_FIRE, GO_IDOL_MOUTH_FIRE }, 40.0f);
        for (GameObject* pFire : fires)
        {
            pFire->SetLootState(GO_JUST_DEACTIVATED);
        }

        // Stop releases the player from the escort, ResetEscort lets him despawn.
        Stop();
        ResetEscort();
    }

    void UpdateRitual()
    {
        while (uint32 const eventId = m_events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_RITUAL_START:
                {
                    // Triggered, a pending instant would block the channel cast in the same update.
                    m_creature->CastSpell(m_creature, SPELL_BELNISTRASZ_DUMMY, true);
                    m_creature->CastSpell(m_creature, SPELL_IDOL_SHUTDOWN, false);
                    DoScriptText(SAY_BELNISTRASZ_START_RITUAL, m_creature);
                    m_events.ScheduleEvent(EVENT_RITUAL_WAVE, Milliseconds(500));
                    m_events.ScheduleEvent(EVENT_RITUAL_TEXT, Seconds(62));
                    break;
                }
                case EVENT_RITUAL_WAVE:
                {
                    ++m_wave;
                    SummonSpawner();

                    if (m_wave < MAX_RITUAL_WAVES)
                    {
                        m_events.Repeat(Seconds(35), Seconds(37));
                    }
                    else if (m_wave == MAX_RITUAL_WAVES)
                    {
                        m_events.Repeat(Seconds(11));
                    }
                    break;
                }
                case EVENT_RITUAL_TEXT:
                {
                    DoScriptText(RitualTexts[m_textIndex], m_creature);
                    ++m_textIndex;

                    if (m_textIndex < MAX_RITUAL_TEXTS)
                    {
                        m_events.Repeat(Seconds(62), Seconds(63));
                    }
                    else
                    {
                        m_events.ScheduleEvent(EVENT_RITUAL_END, Seconds(4));
                    }
                    break;
                }
                case EVENT_RITUAL_END:
                {
                    EndRitual();
                    return;
                }
                default:
                {
                    break;
                }
            }
        }
    }

    void UpdateEscortAI(uint32 const uiDiff) override
    {
        if (IsInRitual())
        {
            m_events.Update(uiDiff);
            UpdateRitual();
            return;
        }

        npc_escortAI::UpdateEscortAI(uiDiff);
    }
};

CreatureAI* GetAI_npc_belnistrasz(Creature* pCreature)
{
    return new npc_belnistraszAI(pCreature);
}

bool QuestAccept_npc_belnistrasz(Player* pPlayer, Creature* pCreature, Quest const* pQuest)
{
    if (pQuest->GetQuestId() == QUEST_EXTINGUISHING_THE_IDOL)
    {
        if (auto* pEscortAI = dynamic_cast<npc_belnistraszAI*>(pCreature->AI()))
        {
            pEscortAI->Start(true, pPlayer->GetGUID(), pQuest);
            DoScriptText(SAY_BELNISTRASZ_READY, pCreature, pPlayer);
            pCreature->SetFactionTemplateId(FACTION_ESCORT_N_NEUTRAL_ACTIVE);
        }
    }

    return true;
}

void AddSC_razorfen_downs()
{
    Script* pNewScript;

    pNewScript = new Script;
    pNewScript->Name = "npc_belnistrasz";
    pNewScript->GetAI = &GetAI_npc_belnistrasz;
    pNewScript->pQuestAcceptNPC = &QuestAccept_npc_belnistrasz;
    pNewScript->RegisterSelf();
}
