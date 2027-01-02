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

// The library's interface. BuildMap() writes a PM4 for each tile and a PD4 for each building it meets on the way.
// CommandLine.cpp shows its use.
//
//     Pathing::Settings settings;
//     settings.clientDirectories = { "client" };   // unpacked and converted by PathingPrepare
//     settings.outputDirectory = "out";
//     bool ok = Pathing::BuildMap("Azeroth", settings);
#ifndef PATHING_PATHING_H
#define PATHING_PATHING_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace Pathing
{
    // How steep a floor of a building can be: it was changed once
    enum class Slopes
    {
        Upto50,                                            // 50 degrees
        Upto53,                                           // 53 degrees
    };

    // Numbered as the ADTs, the last one included
    struct TileSpan
    {
        int fromX, fromY, toX, toY;
    };

    struct Settings
    {
        // Unpacked archives. If a file is in more than one, the earlier directory wins.
        std::vector<std::string> clientDirectories;
        // Tiles go to World/Maps/<map>, a building's floors beside its name. Valid ones from before are skipped.
        // Other slopes need another directory.
        std::string outputDirectory;
        Slopes slopes = Slopes::Upto50;
        unsigned threads = 0;                               // 0: as many as the computer has
        std::vector<TileSpan> only;                         // of a map; none for all
        bool withAround = false;                            // also the tiles around those, if they were made before
        bool redoAll = false;
        // Gets whole lines. Any thread may call it.
        std::function<void(bool isBad, std::string const& line)> log;
    };

    // By its directory in World/Maps. False when something failed
    bool BuildMap(std::string const& map, Settings const& settings);
    // The floors of one building: "World\wmo\...\name.wmo"
    bool BuildModel(std::string const& wmo, Settings const& settings);
    // Any number of both, which is faster than one after the other. settings.only goes for all of the maps.
    bool Build(std::vector<std::string> const& maps, std::vector<std::string> const& wmos, Settings const& settings);
}

#endif
