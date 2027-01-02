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

// The library on the command line

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "Pathing.h"

static char const HELP[] =
    "PathingBuilder --from <directory> --to <directory> [options] <map>...\n"
    "\n"
    "Builds the path files for maps, by their directories in World/Maps, and for single buildings. Everything in one run\n"
    "takes less time than one after the other.\n"
    "\n"
    "  --from <directory>      output of PathingPrepare. Repeat it to add more: earlier ones win\n"
    "  --to <directory>        where the path files go. Valid ones from before are skipped\n"
    "  --building <name.wmo>   the floors of one building. Can be repeated\n"
    "  --buildings <file>      the same for all that a text file has the names of, one on each line\n"
    "  --tiles <x>,<y>         restricts the maps to one tile, <x>,<y>:<x>,<y> to a rectangle. Can be repeated\n"
    "  --touch-neighbors       brings finished tiles beside those up to date as well\n"
    "  --rebuild               skips nothing\n"
    "  --steepest 50|53        slope limit inside buildings in degrees, 50 if not given\n"
    "  --threads <count>       1 to 256, all that the computer has if not given\n"
    "\n"
    "Returns 0, or 1 after any failure, or 2 if it did not understand the command.\n";

static bool ReadSpan(std::string const& text, Pathing::TileSpan& span)
{
    size_t const colon = text.find(':');
    auto const readCorner = [](std::string const& corner, int& x, int& y)
    {
        char tail;
        return sscanf(corner.c_str(), "%d,%d%c", &x, &y, &tail) == 2;
    };
    return readCorner(text.substr(0, colon), span.fromX, span.fromY) &&
        readCorner(colon == std::string::npos ? text : text.substr(colon + 1), span.toX, span.toY);
}

static bool ReadLines(std::string const& path, std::vector<std::string>& lines)
{
    std::ifstream file(path);
    if (!file)
        return false;
    for (std::string line; std::getline(file, line);)
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty())
            lines.push_back(line);
    }
    return true;
}

// The command line, word by word
class Arguments
{
    public:
        Arguments(int count, char** words) : m_words(words + 1, words + count) { }

        // False if anything is wrong or missing
        bool Apply(Pathing::Settings& settings, std::vector<std::string>& maps, std::vector<std::string>& buildings)
        {
            while (m_at < m_words.size())
            {
                std::string const word = Next();
                if (word == "--from")
                    settings.clientDirectories.push_back(Next());
                else if (word == "--to")
                    settings.outputDirectory = Next();
                else if (word == "--building")
                    buildings.push_back(Next());
                else if (word == "--buildings")
                    m_isGood &= ReadLines(Next(), buildings);
                else if (word == "--touch-neighbors")
                    settings.withAround = true;
                else if (word == "--rebuild")
                    settings.redoAll = true;
                else if (word == "--tiles")
                {
                    Pathing::TileSpan span;
                    m_isGood &= ReadSpan(Next(), span);
                    settings.only.push_back(span);
                }
                else if (word == "--threads")
                    settings.threads = unsigned(Number(1, 256));
                else if (word == "--steepest")
                {
                    int const degrees = Number(50, 53);
                    m_isGood &= degrees == 50 || degrees == 53;
                    settings.slopes = degrees == 50 ? Pathing::Slopes::Upto50 : Pathing::Slopes::Upto53;
                }
                else
                {
                    m_isGood &= word.compare(0, 1, "-") != 0;
                    maps.push_back(word);
                }
            }
            return m_isGood && !(maps.empty() && buildings.empty()) && !settings.clientDirectories.empty() && !settings.outputDirectory.empty();
        }

    private:
        std::string Next()
        {
            if (m_at < m_words.size() && !m_words[m_at].empty())
                return m_words[m_at++];
            m_isGood = false;
            m_at = m_words.size();
            return std::string();
        }

        int Number(int low, int high)
        {
            int const number = atoi(Next().c_str());
            m_isGood &= number >= low && number <= high;
            return number;
        }

        std::vector<std::string> m_words;
        size_t m_at = 0;
        bool m_isGood = true;
};

int main(int argc, char** argv)
{
    Pathing::Settings settings;
    std::vector<std::string> maps, buildings;
    if (!Arguments(argc, argv).Apply(settings, maps, buildings))
    {
        fputs(HELP, stderr);
        return 2;
    }
    settings.log = [](bool isBad, std::string const& line)
    {
        FILE* const stream = isBad ? stderr : stdout;
        fprintf(stream, "%s\n", line.c_str());
        fflush(stream);
    };
    return Pathing::Build(maps, buildings, settings) ? 0 : 1;
}
