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

#include "Pathing.h"
#include <algorithm>
#include <atomic>
#include <set>
#include <thread>
#include "src/Disk.h"
#include "src/Limits.h"
#include "src/MapMaker.h"

bool Pathing::Build(std::vector<std::string> const& maps, std::vector<std::string> const& wmos, Settings const& settings)
{
    float const steepest = settings.slopes == Slopes::Upto50 ? Limits::STEEPEST_WMO_RELEASE : Limits::STEEPEST;
    FileStore files(settings.clientDirectories, settings.outputDirectory, settings.log);
    for (std::string const& directory : settings.clientDirectories)
        if (!Disk::IsDirectory(directory))
        {
            files.Complain("%s: is no directory", directory.c_str());
            return false;
        }
    if (settings.outputDirectory.empty() || !Disk::MakeDirectory(settings.outputDirectory))
    {
        files.Complain("the output directory is missing or cannot be made");
        return false;
    }

    // The computer may not tell how many it has.
    unsigned const threads = settings.threads ? settings.threads : std::max(1u, std::thread::hardware_concurrency());
    Seats seats(threads);
    std::vector<TileBlock> ranges;
    for (TileSpan const& span : settings.only)
        ranges.push_back({ span.fromX, span.fromY, span.toX, span.toY });

    // Each map has its own models, which go with it: all together would take too much memory for a 32 bit program.
    struct Project
    {
        ModelStore models;
        MapMaker maker;

        Project(std::string const& map, FileStore& files, float steepest, unsigned threads, Seats& seats)
            : models(files, steepest), maker(map, files, models, threads, seats) { }
    };
    auto const buildFloors = [&](Building& building) { MakeBuildingFloors(building, files, steepest); };
    std::atomic<bool> isGood{ true };
    std::vector<std::unique_ptr<Project>> projects;
    std::set<std::string> names;
    for (std::string const& map : maps)
    {
        if (!names.insert(Lower(map)).second)
            continue;
        projects.push_back(std::make_unique<Project>(map, files, steepest, threads, seats));
        projects.back()->models.buildFloors = buildFloors;
        if (!projects.back()->maker.Open())
        {
            isGood = false;
            projects.pop_back();
        }
    }
    // In a small map one thread often has to wait for another. The large ones come last, they have work for all until the end.
    std::stable_sort(projects.begin(), projects.end(), [](std::unique_ptr<Project> const& a, std::unique_ptr<Project> const& b)
    {
        return a->maker.CountTiles() < b->maker.CountTiles();
    });
    ModelStore others(files, steepest);
    others.buildFloors = buildFloors;

    // Side by side, but not too many: what is begun takes memory. A 32 bit program has too little for more than one.
    size_t const most = sizeof(void*) < 8 ? 1 : 8;
    std::atomic<size_t> next{ 0 };
    auto const work = [&]
    {
        for (size_t i; (i = next++) < projects.size() + wmos.size();)
        {
            if (i < projects.size())
            {
                if (!projects[i]->maker.Run(ranges, settings.withAround, settings.redoAll))
                    isGood = false;
                projects[i].reset();
                continue;
            }
            std::string const& wmo = wmos[i - projects.size()];
            Seats::Taken const seat(seats);
            if (Building const* building = others.LoadedBuilding(wmo))
                files.Say("%s %s, it has %u floors", building->isMade ? "Built" : "Kept", wmo.c_str(), uint32_t(building->floors.size()));
            else
                isGood = false;
        }
    };
    std::vector<std::thread> crew;
    for (size_t i = 1; i < std::min<size_t>({ most, threads, projects.size() + wmos.size() }); ++i)
        crew.emplace_back(work);
    work();
    for (std::thread& thread : crew)
        thread.join();
    return isGood;
}

bool Pathing::BuildMap(std::string const& map, Settings const& settings)
{
    return Build({ map }, {}, settings);
}

bool Pathing::BuildModel(std::string const& wmo, Settings const& settings)
{
    return Build({}, { wmo }, settings);
}
