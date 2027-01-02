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

#include "MapMaker.h"
#include <atomic>
#include <chrono>
#include <set>
#include <thread>
#include "Limits.h"

using namespace Pathing;

// Part of every tile's checksum. Whenever other files come out of the same sources, this has to change.
static uint32_t const TILE_RULES = 1;

typedef std::chrono::steady_clock Clock;
static double SecondsSince(Clock::time_point start) { return std::chrono::duration<double>(Clock::now() - start).count(); }

MapMaker::MapMaker(std::string const& map, FileStore& files, ModelStore& models, uint32_t threads, Seats& seats)
    : m_mapName(map), m_files(files), m_store(models), m_threads(threads), m_seats(seats)
{
}

bool MapMaker::Open()
{
    return m_file.Load(m_files, m_mapName);
}

uint32_t MapMaker::CountTiles() const
{
    uint32_t count = 0;
    for (auto const& row : m_file.hasTile)
        count += uint32_t(std::count(row.begin(), row.end(), true));
    return m_file.building ? 1 : count;
}

void MapMaker::OnThreads(std::function<void()> const& work) const
{
    std::vector<std::thread> threads;
    for (uint32_t i = 0; i < m_threads; ++i)
        threads.emplace_back(work);
    for (std::thread& thread : threads)
        thread.join();
}

// Finds the tiles that the building of an instance stands on. Its box is measured: the one in the file is far off for some.
bool MapMaker::PlaceBuilding()
{
    Spawn const& spawn = *m_file.building;
    Building const* building = m_store.LoadedBuilding(spawn.name);
    if (!building)
        return false;
    Placement const place(spawn.position, spawn.rotation, 1.0f);
    Box extents;
    for (Room const& room : building->rooms)
        for (Vec3 const& point : room.points)
            extents.Add(place.ToWorld<X, X>(point));
    m_onlyBuilding.emplace(building, place, extents, spawn.id);
    auto const isUnder = [](float low, float high, int tile) { return TileEnds(tile).first <= high && low <= TileEnds(tile).second; };
    for (int y = 0; y < TILES; ++y)
    {
        bool const isRowUnder = isUnder(extents.low.x, extents.high.x, y);
        for (int x = 0; x < TILES; ++x)
            m_file.hasTile[y][x] = isRowUnder && isUnder(extents.low.y, extents.high.y, x);
    }
    return true;
}

// ---- The journal: a line for every tile, with what it was made of and what came out. A later line replaces an earlier one.

std::string MapMaker::JournalName() const
{
    return "World\\Maps\\" + m_mapName + "\\" + m_mapName + ".journal";
}

std::string MapMaker::FileName(Place const& place) const
{
    return TilePath(m_mapName, place.second, place.first, ".pm4", 2);
}

// file: nothing for a tile without floors, which has none
std::string MapMaker::Note(uint32_t sources, nonstd::optional<Bytes> const& file)
{
    char text[64];
    if (file)
    {
        Checksum checksum;
        checksum.Add(*file);
        snprintf(text, sizeof(text), "from %08x came %08x", sources, checksum.Get());
    }
    else
        snprintf(text, sizeof(text), "from %08x came nothing", sources);
    return text;
}

void MapMaker::ReadJournal()
{
    nonstd::optional<Bytes> const bytes = m_files.ReadOutput(JournalName());
    if (!bytes)
        return;
    std::string const text(bytes->begin(), bytes->end());
    for (size_t start = 0, end; (end = text.find('\n', start)) != std::string::npos; start = end + 1)
    {
        std::string const line = text.substr(start, end - start);
        size_t const colon = line.find(": ");
        int x, y;
        if (colon != std::string::npos && sscanf(line.c_str(), "%d,%d:", &x, &y) == 2)
            m_journal[{ y, x }] = line.substr(colon + 2);
    }
}

