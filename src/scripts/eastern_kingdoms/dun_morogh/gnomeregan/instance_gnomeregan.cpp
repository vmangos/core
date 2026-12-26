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

enum Gnomeregan
{
    // TYPE_* are the indexes of the saved instance data, never renumber them.
    // The DB uses TYPE_GRUBBIS (Emi event, condition 360) and TYPE_THERMAPLUGG (his EventAI).
    TYPE_GRUBBIS                = 0,
    TYPE_THERMAPLUGG            = 1,
    TYPE_VISCOUS_FALLOUT        = 2,
    TYPE_ELECTROCUTIONER        = 3,
    TYPE_CROWD_PUMMELER         = 4,
    INSTANCE_GNOMEREGAN_MAX_ENCOUNTER = 5,

    MAX_GNOME_FACES             = 6,

    NPC_CROWD_PUMMELER          = 6229,
    NPC_ELECTROCUTIONER_6000    = 6235,
    NPC_VISCOUS_FALLOUT         = 7079,
    NPC_MEKGINEER_THERMAPLUGG   = 7800,
    NPC_WALKING_BOMB            = 7915,

    GO_THE_FINAL_CHAMBER        = 142207,

    GO_GNOME_FACE_1             = 142211,
    GO_GNOME_FACE_2             = 142210,
    GO_GNOME_FACE_3             = 142209,
    GO_GNOME_FACE_4             = 142208,
    GO_GNOME_FACE_5             = 142213,
    GO_GNOME_FACE_6             = 142212,

    // 142214-142219, GO_BUTTON_1 + n switches off face n
    GO_BUTTON_1                 = 142214
};

static constexpr uint32 aGnomeFaces[MAX_GNOME_FACES] =
{
    GO_GNOME_FACE_1,
    GO_GNOME_FACE_2,
    GO_GNOME_FACE_3,
    GO_GNOME_FACE_4,
    GO_GNOME_FACE_5,
    GO_GNOME_FACE_6
};

enum GnomereganEvents : uint16
{
    // EVENT_BOMB_FACE_1 + face index, the six ids must stay contiguous
    EVENT_BOMB_FACE_1 = 1
};

constexpr float fBombSpawnZ = -316.2625f;

struct GnomereganBoss
{
    uint32 entry;
    uint32 type;
};

static GnomereganBoss const GnomereganBosses[] =
{
    { NPC_VISCOUS_FALLOUT,       TYPE_VISCOUS_FALLOUT },
    { NPC_ELECTROCUTIONER_6000,  TYPE_ELECTROCUTIONER },
    { NPC_CROWD_PUMMELER,        TYPE_CROWD_PUMMELER  },
    { NPC_MEKGINEER_THERMAPLUGG, TYPE_THERMAPLUGG     }
};

struct instance_gnomeregan : public ScriptedInstance
{
    uint32 m_auiEncounter[INSTANCE_GNOMEREGAN_MAX_ENCOUNTER] = {};
    std::string m_strInstData;

    // One bomb event per face while it is on
    EventMap m_events;
    ObjectGuid m_faceGuids[MAX_GNOME_FACES];
    bool m_faceActive[MAX_GNOME_FACES] = {};
    std::list<ObjectGuid> m_bombGuids;

    ObjectGuid m_thermapluggGuid;
    ObjectGuid m_finalChamberDoorGuid;

    explicit instance_gnomeregan(Map* pMap) : ScriptedInstance(pMap) {}

    static uint32 GetBossType(uint32 entry)
    {
        for (GnomereganBoss const& boss : GnomereganBosses)
        {
            if (boss.entry == entry)
            {
                return boss.type;
            }
        }

        return INSTANCE_GNOMEREGAN_MAX_ENCOUNTER;
    }

    void OnCreatureCreate(Creature* pCreature) override
    {
        if (pCreature->GetEntry() == NPC_MEKGINEER_THERMAPLUGG)
        {
            m_thermapluggGuid = pCreature->GetObjectGuid();
        }

        OnCreatureRespawn(pCreature);
    }

    void OnCreatureDeath(Creature* pCreature) override
    {
        uint32 const type = GetBossType(pCreature->GetEntry());
        if (type < INSTANCE_GNOMEREGAN_MAX_ENCOUNTER)
        {
            SetData(type, DONE);
        }
    }

    // A killed boss stays dead for the life of the instance, also after his respawn time or a server restart.
    void OnCreatureRespawn(Creature* pCreature) override
    {
        uint32 const type = GetBossType(pCreature->GetEntry());
        if (type < INSTANCE_GNOMEREGAN_MAX_ENCOUNTER && m_auiEncounter[type] == DONE)
        {
            pCreature->AddObjectToRemoveList();
        }
    }

