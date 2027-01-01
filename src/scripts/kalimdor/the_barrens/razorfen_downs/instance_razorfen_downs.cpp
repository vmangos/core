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
enum RazorfenDownsData : uint32
{
    TYPE_TUTEN_KASH              = 0,
    TYPE_MORDRESH                = 1,
    TYPE_GLUTTON                 = 2,
    TYPE_RAGGLESNOUT             = 3,
    TYPE_AMNENNAR                = 4,
    RAZORFEN_DOWNS_MAX_ENCOUNTER = 5
};

enum RazorfenDowns : uint32
{
    NPC_TOMB_FIEND               = 7349,
    NPC_TOMB_REAVER              = 7351,
    NPC_RAGGLESNOUT              = 7354,
    NPC_TUTEN_KASH               = 7355,
    NPC_MORDRESH_FIRE_EYE        = 7357,
    NPC_AMNENNAR_THE_COLDBRINGER = 7358,
    NPC_GLUTTON                  = 8567,

    GO_GONG                      = 148917
};

struct RazorfenDownsBoss
{
    uint32 entry;
    uint32 type;
};

static RazorfenDownsBoss const RazorfenDownsBosses[] =
{
    { NPC_TUTEN_KASH,               TYPE_TUTEN_KASH  },
    { NPC_MORDRESH_FIRE_EYE,        TYPE_MORDRESH    },
    { NPC_GLUTTON,                  TYPE_GLUTTON     },
    { NPC_RAGGLESNOUT,              TYPE_RAGGLESNOUT },
    { NPC_AMNENNAR_THE_COLDBRINGER, TYPE_AMNENNAR    }
};

struct GongWaveSpawn
{
    uint32 wave;
    uint32 entry;
    Position pos;
};

// They come out of two corridors, a few start on the way to the gong.
static GongWaveSpawn const GongWaveSpawns[] =
{
    { 0, NPC_TOMB_FIEND,  { 2487.0f, 807.8f, 43.1f, 1.7f } },
    { 0, NPC_TOMB_FIEND,  { 2485.4f, 804.1f, 43.7f, 1.5f } },
    { 0, NPC_TOMB_FIEND,  { 2488.4f, 801.3f, 42.7f, 1.8f } },
    { 0, NPC_TOMB_FIEND,  { 2489.9f, 804.8f, 43.3f, 1.7f } },
    { 0, NPC_TOMB_FIEND,  { 2543.4f, 904.7f, 46.8f, 5.4f } },
    { 0, NPC_TOMB_FIEND,  { 2544.7f, 907.6f, 46.4f, 5.0f } },
    { 0, NPC_TOMB_FIEND,  { 2541.5f, 911.2f, 46.3f, 5.2f } },
    { 0, NPC_TOMB_FIEND,  { 2544.7f, 912.9f, 46.4f, 4.8f } },
    { 0, NPC_TOMB_FIEND,  { 2522.5f, 837.3f, 48.7f, 2.1f } },
    { 0, NPC_TOMB_FIEND,  { 2527.0f, 830.0f, 48.1f, 2.2f } },
    { 1, NPC_TOMB_REAVER, { 2489.1f, 806.6f, 43.2f, 3.7f } },
    { 1, NPC_TOMB_REAVER, { 2486.8f, 802.9f, 43.2f, 2.9f } },
    { 1, NPC_TOMB_REAVER, { 2542.8f, 904.9f, 46.8f, 4.6f } },
    { 1, NPC_TOMB_REAVER, { 2543.3f, 911.2f, 46.3f, 0.7f } },
    { 2, NPC_TUTEN_KASH,  { 2487.6f, 807.6f, 43.1f, 1.7f } }
};

static Position const GongAssaultPoint = { 2546.945f, 858.2354f, 51.4482f, 0.0f };

struct instance_razorfen_downs : public ScriptedInstance
{
    uint32 m_auiEncounter[RAZORFEN_DOWNS_MAX_ENCOUNTER];
    std::string m_strInstData;

    ObjectGuid m_gongGuid;
    uint32 m_gongWave;                      // number of defeated waves
    std::vector<ObjectGuid> m_waveGuids;

    explicit instance_razorfen_downs(Map* pMap) : ScriptedInstance(pMap)
    {
        instance_razorfen_downs::Initialize();
    }

    void Initialize() override
    {
        std::fill(std::begin(m_auiEncounter), std::end(m_auiEncounter), 0);
        m_gongWave = 0;
    }

