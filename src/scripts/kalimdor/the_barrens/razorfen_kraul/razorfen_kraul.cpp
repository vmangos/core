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

// --------------------------------
// Npc:   Snufflenose Gopher
// Quest: Blueleaf Tubers (id:1221)
// --------------------------------

enum SnufflenoseGopher : uint32
{
    SPELL_CREATE_TUBER          = 6900,
    SPELL_SNUFFLENOSE_COMMAND   = 8283,
    NPC_SNUFFLENOSE_GOPHER      = 4781,
    GO_BLUELEAF_TUBER           = 20920,

    EMOTE_GOPHER_COMMAND        = 1591,
    EMOTE_GOPHER_SNIFF          = 1592,
    EMOTE_GOPHER_SPAWN          = 1638,
    EMOTE_GOPHER_STOP           = 1644
};

enum SnufflenoseGopherEvents : uint16
{
    EVENT_SNIFF         = 1,
    EVENT_SEARCH        = 2,
    EVENT_DIG           = 3,
    EVENT_RESUME_FOLLOW = 4
};

// Every gopher digs his own tuber. The static spawns of the tuber never appear, they only mark the places to dig.
struct npc_snufflenose_gopherAI : public FollowerAI
{
    explicit npc_snufflenose_gopherAI(Creature* pCreature) : FollowerAI(pCreature)
    {
        Reset();
        DoScriptText(EMOTE_GOPHER_SPAWN, m_creature);

        // Follow player by default
        if (Unit* pUnitOwner = m_creature->GetOwner())
        {
            if (Player* pOwner = pUnitOwner->ToPlayer())
            {
                StartFollow(pOwner, pOwner->GetFactionTemplateId());
            }
        }

        SetFollowPaused(true);
    }

    EventMap m_events;
    bool m_bSearching = false;
    ObjectGuid m_targetNodeGuid;
    GuidList m_foundNodes;

    void Reset() override
    {
        m_events.Reset();
        m_bSearching = false;
        m_targetNodeGuid.Clear();
        m_events.ScheduleEvent(EVENT_RESUME_FOLLOW, Seconds(3));
    }

    // The first command starts the search, another one stops it.
    void OnCommand(Unit* pUser)
    {
        if (m_creature->GetVictim())
        {
            return;
        }

        m_events.Reset();

        if (m_bSearching)
        {
            // Cleared first, stopping the movement can call MovementInform.
            m_bSearching = false;
            m_targetNodeGuid.Clear();
            m_creature->StopMoving();
            m_creature->GetMotionMaster()->Clear();
            m_creature->GetMotionMaster()->MoveIdle();
            DoScriptText(EMOTE_GOPHER_STOP, m_creature);
            m_events.ScheduleEvent(EVENT_RESUME_FOLLOW, Seconds(2));
            return;
        }

        m_bSearching = true;
        SetFollowPaused(true);
        DoScriptText(EMOTE_GOPHER_COMMAND, m_creature, pUser);
        m_events.ScheduleEvent(EVENT_SNIFF, Seconds(3));
    }

    void MovementInform(uint32 uiMoveType, uint32 uiPointId) override
    {
        if (uiMoveType == POINT_MOTION_TYPE && uiPointId && !m_targetNodeGuid.IsEmpty())
        {
            m_events.RescheduleEvent(EVENT_DIG, Seconds(2));
        }
    }

    // Walks to the nearest place he has not dug at yet.
    bool MoveToNextNode()
    {
        std::list<GameObject*> nodes;
        GetGameObjectListWithEntryInGrid(nodes, m_creature, GO_BLUELEAF_TUBER, 70.0f);
        nodes.sort(ObjectDistanceOrder(m_creature));

        for (GameObject* pNode : nodes)
        {
            if (IsValidNode(pNode))
            {
                m_targetNodeGuid = pNode->GetObjectGuid();
                m_creature->GetMotionMaster()->MovePoint(1, pNode->GetPositionX(), pNode->GetPositionY(), pNode->GetPositionZ(), MOVE_PATHFINDING | MOVE_WALK_MODE);
                return true;
            }
        }

        return false;
    }