    void OnObjectCreate(GameObject* pGo) override
    {
        if (pGo->GetEntry() == GO_THE_FINAL_CHAMBER)
        {
            m_finalChamberDoorGuid = pGo->GetObjectGuid();
            return;
        }

        for (uint8 i = 0; i < MAX_GNOME_FACES; ++i)
        {
            if (aGnomeFaces[i] == pGo->GetEntry())
            {
                m_faceGuids[i] = pGo->GetObjectGuid();
                return;
            }
        }
    }

    void SetData(uint32 uiType, uint32 uiData) override
    {
        if (uiType >= INSTANCE_GNOMEREGAN_MAX_ENCOUNTER)
        {
            return;
        }

        m_auiEncounter[uiType] = uiData;

        if (uiType == TYPE_THERMAPLUGG)
        {
            if (uiData == IN_PROGRESS)
            {
                DoUseFinalChamberDoor(true);

                // Face 03 always switches on at the pull
                DoActivateBombFace(2);
            }
            else if (uiData == DONE || uiData == FAIL)
            {
                DoUseFinalChamberDoor(false);

                for (uint8 i = 0; i < MAX_GNOME_FACES; ++i)
                {
                    DoDeactivateBombFace(i);
                }

                if (uiData == FAIL)
                {
                    for (ObjectGuid const& guid : m_bombGuids)
                    {
                        if (Creature* pBomb = instance->GetCreature(guid))
                        {
                            pBomb->ForcedDespawn();
                        }
                    }
                }
                m_bombGuids.clear();
            }
        }

        if (uiData == DONE)
        {
            OUT_SAVE_INST_DATA;

            std::ostringstream saveStream;
            for (uint32 const encounter : m_auiEncounter)
            {
                saveStream << encounter << " ";
            }

            m_strInstData = saveStream.str();

            SaveToDB();
            OUT_SAVE_INST_DATA_COMPLETE;
        }
    }

    char const* Save() override
    {
        return m_strInstData.c_str();
    }

    void Load(char const* chrIn) override
    {
        if (!chrIn)
        {
            OUT_LOAD_INST_DATA_FAIL;
            return;
        }

        OUT_LOAD_INST_DATA(chrIn);

        std::istringstream loadStream(chrIn);
        for (uint32& encounter : m_auiEncounter)
        {
            loadStream >> encounter;
            if (encounter == IN_PROGRESS)
            {
                encounter = NOT_STARTED;
            }
        }

        OUT_LOAD_INST_DATA_COMPLETE;
    }

    uint32 GetData(uint32 uiType) override
    {
        if (uiType < INSTANCE_GNOMEREGAN_MAX_ENCOUNTER)
        {
            return m_auiEncounter[uiType];
        }

        return 0;
    }

    void Update(uint32 uiDiff) override
    {
        m_events.Update(uiDiff);

        while (uint32 const eventId = m_events.ExecuteEvent())
        {
            DoSummonBomb(uint8(eventId - EVENT_BOMB_FACE_1));
            m_events.Repeat(Seconds(21));
        }
    }

    void DoActivateBombFace(uint8 uiIndex)
    {
        if (uiIndex >= MAX_GNOME_FACES || m_faceActive[uiIndex])
        {
            return;
        }

        DoUseDoorOrButton(m_faceGuids[uiIndex].GetRawValue());
        m_faceActive[uiIndex] = true;
        m_events.ScheduleEvent(EVENT_BOMB_FACE_1 + uiIndex, Milliseconds(500), Milliseconds(2500));
    }

    void DoDeactivateBombFace(uint8 uiIndex)
    {
        if (uiIndex >= MAX_GNOME_FACES || !m_faceActive[uiIndex])
        {
            return;
        }

        DoUseDoorOrButton(m_faceGuids[uiIndex].GetRawValue());
        m_faceActive[uiIndex] = false;
        m_events.CancelEvent(EVENT_BOMB_FACE_1 + uiIndex);
    }

