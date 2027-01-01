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

// Index of the saved instance data, never renumber.
enum RazorfenKraulData : uint32
{
    TYPE_WARD_KEEPERS            = 0,
    TYPE_AGATHELOS               = 1,
    TYPE_CHARLGA                 = 2,   // SPECIAL: summoned, alive
    TYPE_ROOGUG                  = 3,
    TYPE_AGGEM                   = 4,
    TYPE_JARGBA                  = 5,
    TYPE_RAMTUSK                 = 6,
    TYPE_BLIND_HUNTER            = 7,
    TYPE_HALMGAR                 = 8,
    RAZORFEN_KRAUL_MAX_ENCOUNTER = 9
};

enum RazorfenKraul : uint32
{
    NPC_OVERLORD_RAMTUSK         = 4420,
    NPC_CHARLGA_RAZORFLANK       = 4421,
    NPC_AGATHELOS                = 4422,
    NPC_AGGEM_THORNCURSE         = 4424,
    NPC_BLIND_HUNTER             = 4425,
    NPC_DEATH_SPEAKER_JARGBA     = 4428,
    NPC_WARD_KEEPER              = 4625,
    NPC_EARTHCALLER_HALMGAR      = 4842,
    NPC_ROOGUG                   = 6168,

    GO_AGATHELOS_WARD            = 21099
};

struct RazorfenKraulBoss
{
    uint32 entry;
    uint32 type;
};

static RazorfenKraulBoss const RazorfenKraulBosses[] =
{
    { NPC_WARD_KEEPER,          TYPE_WARD_KEEPERS },
    { NPC_AGATHELOS,            TYPE_AGATHELOS    },
    { NPC_CHARLGA_RAZORFLANK,   TYPE_CHARLGA      },
    { NPC_ROOGUG,               TYPE_ROOGUG       },
    { NPC_AGGEM_THORNCURSE,     TYPE_AGGEM        },
    { NPC_DEATH_SPEAKER_JARGBA, TYPE_JARGBA       },
    { NPC_OVERLORD_RAMTUSK,     TYPE_RAMTUSK      },
    { NPC_BLIND_HUNTER,         TYPE_BLIND_HUNTER },
    { NPC_EARTHCALLER_HALMGAR,  TYPE_HALMGAR      }
};

static Position const AgathelosSpawn = { 1992.56f, 1975.0f, 63.3999f, 0.750492f };
static Position const CharlgaSpawn   = { 2190.4f, 1864.29f, 79.1389f, 1.37881f };

struct instance_razorfen_kraul : public ScriptedInstance
{
    uint32 m_auiEncounter[RAZORFEN_KRAUL_MAX_ENCOUNTER];
    std::string m_strInstData;

    std::vector<ObjectGuid> m_wardKeeperGuids;
    ObjectGuid m_agathelosWardGuid;
    ObjectGuid m_agathelosGuid;
    ObjectGuid m_charlgaGuid;

    explicit instance_razorfen_kraul(Map* pMap) : ScriptedInstance(pMap)
    {
        instance_razorfen_kraul::Initialize();
    }

    void Initialize() override
    {
        std::fill(std::begin(m_auiEncounter), std::end(m_auiEncounter), 0);
    }

    static uint32 GetBossType(uint32 entry)
    {
        for (RazorfenKraulBoss const& boss : RazorfenKraulBosses)
        {
            if (boss.entry == entry)
            {
                return boss.type;
            }
        }

        return RAZORFEN_KRAUL_MAX_ENCOUNTER;
    }

    void SummonBoss(ObjectGuid& guid, uint32 entry, Position const& pos)
    {
        if (instance->GetCreature(guid))
        {
            return;
        }

        if (Creature* pBoss = instance->SummonCreature(entry, pos.x, pos.y, pos.z, pos.o))
        {
            guid = pBoss->GetObjectGuid();
        }
    }

    // A summoned boss is lost when his grid unloads or the server restarts.
    void SummonMissingBosses()
    {
        if (m_auiEncounter[TYPE_WARD_KEEPERS] == DONE && m_auiEncounter[TYPE_AGATHELOS] != DONE)
        {
            SummonBoss(m_agathelosGuid, NPC_AGATHELOS, AgathelosSpawn);
        }

        if (m_auiEncounter[TYPE_CHARLGA] == SPECIAL)
        {
            SummonBoss(m_charlgaGuid, NPC_CHARLGA_RAZORFLANK, CharlgaSpawn);
        }
    }

    void OnPlayerEnter(Player* pPlayer) override
    {
        ScriptedInstance::OnPlayerEnter(pPlayer);
        SummonMissingBosses();
    }

    void OnObjectCreate(GameObject* pGo) override
    {
        if (pGo->GetEntry() == GO_AGATHELOS_WARD)
        {
            m_agathelosWardGuid = pGo->GetObjectGuid();
            if (m_auiEncounter[TYPE_WARD_KEEPERS] == DONE)
            {
                pGo->SetGoState(GO_STATE_ACTIVE);
            }
        }
    }

