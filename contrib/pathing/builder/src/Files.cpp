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

#include "Files.h"
#include <algorithm>
#include <array>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <random>

#include "Disk.h"

using namespace Pathing;

// [n][i]: what the byte i does to the checksum when n more bytes follow it
typedef std::array<std::array<uint32_t, 256>, 8> ChecksumSteps;

static ChecksumSteps MakeChecksumSteps()
{
    ChecksumSteps made;
    for (uint32_t i = 0; i < 256; ++i)
    {
        made[0][i] = i;
        for (int bit = 0; bit < 8; ++bit)
            made[0][i] = (made[0][i] & 1) ? (made[0][i] >> 1) ^ 0xEDB88320 : made[0][i] >> 1;
    }
    for (size_t n = 1; n < made.size(); ++n)
        for (uint32_t i = 0; i < 256; ++i)
            made[n][i] = made[0][uint8_t(made[n - 1][i])] ^ (made[n - 1][i] >> 8);
    return made;
}

void Checksum::Add(void const* data, size_t size)
{
    static ChecksumSteps const steps = MakeChecksumSteps();

    uint32_t value = m_value;
    uint8_t const* p = static_cast<uint8_t const*>(data);
    // Eight bytes at once
    for (; size >= 8; size -= 8, p += 8)
        value = steps[7][uint8_t(value ^ p[0])] ^ steps[6][uint8_t((value >> 8) ^ p[1])]
            ^ steps[5][uint8_t((value >> 16) ^ p[2])] ^ steps[4][uint8_t((value >> 24) ^ p[3])]
            ^ steps[3][p[4]] ^ steps[2][p[5]] ^ steps[1][p[6]] ^ steps[0][p[7]];
    for (; size; --size, ++p)
        value = steps[0][uint8_t(value ^ *p)] ^ (value >> 8);
    m_value = value;
}

std::string View::Text(size_t offset) const
{
    void const* end = offset < m_length ? memchr(m_begin + offset, 0, m_length - offset) : nullptr;
    return end ? std::string(reinterpret_cast<char const*>(m_begin + offset)) : std::string();
}

bool Pathing::ForChunks(View file, std::function<void(std::string const&, View)> const& use)
{
    size_t const header = 8;
    while (file.Has(0, header))
    {
        std::string name;
        for (int i = 3; i >= 0; --i)
            name += char(file.U8(i));
        size_t const size = file.U32(4);
        if (!file.Has(header, size))
            return false;
        use(name, file.From(header).First(size));
        file = file.From(header + size);
    }
    return true;
}

std::string Pathing::Lower(std::string text)
{
    for (char& c : text)
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
    return text;
}

std::string Pathing::WithExtension(std::string const& name, char const* extension)
{
    return name.substr(0, name.rfind('.')) + extension;
}

// Finds a name below a directory, whatever its case. What is not there is taken as it is written.
static std::string Locate(std::string path, std::string const& name)
{
    size_t start = 0;
    while (start < name.size())
    {
        size_t const end = std::min(name.find_first_of("\\/", start), name.size());
        std::string const part = name.substr(start, end - start);
        start = end + 1;
        if (part.empty())
            continue;

        // As PathingPrepare writes them, then as they are
        std::string found = Disk::Join(path, Lower(part));
        if (!Disk::Exists(found))
            found = Disk::Join(path, part);
        if (!Disk::Exists(found))
        {
            std::vector<std::string> const names = Disk::List(path);
            auto const name = std::find_if(names.begin(), names.end(), [&](std::string const& n) { return Lower(n) == Lower(part); });
            if (name != names.end())
                found = Disk::Join(path, *name);
        }
        path = found;
    }
    return path;
}

static nonstd::optional<Bytes> ReadAll(std::string const& path)
{
    if (!Disk::IsFile(path))
        return nonstd::nullopt;
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    std::streamoff const size = file.tellg();
    if (size <= 0)
        return nonstd::nullopt;
    Bytes bytes = Bytes(size_t(size));
    if (!file.seekg(0) || !file.read(reinterpret_cast<char*>(bytes.data()), std::streamsize(bytes.size())))
        return nonstd::nullopt;
    return bytes;
}

FileStore::FileStore(std::vector<std::string> const& sources, std::string const& output, Log log)
    : m_sources(sources.begin(), sources.end()), m_output(output), m_sink(std::move(log))
{
}

nonstd::optional<Bytes> FileStore::Read(std::string const& name) const
{
    for (std::string const& source : m_sources)
        if (nonstd::optional<Bytes> bytes = ReadAll(Locate(source, name)))
            return bytes;
    return nonstd::nullopt;
}

nonstd::optional<Bytes> FileStore::ReadOutput(std::string const& name) const
{
    return ReadAll(Locate(m_output, name));
}

std::string FileStore::MakePlace(std::string const& name)
{
    // Names come out of the client's files, and must not lead anywhere else.
    if (name.find("..") != std::string::npos || name.find(':') != std::string::npos)
        return std::string();
    std::lock_guard<std::mutex> guard(m_writeLock);
    std::string const path = Locate(m_output, name);
    Disk::MakeDirectory(Disk::Parent(path));
    return path;
}

bool FileStore::Write(std::string const& name, Bytes const& bytes)
{
    // Several processes may write the same file, so the name has to be one that none of the others takes.
    static uint32_t const process = std::random_device()();
    std::string const path = MakePlace(name);
    bool isSaved = false;
    if (!path.empty())
    {
        uint32_t number;
        {
            std::lock_guard<std::mutex> guard(m_writeLock);
            number = ++m_writes;
        }
        std::string const part = path + ".new" + std::to_string(process) + "_" + std::to_string(number);
        std::ofstream file(part, std::ios::binary);
        file.write(reinterpret_cast<char const*>(bytes.data()), std::streamsize(bytes.size()));
        file.close();
        isSaved = file && Disk::Replace(part, path);
        if (!isSaved)
            Disk::Remove(part);
    }
    if (!isSaved)
        Complain("%s: could not be written", name.c_str());
    return isSaved;
}

bool FileStore::Append(std::string const& name, std::string const& line)
{
    std::string const path = MakePlace(name);
    std::lock_guard<std::mutex> guard(m_writeLock);
    std::ofstream file(path, std::ios::binary | std::ios::app);
    file << line << '\n';
    file.close();
    return bool(file);
}

void FileStore::Remove(std::string const& name)
{
    Disk::Remove(Locate(m_output, name));
}

static std::string Format(char const* format, va_list args)
{
    char line[1024];
    vsnprintf(line, sizeof(line), format, args);
    return line;
}

void FileStore::Say(char const* format, ...) const
{
    va_list args;
    va_start(args, format);
    std::string const line = Format(format, args);
    va_end(args);
    std::lock_guard<std::mutex> guard(m_logLock);
    if (m_sink)
        m_sink(false, line);
}

void FileStore::Complain(char const* format, ...) const
{
    va_list args;
    va_start(args, format);
    std::string const line = Format(format, args);
    va_end(args);
    std::lock_guard<std::mutex> guard(m_logLock);
    if (m_sink)
        m_sink(true, line);
}
