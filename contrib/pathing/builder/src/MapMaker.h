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

// Plans the work for a map, and shares it among threads
#ifndef PATHING_MAP_MAKER_H
#define PATHING_MAP_MAKER_H

#include <condition_variable>
#include <deque>
#include <map>
#include "Seats.h"
#include "TileMaker.h"

namespace Pathing
{
    struct TileBlock
    {
        int fromX, fromY, toX, toY;
    };

    class MapMaker
    {
        public:
            // seats: shared with other maps that are made at the same time
            MapMaker(std::string const& map, FileStore& files, ModelStore& models, uint32_t threads, Seats& seats);

            // Reads which tiles there are. Has to come first. False if that fails
            bool Open();
            // 1 when a single building is the whole map
            uint32_t CountTiles() const;

            // ranges: none for the whole map. withAround: also the tiles around that were made before. redoAll:
            // does not skip anything. False if there was any failure
            bool Run(std::vector<TileBlock> const& ranges, bool withAround, bool redoAll);

        private:
            typedef std::pair<int, int> Place;              // y and x of a tile

            // A model of the map by its name in the ADTs
            struct Model
            {
                std::string name;
                bool isBuilding;
                uint32_t checksum = 0;                      // stays 0 if it cannot be read

                Model(std::string const& name_, bool isBuilding_) : name(name_), isBuilding(isBuilding_) { }
            };

            // A tile's own floors. Up to nine orders have a use for them, and with the last one they go.
            struct Draft
            {
                enum class State { Waiting, InWork, Done };

                Place place;
                bool hasFile = true;                        // an ADT
                nonstd::optional<uint32_t> sources;                    // the checksum of all that goes into it, if it can be read
                std::vector<Model const*> models;           // that stand there, until their checksums are in sources
                State state = State::Waiting;
                std::unique_ptr<TileMaker> tile;
            };

            // A file to be written
            struct Order
            {
                Place place;
                uint32_t sources;                           // the checksum of this tile and those around
                std::shared_ptr<Draft> drafts[9];           // row by row, null where the map has no tile
            };

            enum class Outcome { Written, Empty, Failed };

            std::string const m_mapName;
            FileStore& m_files;
            ModelStore& m_store;
            uint32_t m_threads;
            Seats& m_seats;
            MapFile m_file;
            nonstd::optional<Object> m_onlyBuilding;                   // instead of tiles, in some instances
            std::map<Place, std::string> m_journal;         // what was noted about each tile when it was made

            std::mutex m_mutex;                             // for the rest, the drafts' states and their tiles
            std::map<std::pair<std::string, bool>, Model*> m_modelsByName;
            std::deque<Model> m_models;
            std::condition_variable m_draftIsDone;
            std::deque<Order> m_orders;
            size_t m_orderCount = 0, m_finished = 0, m_failed = 0, m_empty = 0, m_crowded = 0;

            bool PlaceBuilding();
            std::string JournalName() const;
            void ReadJournal();
            static std::string Note(uint32_t sources, nonstd::optional<Bytes> const& file);
            std::string FileName(Place const& place) const;
            void ReadSources(Draft& draft);
            void LoadModel(Model& model);
            bool IsUpToDate(Order const& order) const;
            void OnThreads(std::function<void()> const& work) const;
            Draft* DraftToMake(Order const& order) const;
            void FillOrders();
            std::unique_ptr<TileMaker> MakeTile(Draft const& draft);
            Outcome Fill(Order const& order);
    };
}

#endif