    void OnCreatureCreate(Creature* pCreature) override
    {
        if (pCreature->GetEntry() == NPC_WARD_KEEPER)
        {
            m_wardKeeperGuids.push_back(pCreature->GetObjectGuid());
        }

        OnCreatureRespawn(pCreature);
    }

    // A killed boss stays dead for the life of the instance, also after his respawn time or a server restart.
    void OnCreatureRespawn(Creature* pCreature) override
    {
        uint32 const type = GetBossType(pCreature->GetEntry());
        if (type < RAZORFEN_KRAUL_MAX_ENCOUNTER && m_auiEncounter[type] == DONE)
        {
            pCreature->AddObjectToRemoveList();
        }
    }

    bool HasOtherWardKeeperAlive(Creature const* pDead) const
    {
        for (ObjectGuid const& guid : m_wardKeeperGuids)
        {
            Creature* pKeeper = instance->GetCreature(guid);
            if (pKeeper && pKeeper != pDead && pKeeper->IsAlive())
            {
                return true;
            }
        }

        return false;
    }

    void OnCreatureDeath(Creature* pCreature) override
    {
        if (pCreature->GetEntry() == NPC_WARD_KEEPER && HasOtherWardKeeperAlive(pCreature))
        {
            return;
        }

        // Every other creature has no type and is ignored there.
        SetData(GetBossType(pCreature->GetEntry()), DONE);
    }

    // He waits behind the ward until the first player comes near his cave.
    void ReleaseAgathelos()
    {
        SummonMissingBosses();

        Creature* pAgathelos = instance->GetCreature(m_agathelosGuid);
        if (!pAgathelos || !pAgathelos->IsAlive() || pAgathelos->GetDefaultMovementType() == WAYPOINT_MOTION_TYPE)
        {
            return;
        }

        pAgathelos->SetWalk(false);
        pAgathelos->SetDefaultMovementType(WAYPOINT_MOTION_TYPE);
        if (!pAgathelos->IsInCombat())
        {
            pAgathelos->GetMotionMaster()->MoveWaypoint();
        }
    }

    void SummonCharlga()
    {
        if (m_auiEncounter[TYPE_CHARLGA] == NOT_STARTED)
        {
            SetData(TYPE_CHARLGA, SPECIAL);
        }

        SummonMissingBosses();
    }

    void SetData(uint32 uiType, uint32 uiData) override
    {
        if (uiType >= RAZORFEN_KRAUL_MAX_ENCOUNTER || m_auiEncounter[uiType] == uiData)
        {
            return;
        }

        m_auiEncounter[uiType] = uiData;

        if (uiType == TYPE_WARD_KEEPERS && uiData == DONE)
        {
            DoUseDoorOrButton(m_agathelosWardGuid.GetRawValue());
            SummonMissingBosses();
        }

        if (uiData == DONE || uiData == SPECIAL)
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
        return uiType < RAZORFEN_KRAUL_MAX_ENCOUNTER ? m_auiEncounter[uiType] : 0;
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

        m_strInstData = chrIn;

        std::istringstream loadStream(chrIn);
        for (uint32& encounter : m_auiEncounter)
        {
            loadStream >> encounter;
        }

        OUT_LOAD_INST_DATA_COMPLETE;
    }
};

InstanceData* GetInstanceData_instance_razorfen_kraul(Map* pMap)
{
    return new instance_razorfen_kraul(pMap);
}

bool AreaTrigger_at_agathelos_cave(Player* pPlayer, AreaTriggerEntry const* /*pAt*/)
{
    if (auto* pInstance = static_cast<instance_razorfen_kraul*>(pPlayer->GetInstanceData()))
    {
        if (pPlayer->IsAlive())
        {
            pInstance->ReleaseAgathelos();
        }
    }

    return true;
}

bool AreaTrigger_at_charlga_bat_cave(Player* pPlayer, AreaTriggerEntry const* /*pAt*/)
{
    if (auto* pInstance = static_cast<instance_razorfen_kraul*>(pPlayer->GetInstanceData()))
    {
        if (pPlayer->IsAlive())
        {
            pInstance->SummonCharlga();
        }
    }

    return true;
}

void AddSC_instance_razorfen_kraul()
{
    Script* pNewScript;

    pNewScript = new Script;
    pNewScript->Name = "instance_razorfen_kraul";
    pNewScript->GetInstanceData = &GetInstanceData_instance_razorfen_kraul;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "at_agathelos_cave";
    pNewScript->pAreaTrigger = &AreaTrigger_at_agathelos_cave;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "at_charlga_bat_cave";
    pNewScript->pAreaTrigger = &AreaTrigger_at_charlga_bat_cave;
    pNewScript->RegisterSelf();
}
