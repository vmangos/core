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

#ifndef PATHING_DISK_H
#define PATHING_DISK_H

#include <string>
#include <vector>

// What C++14 cannot do with files and directories. On Windows it needs nothing newer than XP.
namespace Disk
{
    bool Exists(std::string const& path);
    bool IsFile(std::string const& path);
    bool IsDirectory(std::string const& path);
    // The names in a directory
    std::vector<std::string> List(std::string const& directory);

    std::string Join(std::string const& directory, std::string const& name);
    // Without the last name
    std::string Parent(std::string const& path);

    // With those above it. True when it is there in the end
    bool MakeDirectory(std::string const& path);
    // Moves a file to another name, over a file that has it
    bool Replace(std::string const& from, std::string const& to);
    void Remove(std::string const& path);
}

#endif
