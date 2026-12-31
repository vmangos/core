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

// Set and checked by the DB scripts. TYPE_* - TYPE_KELRIS is the index of the saved instance data, so TYPE_* stay
// contiguous and are never renumbered.
enum BlackfathomDeepsData : uint32
{
    TYPE_KELRIS                = 10,    // creature_ai_scripts 483204 (Kelris' death)
    TYPE_SHRINE                = 11,
    TYPE_AQUANIS               = 12,    // gameobject_scripts 32686 and conditions 502 (Fathom Stone)
    TYPE_AKUMAI                = 13,    // creature_ai_scripts 482901 (Aku'mai's death) and conditions 355
    TYPE_MORRIDUNE             = 14,    // areatrigger_scripts 762 and conditions 358 (Morridune's summon)
    BFD_MAX_ENCOUNTER          = 5,

    // Not saved. Incremented by the wave scripts (gameobject_scripts 32930-32933) after the wave is summoned.
    DATA_FIRES_LIT             = 15
};

// gameobject_scripts: the waves of the Fires of Aku'mai, keyed by the fire spawn guids. Any fire runs any wave.
enum BlackfathomDeepsScripts : uint32
{
    SCRIPT_WAVE_SOFTSHELLS     = 32930,
    SCRIPT_WAVE_SERVANTS       = 32931,
    SCRIPT_WAVE_SNAPJAWS       = 32932,
    SCRIPT_WAVE_CRUSTACEANS    = 32933
};

enum BlackfathomDeeps : uint32
{
    NPC_BARBED_CRUSTACEAN      = 4823,
    NPC_AKUMAI_SNAPJAW         = 4825,
    NPC_MURKSHALLOW_SOFTSHELL  = 4977,
    NPC_AKUMAI_SERVANT         = 4978,
    NPC_BARON_AQUANIS          = 12876,

    GO_PORTAL_OF_AKUMAI        = 21117,
    GO_FIRE_OF_AKUMAI_1        = 21118,
    GO_FIRE_OF_AKUMAI_2        = 21119,
    GO_FIRE_OF_AKUMAI_3        = 21120,
    GO_FIRE_OF_AKUMAI_4        = 21121,

    MAX_FIRES                  = 4
};

struct instance_blackfathom_deeps : public ScriptedInstance
{
    uint32 m_auiEncounter[BFD_MAX_ENCOUNTER];
    std::string m_strInstData;
    uint32 m_uiFiresLit;
    std::vector<uint32> m_vWavesLeft;
    ObjectGuid m_portalGuid;
    ObjectGuidSet m_waveGuids;

    explicit instance_blackfathom_deeps(Map* pMap) : ScriptedInstance(pMap)
    {
        instance_blackfathom_deeps::Initialize();
    }

    void Initialize() override
    {
        std::fill(std::begin(m_auiEncounter), std::end(m_auiEncounter), 0);

        m_uiFiresLit = 0;
        m_vWavesLeft = { SCRIPT_WAVE_SOFTSHELLS, SCRIPT_WAVE_SERVANTS, SCRIPT_WAVE_SNAPJAWS, SCRIPT_WAVE_CRUSTACEANS };
        m_portalGuid.Clear();
        m_waveGuids.clear();
    }

    // The four fires look alike and stand at random places, each one summons another wave. 0 when all were summoned.
    uint32 TakeRandomWave()
    {
        if (m_vWavesLeft.empty())
        {
            return 0;
        }

        auto const itr = m_vWavesLeft.begin() + urand(0, uint32(m_vWavesLeft.size()) - 1);
        uint32 const uiScriptId = *itr;
        m_vWavesLeft.erase(itr);
        return uiScriptId;
    }

    bool IsShrineDone() const
    {
        return m_auiEncounter[TYPE_SHRINE - TYPE_KELRIS] == DONE;
    }

    // A wave unit removed without dying does not keep the portal closed.
    bool AreAllWavesDead() const
    {
        if (m_uiFiresLit < MAX_FIRES)
        {
            return false;
        }

        for (ObjectGuid const& guid : m_waveGuids)
        {
            if (Creature* pCreature = instance->GetCreature(guid))
            {
                if (pCreature->IsAlive())
                {
                    return false;
                }
            }
        }

        return true;
    }

    void OnCreatureCreate(Creature* pCreature) override
    {
        switch (pCreature->GetEntry())
        {
            case NPC_BARBED_CRUSTACEAN:
            case NPC_AKUMAI_SNAPJAW:
            case NPC_MURKSHALLOW_SOFTSHELL:
            case NPC_AKUMAI_SERVANT:
            {
                // The fires summon the waves. The static spawns of 4823 and 4825 do not count.
                if (pCreature->IsTemporarySummon())
                {
                    m_waveGuids.insert(pCreature->GetObjectGuid());
                }
                break;
            }
        }
    }

