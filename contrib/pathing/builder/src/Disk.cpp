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

#ifdef _WIN32
// Hides what came after XP.
#undef _WIN32_WINNT
#undef WINVER
#define _WIN32_WINNT 0x0501
#define WINVER 0x0501
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "Disk.h"

#include <cstdio>

#ifdef _WIN32
static char const* const SEPARATORS = "\\/";

static bool HasAttributes(std::string const& path, bool isDirectory)
{
    DWORD const attributes = GetFileAttributesA(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) == isDirectory;
}

bool Disk::IsFile(std::string const& path) { return HasAttributes(path, false); }
bool Disk::IsDirectory(std::string const& path) { return HasAttributes(path, true); }

std::vector<std::string> Disk::List(std::string const& directory)
{
    std::vector<std::string> names;
    WIN32_FIND_DATAA entry;
    HANDLE const search = FindFirstFileA(Join(directory, "*").c_str(), &entry);
    if (search == INVALID_HANDLE_VALUE)
        return names;
    do
        names.push_back(entry.cFileName);
    while (FindNextFileA(search, &entry));
    FindClose(search);
    return names;
}

static void MakeOne(std::string const& path) { CreateDirectoryA(path.c_str(), nullptr); }
bool Disk::Replace(std::string const& from, std::string const& to)
{
    // It fails for as long as another thread or program reads the old file.
    for (int tries = 0; !MoveFileExA(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING); ++tries)
    {
        if (tries == 50 || (GetLastError() != ERROR_ACCESS_DENIED && GetLastError() != ERROR_SHARING_VIOLATION))
            return false;
        Sleep(10);
    }
    return true;
}
#else
static char const* const SEPARATORS = "/";

bool Disk::IsFile(std::string const& path)
{
    struct stat status;
    return !stat(path.c_str(), &status) && S_ISREG(status.st_mode);
}

bool Disk::IsDirectory(std::string const& path)
{
    struct stat status;
    return !stat(path.c_str(), &status) && S_ISDIR(status.st_mode);
}

std::vector<std::string> Disk::List(std::string const& directory)
{
    std::vector<std::string> names;
    if (DIR* const search = opendir(directory.empty() ? "." : directory.c_str()))
    {
        while (dirent const* entry = readdir(search))
            names.push_back(entry->d_name);
        closedir(search);
    }
    return names;
}

static void MakeOne(std::string const& path) { mkdir(path.c_str(), 0777); }
bool Disk::Replace(std::string const& from, std::string const& to) { return !rename(from.c_str(), to.c_str()); }
#endif

bool Disk::Exists(std::string const& path) { return IsFile(path) || IsDirectory(path); }
void Disk::Remove(std::string const& path) { remove(path.c_str()); }

std::string Disk::Join(std::string const& directory, std::string const& name)
{
    bool const isEnded = directory.empty() || directory.find_last_of(SEPARATORS) == directory.size() - 1;
    return directory + (isEnded ? "" : "/") + name;
}

std::string Disk::Parent(std::string const& path)
{
    size_t const end = path.find_last_of(SEPARATORS);
    return end == std::string::npos ? std::string() : path.substr(0, end);
}

bool Disk::MakeDirectory(std::string const& path)
{
    // Nothing is left of "/a" or "a" in the end, and "C:" is there.
    if (path.empty() || IsDirectory(path))
        return true;
    // Another thread or process may be making the same ones. Only the outcome counts.
    if (!MakeDirectory(Parent(path)))
        return false;
    MakeOne(path);
    return IsDirectory(path);
}