    bool IsValidNode(GameObject const* pNode) const
    {
        WorldObject const* pViewPoint = m_creature;

        // Do LOS checks from Player if exists
        if (Unit const* pOwner = m_creature->GetOwner())
        {
            pViewPoint = pOwner;
        }

        // A spawned one is a tuber that was dug up.
        if (pNode->isSpawned() || !pNode->IsWithinLOSInMap(pViewPoint))
        {
            return false;
        }

        if (std::find(m_foundNodes.begin(), m_foundNodes.end(), pNode->GetObjectGuid()) != m_foundNodes.end())
        {
            return false;
        }

        // Check that tuber is not more than 15 yards above or below current position
        return std::fabs(pViewPoint->GetPositionZ() - pNode->GetPositionZ()) < 15.0f;
    }

    void UpdateEvents()
    {
        while (uint32 const eventId = m_events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SNIFF:
                {
                    DoScriptText(EMOTE_GOPHER_SNIFF, m_creature);
                    m_events.ScheduleEvent(EVENT_SEARCH, Seconds(2));
                    break;
                }
                case EVENT_SEARCH:
                {
                    if (!MoveToNextNode())
                    {
                        m_bSearching = false;
                        SetFollowPaused(false);
                    }
                    break;
                }
                case EVENT_DIG:
                {
                    m_creature->CastSpell(m_creature, SPELL_CREATE_TUBER, true);
                    m_foundNodes.push_back(m_targetNodeGuid);
                    m_targetNodeGuid.Clear();
                    m_bSearching = false;
                    m_events.ScheduleEvent(EVENT_RESUME_FOLLOW, Seconds(1));
                    break;
                }
                case EVENT_RESUME_FOLLOW:
                {
                    SetFollowPaused(false);
                    break;
                }
            }
        }
    }

    void UpdateAI(uint32 const uiDiff) override
    {
        if (!m_creature->GetVictim())
        {
            m_events.Update(uiDiff);
            UpdateEvents();
        }

        FollowerAI::UpdateAI(uiDiff);
    }
};

CreatureAI* GetAI_npc_snufflenose_gopher(Creature* pCreature)
{
    return new npc_snufflenose_gopherAI(pCreature);
}

bool EffectDummyCreature_npc_snufflenose_gopher(WorldObject* pCaster, uint32 uiSpellId, SpellEffectIndex uiEffIndex, Creature* pCreatureTarget)
{
    Unit* pUnit = pCaster->ToUnit();
    if (!pUnit)
    {
        return false;
    }

    // always check spellid and effectindex
    if (uiSpellId == SPELL_SNUFFLENOSE_COMMAND && uiEffIndex == EFFECT_INDEX_0)
    {
        if (pCreatureTarget->GetEntry() == NPC_SNUFFLENOSE_GOPHER)
        {
            // Do nothing if player has not targeted gopher
            if (pUnit->GetTargetGuid() != pCreatureTarget->GetObjectGuid())
            {
                // Send Spell_FAILED_BAD_TARGETS
                pCreatureTarget->SendPetCastFail(SPELL_SNUFFLENOSE_COMMAND, SPELL_FAILED_BAD_TARGETS);
                return false;
            }

            if (auto* pGopherAI = dynamic_cast<npc_snufflenose_gopherAI*>(pCreatureTarget->AI()))
            {
                pGopherAI->OnCommand(pUnit);
            }
        }
        // always return true when we are handling this spell and effect
        return true;
    }

    return false;
}

// 8555 - Left for Dead (Agathelos the Raging)
struct LeftForDeadScript : public SpellScript
{
    enum SpellLeftForDead : uint32
    {
        SPELL_LEFT_FOR_DEAD_FEIGN = 8359
    };

    // After the damage, which would otherwise put the target back into combat.
    void OnAfterHit(Spell* spell) const override
    {
        Unit* pTarget = spell->GetUnitTarget();
        if (pTarget && pTarget->IsAlive())
        {
            pTarget->CastSpell(pTarget, SPELL_LEFT_FOR_DEAD_FEIGN, true);
        }
    }
};

SpellScript* GetScript_LeftForDead(SpellEntry const*)
{
    return new LeftForDeadScript();
}

void AddSC_razorfen_kraul()
{
    Script* pNewScript;

    pNewScript = new Script;
    pNewScript->Name = "npc_snufflenose_gopher";
    pNewScript->GetAI = &GetAI_npc_snufflenose_gopher;
    pNewScript->pEffectDummyCreature = &EffectDummyCreature_npc_snufflenose_gopher;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "spell_left_for_dead";
    pNewScript->GetSpellScript = &GetScript_LeftForDead;
    pNewScript->RegisterSelf();
}