// Whether the tile would come out as it is. The file itself is looked at, too.
bool MapMaker::IsUpToDate(Order const& order) const
{
    auto const entry = m_journal.find(order.place);
    return entry != m_journal.end()
        && (entry->second == Note(order.sources, nonstd::nullopt) || entry->second == Note(order.sources, m_files.ReadOutput(FileName(order.place))));
}

// ---- Planning

// Takes the checksum of a tile's file and notes the models that it names. These are not loaded yet: a large building takes
// seconds, and the other threads would all come to wait for it.
void MapMaker::ReadSources(Draft& draft)
{
    Checksum checksum;
    if (m_onlyBuilding)
    {
        checksum.Add(m_file.checksum);
        checksum.Add(m_onlyBuilding->building->checksum);
        draft.sources = checksum.Get();
        return;
    }

    std::string const name = TilePath(m_mapName, draft.place.second, draft.place.first, ".adt", 1);
    TileFile file;
    nonstd::optional<Bytes> const bytes = m_files.Read(name);
    draft.hasFile = bool(bytes);
    if (!bytes || !file.Parse(m_files, name, *bytes))
        return;
    draft.sources = file.checksum;
    std::lock_guard<std::mutex> guard(m_mutex);
    auto const note = [&](Spawn const& spawn, bool isBuilding)
    {
        Model*& model = m_modelsByName[{ spawn.name, isBuilding }];
        if (!model)
        {
            m_models.push_back({ spawn.name, isBuilding, 0 });
            model = &m_models.back();
        }
        draft.models.push_back(model);
    };
    for (Spawn const& spawn : file.doodads)
        note(spawn, false);
    for (Spawn const& spawn : file.buildings)
        note(spawn, true);
}

void MapMaker::LoadModel(Model& model)
{
    if (model.isBuilding)
    {
        if (Building const* building = m_store.LoadedBuilding(model.name))
            model.checksum = building->checksum;
    }
    else if (Doodad const* doodad = m_store.LoadedDoodad(model.name))
        model.checksum = doodad->checksum;
}