    void DoSummonBomb(uint8 uiIndex)
    {
        m_bombGuids.remove_if([this](ObjectGuid const& guid)
        {
            Creature* pBomb = instance->GetCreature(guid);
            return !pBomb || !pBomb->IsAlive();
        });

        if (m_bombGuids.size() >= MAX_GNOME_FACES)
        {
            return;
        }

        Creature* pThermaplugg = instance->GetCreature(m_thermapluggGuid);
        GameObject* pFace = instance->GetGameObject(m_faceGuids[uiIndex]);
        if (!pThermaplugg || !pFace)
        {
            return;
        }

        // The bomb appears on the ledge in front of its face, 35 % of the way from the face to the boss' spawn
        Position const& home = pThermaplugg->GetHomePosition();
        float const fX = 0.35f * home.x + 0.65f * pFace->GetPositionX();
        float const fY = 0.35f * home.y + 0.65f * pFace->GetPositionY();

        // The bomb walks to the boss by its own spawn script (EventAI 791501)
        if (Creature* pBomb = pThermaplugg->SummonCreature(NPC_WALKING_BOMB, fX, fY, fBombSpawnZ, 0.0f, TEMPSUMMON_CORPSE_DESPAWN, 0))
        {
            m_bombGuids.push_back(pBomb->GetObjectGuid());
        }
    }

    void DoUseFinalChamberDoor(bool bLock)
    {
        GameObject* pDoor = instance->GetGameObject(m_finalChamberDoorGuid);
        if (!pDoor)
        {
            return;
        }

        if (bLock)
        {
            if (pDoor->getLootState() == GO_ACTIVATED)
            {
                pDoor->ResetDoorOrButton();
            }
            pDoor->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_LOCKED);
        }
        else
        {
            if (pDoor->getLootState() == GO_READY)
            {
                pDoor->UseDoorOrButton();
            }
            pDoor->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_LOCKED);
        }
    }
};

InstanceData* GetInstanceData_instance_gnomeregan(Map* pMap)
{
    return new instance_gnomeregan(pMap);
}

// 12709 - Collecting Fallout (Heavy Leaden Collection Phial)
struct GnomereganCollectingFalloutScript : public SpellScript
{
    uint32 chosenEffect = 0;

    void OnInit(Spell* /*spell*/) final
    {
        chosenEffect = urand(EFFECT_INDEX_0, EFFECT_INDEX_1);
    }

    bool OnEffectExecute(Spell* spell, SpellEffectIndex effIdx) const final
    {
        // only execute one of the trigger spell effects
        return effIdx == chosenEffect;
    }
};

SpellScript* GetScript_GnomereganCollectingFallout(SpellEntry const*)
{
    return new GnomereganCollectingFalloutScript();
}

enum Thermaplugg : uint32
{
    SPELL_ACTIVATE_BOMB_A     = 11511,
    SPELL_ACTIVATE_BOMB_B     = 11795
};

// Thermaplugg fights by EventAI and spell lists, his script only switches on a random face for Activate Bomb A / B.
// A face already on stays on.
bool EffectDummyCreature_spell_boss_thermaplugg(WorldObject* /*pCaster*/, uint32 uiSpellId, SpellEffectIndex uiEffIndex, Creature* pCreatureTarget)
{
    if ((uiSpellId != SPELL_ACTIVATE_BOMB_A && uiSpellId != SPELL_ACTIVATE_BOMB_B) || uiEffIndex != EFFECT_INDEX_0)
    {
        return false;
    }

    auto* pInstance = dynamic_cast<instance_gnomeregan*>(pCreatureTarget->GetInstanceData());
    if (!pInstance)
    {
        return false;
    }

    pInstance->DoActivateBombFace(urand(0, MAX_GNOME_FACES - 1));
    return true;
}

bool GOHello_go_gnomeface_button(Player* pPlayer, GameObject* pGo)
{
    auto* pInstance = dynamic_cast<instance_gnomeregan*>(pPlayer->GetInstanceData());
    if (!pInstance)
    {
        return false;
    }

    uint32 const uiIndex = pGo->GetEntry() - GO_BUTTON_1;
    if (uiIndex < MAX_GNOME_FACES)
    {
        pInstance->DoDeactivateBombFace(uint8(uiIndex));
    }

    return false;
}

void AddSC_instance_gnomeregan()
{
    Script* pNewScript;

    pNewScript = new Script;
    pNewScript->Name = "instance_gnomeregan";
    pNewScript->GetInstanceData = &GetInstanceData_instance_gnomeregan;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "spell_gnomeregan_collecting_fallout";
    pNewScript->GetSpellScript = &GetScript_GnomereganCollectingFallout;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "boss_thermaplugg";
    pNewScript->pEffectDummyCreature = &EffectDummyCreature_spell_boss_thermaplugg;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "go_gnomeface_button";
    pNewScript->pGOHello = &GOHello_go_gnomeface_button;
    pNewScript->RegisterSelf();
}