    void OnCreatureDeath(Creature* pCreature) override
    {
        if (pCreature->GetEntry() == NPC_BARON_AQUANIS)
        {
            SetData(TYPE_AQUANIS, DONE);
            return;
        }

        if (m_waveGuids.erase(pCreature->GetObjectGuid()) && AreAllWavesDead())
        {
            SetData(TYPE_SHRINE, DONE);
        }
    }

    // Aquanis despawns alive when nobody fights him within his summon time. The Fathom Stone can then summon him
    // again (condition 502 needs NOT_STARTED).
    void OnCreatureRemove(Creature* pCreature) override
    {
        if (pCreature->GetEntry() == NPC_BARON_AQUANIS && GetData(TYPE_AQUANIS) != DONE)
        {
            SetData(TYPE_AQUANIS, NOT_STARTED);
        }
    }

    void OnObjectCreate(GameObject* pGo) override
    {
        switch (pGo->GetEntry())
        {
            case GO_PORTAL_OF_AKUMAI:
            {
                m_portalGuid = pGo->GetObjectGuid();
                if (IsShrineDone())
                {
                    pGo->SetGoState(GO_STATE_ACTIVE);
                }
                break;
            }
            case GO_FIRE_OF_AKUMAI_1:
            case GO_FIRE_OF_AKUMAI_2:
            case GO_FIRE_OF_AKUMAI_3:
            case GO_FIRE_OF_AKUMAI_4:
            {
                // The fires stay lit after the event, so the waves cannot be summoned again.
                if (IsShrineDone())
                {
                    pGo->SetGoState(GO_STATE_ACTIVE);
                    pGo->SetUInt32Value(GAMEOBJECT_FLAGS, GO_FLAG_LOCKED);
                }
                break;
            }
        }
    }

    void SetData(uint32 uiType, uint32 uiData) override
    {
        switch (uiType)
        {
            case DATA_FIRES_LIT:
            {
                m_uiFiresLit = uiData;
                return;
            }
            case TYPE_SHRINE:
            {
                if (uiData == DONE && !IsShrineDone())
                {
                    DoUseDoorOrButton(m_portalGuid.GetRawValue());
                }
                break;
            }
            case TYPE_KELRIS:
            case TYPE_AQUANIS:
            case TYPE_AKUMAI:
            case TYPE_MORRIDUNE:
            {
                break;
            }
            default:
            {
                return;
            }
        }

        m_auiEncounter[uiType - TYPE_KELRIS] = uiData;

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

    uint32 GetData(uint32 uiType) override
    {
        switch (uiType)
        {
            case DATA_FIRES_LIT:
            {
                return m_uiFiresLit;
            }
            case TYPE_KELRIS:
            case TYPE_SHRINE:
            case TYPE_AQUANIS:
            case TYPE_AKUMAI:
            case TYPE_MORRIDUNE:
            {
                return m_auiEncounter[uiType - TYPE_KELRIS];
            }
        }

        return 0;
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
};

InstanceData* GetInstanceData_instance_blackfathom_deeps(Map* pMap)
{
    return new instance_blackfathom_deeps(pMap);
}

// Each fire can be lit once, and only after Kelris died. It starts a random wave that was not summoned yet.
struct go_fire_of_akumaiAI : public GameObjectAI
{
    explicit go_fire_of_akumaiAI(GameObject* pGo) : GameObjectAI(pGo) {}

    bool OnUse(Unit* pUser) override
    {
        auto* pInstance = static_cast<instance_blackfathom_deeps*>(me->GetInstanceData());
        if (!pInstance || pInstance->GetData(TYPE_KELRIS) != DONE || me->GetGoState() != GO_STATE_READY)
        {
            return true;
        }

        me->UseDoorOrButton();

        if (uint32 const uiScriptId = pInstance->TakeRandomWave())
        {
            me->GetMap()->ScriptsStart(sGameObjectScripts, uiScriptId, pUser->GetObjectGuid(), me->GetObjectGuid());
        }

        return true;
    }
};

GameObjectAI* GetAI_go_fire_of_akumai(GameObject* pGo)
{
    return new go_fire_of_akumaiAI(pGo);
}

void AddSC_instance_blackfathom_deeps()
{
    Script* newscript;

    newscript = new Script;
    newscript->Name = "instance_blackfathom_deeps";
    newscript->GetInstanceData = &GetInstanceData_instance_blackfathom_deeps;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "go_fire_of_akumai";
    newscript->GOGetAI = &GetAI_go_fire_of_akumai;
    newscript->RegisterSelf();
}