bool MapMaker::Run(std::vector<TileBlock> const& ranges, bool withAround, bool redoAll)
{
    Clock::time_point const start = Clock::now();
    char const* const map = m_mapName.c_str();
    if (m_file.building)
    {
        Seats::Taken const seat(m_seats);
        if (!PlaceBuilding())
            return false;
    }
    ReadJournal();

    auto const isAskedFor = [&](int x, int y)
    {
        return ranges.empty() || std::any_of(ranges.begin(), ranges.end(),
            [=](TileBlock const& block) { return block.fromX <= x && x <= block.toX && block.fromY <= y && y <= block.toY; });
    };
    // The tile itself and those around that the map has, by their place in the nine
    auto const forNine = [&](Place const& place, auto use)
    {
        for (int i = 0; i < 9; ++i)
        {
            Place const other(place.first + i / 3 - 1, place.second + i % 3 - 1);
            if (other.first >= 0 && other.first < TILES && other.second >= 0 && other.second < TILES && m_file.hasTile[other.first][other.second])
                use(i, other);
        }
    };

    std::set<Place> toCheck;
    for (int y = 0; y < TILES; ++y)
        for (int x = 0; x < TILES; ++x)
            if (m_file.hasTile[y][x] && isAskedFor(x, y))
            {
                toCheck.insert({ y, x });
                if (withAround)
                    forNine({ y, x }, [&](int, Place const& other) { if (m_journal.count(other)) toCheck.insert(other); });
            }
    if (toCheck.empty() && !ranges.empty())
    {
        m_files.Complain("%s: the map has no tile there", map);
        return false;
    }

    std::map<Place, std::shared_ptr<Draft>> drafts;
    std::vector<Draft*> unchecked;
    for (Place const& place : toCheck)
        forNine(place, [&](int, Place const& other)
        {
            std::shared_ptr<Draft>& draft = drafts[other];
            if (draft)
                return;
            draft = std::make_shared<Draft>();
            draft->place = other;
            unchecked.push_back(draft.get());
        });
    auto const forAll = [&](size_t count, auto use)
    {
        std::atomic<size_t> next{ 0 };
        OnThreads([&]
        {
            for (size_t i; (i = next++) < count;)
            {
                Seats::Taken const seat(m_seats);
                use(i);
            }
        });
    };
    forAll(unchecked.size(), [&](size_t i) { ReadSources(*unchecked[i]); });
    // Buildings first, they take the longest.
    std::vector<Model*> toLoad;
    for (Model& model : m_models)
        toLoad.push_back(&model);
    std::stable_partition(toLoad.begin(), toLoad.end(), [](Model const* model) { return model->isBuilding; });
    forAll(toLoad.size(), [&](size_t i) { LoadModel(*toLoad[i]); });
    for (Draft* draft : unchecked)
    {
        if (!draft->sources || m_onlyBuilding)
            continue;
        Checksum checksum;
        checksum.Add(*draft->sources);
        for (Model const* model : draft->models)
            checksum.Add(model->checksum);
        draft->sources = checksum.Get();
        std::vector<Model const*>().swap(draft->models);
    }

    size_t withoutFile = 0;
    for (Place const& place : toCheck)
    {
        if (!drafts.at(place)->hasFile)
        {
            ++withoutFile;
            continue;
        }
        Order order = { place, 0, {} };
        forNine(place, [&](int i, Place const& other) { if (drafts.at(other)->hasFile) order.drafts[i] = drafts.at(other); });
        Checksum checksum;
        checksum.Add(TILE_RULES);
        for (std::shared_ptr<Draft> const& draft : order.drafts)
            checksum.Add(draft && draft->sources ? *draft->sources : 0);
        order.sources = checksum.Get();
        if ((redoAll && isAskedFor(place.second, place.first)) || !IsUpToDate(order))
            m_orders.push_back(std::move(order));
    }
    drafts.clear();                                         // now only the orders hold them
    m_orderCount = m_orders.size();
    if (withoutFile)
        m_files.Say("%s: the client lacks the files of %u tiles", map, uint32_t(withoutFile));
    m_files.Say("%s: making %u tiles, nothing has changed for %u", map, uint32_t(m_orderCount), uint32_t(toCheck.size() - withoutFile - m_orderCount));

    if (m_orderCount)
        OnThreads([this] { FillOrders(); });

    if (m_crowded)
        m_files.Say("%s: %u tiles are so crowded that a few ways may be missing (over %u floors in one spot)", map, uint32_t(m_crowded), FloorIndex::MOST_HITS);
    if (size_t const bad = m_store.CountBad())
        m_files.Say("%s: went without %u models, they could not be read", map, uint32_t(bad));
    m_files.Say("%s: finished after %.1f s: %u files, %u failures; %u buildings made, %u reused", map, SecondsSince(start),
        uint32_t(m_orderCount - m_failed - m_empty), uint32_t(m_failed), uint32_t(m_store.CountBuildings(true)), uint32_t(m_store.CountBuildings(false)));
    return !m_failed;
}

// ---- Making

// A draft that nobody has begun, for this order or else for one of the next. Not for any: each takes memory until it is used.
MapMaker::Draft* MapMaker::DraftToMake(Order const& order) const
{
    auto const findIn = [](Order const& one) -> Draft*
    {
        for (std::shared_ptr<Draft> const& draft : one.drafts)
            if (draft && draft->state == Draft::State::Waiting)
                return draft.get();
        return nullptr;
    };
    Draft* found = findIn(order);
    for (size_t i = 0; !found && i < m_orders.size() && i < m_threads; ++i)
        found = findIn(m_orders[i]);
    return found;
}