    static uint32 GetBossType(uint32 entry)
    {
        for (RazorfenDownsBoss const& boss : RazorfenDownsBosses)
        {
            if (boss.entry == entry)
            {
                return boss.type;
            }
        }

        return RAZORFEN_DOWNS_MAX_ENCOUNTER;
    }

    void OnObjectCreate(GameObject* pGo) override
    {
        if (pGo->GetEntry() == GO_GONG)
        {
            m_gongGuid = pGo->GetObjectGuid();
            if (m_auiEncounter[TYPE_TUTEN_KASH] == DONE)
            {
                pGo->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NO_INTERACT);
            }
        }
    }

    void OnCreatureCreate(Creature* pCreature) override
    {
        OnCreatureRespawn(pCreature);
    }

    // A killed boss stays dead for the life of the instance, also after his respawn time or a server restart.
    void OnCreatureRespawn(Creature* pCreature) override
    {
        uint32 const type = GetBossType(pCreature->GetEntry());
        if (type < RAZORFEN_DOWNS_MAX_ENCOUNTER && m_auiEncounter[type] == DONE)
        {
            pCreature->AddObjectToRemoveList();
        }
    }

    bool IsWaveAlive() const
    {
        for (ObjectGuid const& guid : m_waveGuids)
        {
            Creature* pCreature = instance->GetCreature(guid);
            if (pCreature && pCreature->IsAlive())
            {
                return true;
            }
        }

        return false;
    }

    // The gong calls the next wave, it stays locked until the last mob of the wave is dead.
    bool StrikeGong(GameObject* pGong)
    {
        if (m_auiEncounter[TYPE_TUTEN_KASH] == DONE || IsWaveAlive())
        {
            return false;
        }

        pGong->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NO_INTERACT);

        m_waveGuids.clear();
        for (GongWaveSpawn const& spawn : GongWaveSpawns)
        {
            if (spawn.wave != m_gongWave)
            {
                continue;
            }

            if (Creature* pCreature = instance->SummonCreature(spawn.entry, spawn.pos.x, spawn.pos.y, spawn.pos.z, spawn.pos.o))
            {
                m_waveGuids.push_back(pCreature->GetObjectGuid());
                pCreature->GetMotionMaster()->MovePoint(0, GongAssaultPoint.x, GongAssaultPoint.y, GongAssaultPoint.z, MOVE_PATHFINDING | MOVE_RUN_MODE);
            }
        }

        return true;
    }

    void OnCreatureDeath(Creature* pCreature) override
    {
        // Every other creature has no type and is ignored there.
        SetData(GetBossType(pCreature->GetEntry()), DONE);

        if (std::find(m_waveGuids.begin(), m_waveGuids.end(), pCreature->GetObjectGuid()) == m_waveGuids.end() || IsWaveAlive())
        {
            return;
        }

        m_waveGuids.clear();
        ++m_gongWave;

        if (m_auiEncounter[TYPE_TUTEN_KASH] != DONE)
        {
            if (GameObject* pGong = instance->GetGameObject(m_gongGuid))
            {
                pGong->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NO_INTERACT);
            }
        }
    }

    void SetData(uint32 uiType, uint32 uiData) override
    {
        if (uiType >= RAZORFEN_DOWNS_MAX_ENCOUNTER || m_auiEncounter[uiType] == uiData)
        {
            return;
        }

        m_auiEncounter[uiType] = uiData;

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
        return uiType < RAZORFEN_DOWNS_MAX_ENCOUNTER ? m_auiEncounter[uiType] : 0;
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

InstanceData* GetInstanceData_instance_razorfen_downs(Map* pMap)
{
    return new instance_razorfen_downs(pMap);
}

bool GOHello_go_gong(Player* /*pPlayer*/, GameObject* pGo)
{
    auto* pInstance = static_cast<instance_razorfen_downs*>(pGo->GetInstanceData());
    if (!pInstance || !pInstance->StrikeGong(pGo))
    {
        return true;
    }

    // The core plays the animation of the gong.
    return false;
}

void AddSC_instance_razorfen_downs()
{
    Script* pNewScript;

    pNewScript = new Script;
    pNewScript->Name = "instance_razorfen_downs";
    pNewScript->GetInstanceData = &GetInstanceData_instance_razorfen_downs;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "go_gong";
    pNewScript->pGOHello = &GOHello_go_gong;
    pNewScript->RegisterSelf();
}