// What each thread does. An order needs up to nine drafts, which whoever comes first makes. While others are still at some
// of them, a thread makes those that will be needed next.
void MapMaker::FillOrders()
{
    std::unique_lock<std::mutex> lock(m_mutex);
    while (!m_orders.empty())
    {
        Order order = std::move(m_orders.front());
        m_orders.pop_front();
        auto const isReady = [&]
        {
            return std::all_of(std::begin(order.drafts), std::end(order.drafts),
                [](std::shared_ptr<Draft> const& draft) { return !draft || draft->state == Draft::State::Done; });
        };
        while (!isReady())
        {
            Draft* const draft = DraftToMake(order);
            if (!draft)
            {
                m_draftIsDone.wait(lock);
                continue;
            }
            draft->state = Draft::State::InWork;            // its order waits for that, and keeps it
            lock.unlock();
            std::unique_ptr<TileMaker> tile;
            {
                Seats::Taken const seat(m_seats);
                tile = MakeTile(*draft);
            }
            lock.lock();
            draft->tile = std::move(tile);
            draft->state = Draft::State::Done;
            m_draftIsDone.notify_all();
        }

        lock.unlock();
        Outcome outcome;
        {
            Seats::Taken const seat(m_seats);
            outcome = Fill(order);
        }
        bool const isCrowded = outcome == Outcome::Written && order.drafts[4]->tile->IsOverfull();
        order = Order();                                    // without the lock, as it can take a while
        lock.lock();
        m_crowded += isCrowded;
        m_empty += outcome == Outcome::Empty;
        m_failed += outcome == Outcome::Failed;
    }
}

std::unique_ptr<TileMaker> MapMaker::MakeTile(Draft const& draft)
{
    int const x = draft.place.second, y = draft.place.first;
    if (m_onlyBuilding)
        return std::make_unique<TileMaker>(x, y, *m_onlyBuilding);
    std::string const name = TilePath(m_mapName, x, y, ".adt", 1);
    TileFile file;
    nonstd::optional<Bytes> const bytes = draft.sources ? m_files.Read(name) : nonstd::nullopt;
    if (!bytes || !file.Parse(m_files, name, *bytes))
        return nullptr;
    return std::make_unique<TileMaker>(x, y, std::move(file), m_store);
}

MapMaker::Outcome MapMaker::Fill(Order const& order)
{
    std::string const name = FileName(order.place);
    TileMaker* const tile = order.drafts[4]->tile.get();
    if (!tile)
    {
        m_files.Complain("%s: cannot be made without its ADT", name.c_str());
        return Outcome::Failed;
    }

    // Where a map is one building, its box covers many tiles that have no floor. Those get no file.
    nonstd::optional<Bytes> bytes;
    bool const isEmpty = m_onlyBuilding && !tile->CountFloors();
    if (!isEmpty)
    {
        TileMaker::Around around = {};
        for (int i = 0; i < 9; ++i)
            around[i] = order.drafts[i] ? order.drafts[i]->tile.get() : nullptr;
        bytes = tile->Finish(around);
        if (!bytes)
            m_files.Complain("%s: has more places to step from ground to floor than fit in a file", name.c_str());
        if (!bytes || !m_files.Write(name, *bytes))
            return Outcome::Failed;
    }
    else if (m_journal.count(order.place))
    {
        // Takes away one of its own from an earlier run, but none that somebody has put there
        uint32_t sources;
        std::string const& note = m_journal.at(order.place);
        if (sscanf(note.c_str(), "from %x", &sources) == 1)
            if (nonstd::optional<Bytes> const old = m_files.ReadOutput(name))
                if (note == Note(sources, old))
                    m_files.Remove(name);
    }

    std::string const where = std::to_string(order.place.second) + "," + std::to_string(order.place.first);
    m_files.Append(JournalName(), (where + ": " + Note(order.sources, bytes)).c_str());
    if (isEmpty)
        return Outcome::Empty;
    size_t left;
    {
        std::lock_guard<std::mutex> guard(m_mutex);
        left = m_orders.size();
    }
    m_files.Say("%s %s: %u floors, %u kB, %u tiles to go", m_mapName.c_str(), where.c_str(), uint32_t(tile->CountFloors()), uint32_t(bytes->size() / 1024), uint32_t(left));
    return Outcome::Written;
}
