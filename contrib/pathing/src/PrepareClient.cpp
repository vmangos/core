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
 */

// Unpacks what PathingBuilder needs of a 1.12 client into a directory, for its option --from.
//
//   PathingPrepare <client's Data directory> <output directory>
//
// WDT, ADT and WMO files go to PathingBuilder as they are. Of an M2 it expects another layout of
// the header than the client has. So every M2 is written anew, with nothing in it but its boxes and its collision.
//
// All paths are written in lower case, since the archives do not agree on one spelling. Two more files are for
// generate_pathing.py: maps.txt (id, directory) and gameobjects.txt (display id, model).
//
// PathingBuilder makes a .pd4 of WMOs only. The game objects that are M2s (most elevators) are given to it as WMOs too:
// gameobjects/go<display id>.wmo is the collision of the model as the one group of a WMO.

#include "libmpq/mpq.h"
#include "builder/src/Disk.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

typedef std::vector<uint8_t> Bytes;

// The highest priority first. Numbered patches of other origin are left out on purpose: the data has to be the
// server's, not that of a modified client.
static char const* const ARCHIVES[] =
{
    "patch-2.MPQ", "patch.MPQ", "terrain.MPQ", "wmo.MPQ", "model.MPQ", "dbc.MPQ", "base.MPQ", "misc.MPQ", "texture.MPQ"
};

static std::string ToLower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return text;
}

static bool EndsWith(std::string const& text, char const* end)
{
    std::string const tail(end);
    return tail.size() <= text.size() && std::equal(tail.rbegin(), tail.rend(), text.rbegin());
}

template <class T>
static bool Read(Bytes const& data, size_t offset, T& value)
{
    if (offset > data.size() || data.size() - offset < sizeof(T))
        return false;
    memcpy(&value, data.data() + offset, sizeof(T));
    return true;
}

template <class T>
static void Append(Bytes& data, T const& value)
{
    uint8_t const* bytes = reinterpret_cast<uint8_t const*>(&value);
    data.insert(data.end(), bytes, bytes + sizeof(T));
}

// libmpq archives are not thread safe: every thread opens its own.
class Client
{
    public:
        explicit Client(std::string const& data)
        {
            for (char const* name : ARCHIVES)
            {
                mpq_archive_s* archive = nullptr;
                if (!libmpq__archive_open(&archive, Disk::Join(data, name).c_str(), -1))
                    m_archives.push_back(archive);
            }
        }
        ~Client()
        {
            for (mpq_archive_s* archive : m_archives)
                libmpq__archive_close(archive);
        }
        Client(Client const&) = delete;
        Client& operator=(Client const&) = delete;

        size_t Count() const { return m_archives.size(); }

        bool ReadFrom(size_t index, char const* name, Bytes& data) const
        {
            uint32_t number;
            libmpq__off_t size = 0, read = 0;
            if (libmpq__file_number(m_archives[index], name, &number) ||
                libmpq__file_size_unpacked(m_archives[index], number, &size) || size <= 0)
                return false;
            data.resize(size_t(size));
            return !libmpq__file_read(m_archives[index], number, data.data(), size, &read) && read == size;
        }

        bool ReadFile(std::string const& name, Bytes& data) const
        {
            for (size_t i = 0; i < m_archives.size(); ++i)
                if (ReadFrom(i, name.c_str(), data))
                    return true;
            return false;
        }

    private:
        std::vector<mpq_archive_s*> m_archives;
};

static bool Save(std::string const& path, Bytes const& data)
{
    Disk::MakeDirectory(Disk::Parent(path));
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<char const*>(data.data()), std::streamsize(data.size()));
    file.close();                                           // a full disk shows here at the latest
    return !file.fail();
}

static std::string OutputPath(std::string const& root, std::string const& name)
{
    std::string path = ToLower(name);
    std::replace(path.begin(), path.end(), '\\', '/');
    return Disk::Join(root, path);
}

// Undercity_144.wmo of 1.12 is a byte short, in its last vertex color. The client does not mind, PathingBuilder leaves the
// whole city out for it.
static void MendEnd(Bytes& data)
{
    static uint64_t const MAX_MISSING = 4;
    uint64_t offset = 0;
    uint32_t size;
    while (offset < data.size() && Read(data, size_t(offset) + 4, size))
        offset += 8 + uint64_t(size);
    if (offset > data.size() && offset - data.size() <= MAX_MISSING)
        data.resize(size_t(offset));
}

struct Vec3 { float x, y, z; };

struct Collision
{
    float boxes[14];            // of the model and of its collision: low, high, radius
    std::vector<uint16_t> indices;
    std::vector<Vec3> vertices;
};

// 1.12's MD20 has the boxes at 0xB4, and after them the arrays of the collision.
static bool ReadCollision(Bytes const& data, Collision& collision)
{
    static size_t const OLD_BOXES = 0xB4;
    uint32_t version, counts[4];
    if (data.size() < 8 || memcmp(data.data(), "MD20", 4) || !Read(data, 4, version) || version > 257 ||
        !Read(data, OLD_BOXES, collision.boxes) || !Read(data, OLD_BOXES + sizeof(collision.boxes), counts))
        return false;

    uint64_t const indexBytes = uint64_t(counts[0]) * sizeof(uint16_t), vertexBytes = uint64_t(counts[2]) * sizeof(Vec3);
    if (counts[0] % 3 || counts[1] + indexBytes > data.size() || counts[3] + vertexBytes > data.size())
        return false;

    collision.indices.resize(counts[0]);
    collision.vertices.resize(counts[2]);
    if (indexBytes)
        memcpy(collision.indices.data(), data.data() + counts[1], size_t(indexBytes));
    if (vertexBytes)
        memcpy(collision.vertices.data(), data.data() + counts[3], size_t(vertexBytes));

    return std::all_of(collision.indices.begin(), collision.indices.end(),
        [&](uint16_t index) { return index < collision.vertices.size(); });
}

static Bytes MakeNewModel(Collision const& collision)
{
    static size_t const NEW_HEADER = 0x130, NEW_BOXES = 0xA0;
    uint32_t const version = 264;
    uint32_t const vertexOffset = NEW_HEADER;
    uint32_t const indexOffset = uint32_t(vertexOffset + collision.vertices.size() * sizeof(Vec3));
    uint32_t const arrays[4] = { uint32_t(collision.indices.size()), indexOffset, uint32_t(collision.vertices.size()), vertexOffset };

    Bytes data(NEW_HEADER);
    memcpy(&data[0], "MD20", 4);
    memcpy(&data[4], &version, sizeof(version));
    memcpy(&data[NEW_BOXES], collision.boxes, sizeof(collision.boxes));
    memcpy(&data[NEW_BOXES + sizeof(collision.boxes)], arrays, sizeof(arrays));
    for (Vec3 const& vertex : collision.vertices)
        Append(data, vertex);
    for (uint16_t index : collision.indices)
        Append(data, index);
    return data;
}

// ---- The collision of a game object's M2 as a WMO

static void AddChunk(Bytes& file, char const* token, Bytes const& data)
{
    for (int i = 3; i >= 0; --i)
        file.push_back(uint8_t(token[i]));
    Append(file, uint32_t(data.size()));
    file.insert(file.end(), data.begin(), data.end());
}

static void MakeMapObject(Collision const& collision, Bytes& root, Bytes& group)
{
    static uint8_t const COLLIDABLE = 0x08;
    Vec3 low = collision.vertices[0], high = low;
    for (Vec3 const& v : collision.vertices)
    {
        low = { std::min(low.x, v.x), std::min(low.y, v.y), std::min(low.z, v.z) };
        high = { std::max(high.x, v.x), std::max(high.y, v.y), std::max(high.z, v.z) };
    }

    Bytes version, header(64), info, contents(68), faces, indices, vertices;
    uint32_t const groups = 1;
    Append(version, uint32_t(17));
    memcpy(&header[4], &groups, sizeof(groups));
    Append(info, uint32_t(0));
    Append(info, low);
    Append(info, high);
    Append(info, uint32_t(0xFFFFFFFF));                     // without a name
    AddChunk(root, "MVER", version);
    AddChunk(root, "MOHD", header);
    AddChunk(root, "MOGI", info);

    for (size_t i = 0; i < collision.indices.size(); i += 3)
    {
        faces.push_back(COLLIDABLE);
        faces.push_back(0xFF);                              // without a material
    }
    for (uint16_t index : collision.indices)
        Append(indices, index);
    for (Vec3 const& vertex : collision.vertices)
        Append(vertices, vertex);
    memcpy(&contents[12], &low, sizeof(low));
    memcpy(&contents[24], &high, sizeof(high));
    AddChunk(contents, "MOPY", faces);
    AddChunk(contents, "MOVI", indices);
    AddChunk(contents, "MOVT", vertices);
    AddChunk(group, "MVER", version);
    AddChunk(group, "MOGP", contents);
}

// Writes the first column and a text column of a table.
static bool WriteTable(Client const& client, char const* name, size_t column, std::string const& output, std::map<uint32_t, std::string>& rows)
{
    Bytes data;
    uint32_t header[5];                                     // WDBC, rows, columns, size of a row, size of the texts
    if (!client.ReadFile(name, data) || !Read(data, 0, header) || memcmp(data.data(), "WDBC", 4))
        return false;

    size_t const texts = sizeof(header) + size_t(header[1]) * header[3];
    if (texts > data.size() || column * 4 + 4 > header[3])
        return false;
    data.push_back(0);

    std::ofstream file(output);
    for (size_t i = 0; i < header[1]; ++i)
    {
        uint32_t id = 0, text = 0;
        Read(data, sizeof(header) + i * header[3], id);
        Read(data, sizeof(header) + i * header[3] + column * 4, text);
        if (texts + text >= data.size() || !data[texts + text])
            continue;
        rows[id] = reinterpret_cast<char const*>(&data[texts + text]);
        file << id << '\t' << rows[id] << '\n';
    }
    return bool(file.flush());
}

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        printf("PathingPrepare <client's Data directory> <output directory>\n");
        return 2;
    }

    std::string const input = argv[1], output = argv[2];
    Disk::MakeDirectory(output);
    Client client(input);
    std::map<uint32_t, std::string> maps, displays;

    if (!WriteTable(client, "DBFilesClient\\Map.dbc", 1, Disk::Join(output, "maps.txt"), maps) ||
        !WriteTable(client, "DBFilesClient\\GameObjectDisplayInfo.dbc", 1, Disk::Join(output, "gameobjects.txt"), displays))
    {
        fprintf(stderr, "Could not read the tables of the client in %s\n", argv[1]);
        return 1;
    }

    printf("Reading the list of files...\n");
    fflush(stdout);
    std::set<std::string> names;
    for (size_t i = 0; i < client.Count(); ++i)
    {
        Bytes list;
        if (!client.ReadFrom(i, "(listfile)", list))
            continue;
        std::string name;
        list.push_back('\n');
        for (uint8_t c : list)
        {
            if (c != '\r' && c != '\n')
            {
                name += char(c);
                continue;
            }
            name = ToLower(name);
            if (name.find("..") == std::string::npos && (EndsWith(name, ".wdt") || EndsWith(name, ".adt") || EndsWith(name, ".wmo") || EndsWith(name, ".m2")))
                names.insert(name);
            name.clear();
        }
    }

    std::vector<std::string> const files(names.begin(), names.end());
    std::atomic<size_t> next(0), failed(0), unwritten(0);
    std::mutex report;
    std::vector<std::thread> threads;

    // Reading is bound by the disk: more threads do not help.
    for (unsigned i = 0; i < std::min(8u, std::max(1u, std::thread::hardware_concurrency())); ++i)
    {
        threads.emplace_back([&]()
        {
            Client own(input);
            for (size_t index = next++; index < files.size(); index = next++)
            {
                // Not every file: there are about 18,000.
                size_t const percent = index * 100 / files.size();
                if (!index || percent != (index - 1) * 100 / files.size())
                {
                    std::lock_guard<std::mutex> guard(report);
                    printf("Unpacking %zu%%: %s\n", percent, files[index].c_str());
                    fflush(stdout);
                }
                Bytes data;
                Collision collision;
                char const* error = nullptr;

                if (!own.ReadFile(files[index], data))
                    error = "could not be read";
                else if (EndsWith(files[index], ".m2"))
                {
                    if (ReadCollision(data, collision))
                        data = MakeNewModel(collision);
                    else
                        error = "is no M2 of 1.12, or a broken one";
                }
                else if (EndsWith(files[index], ".wmo"))
                    MendEnd(data);

                if (!error && !Save(OutputPath(output, files[index]), data))
                {
                    error = "could not be written";
                    ++unwritten;
                }

                if (error)
                {
                    std::lock_guard<std::mutex> guard(report);
                    fprintf(stderr, "%s %s\n", files[index].c_str(), error);
                    ++failed;
                }
            }
        });
    }
    for (std::thread& thread : threads)
        thread.join();

    for (auto const& display : displays)
    {
        std::string const name = ToLower(display.second);
        size_t const dot = name.rfind('.');
        Bytes data, root, group;
        Collision collision;
        if (dot == std::string::npos || EndsWith(name, ".wmo") || !client.ReadFile(name.substr(0, dot) + ".m2", data) ||
            !ReadCollision(data, collision) || collision.indices.empty())
            continue;
        MakeMapObject(collision, root, group);
        char file[32];
        snprintf(file, sizeof(file), "go%04u", display.first);
        std::string const place = Disk::Join(Disk::Join(output, "gameobjects"), file);
        if (!Save(place + ".wmo", root) || !Save(place + "_000.wmo", group))
        {
            fprintf(stderr, "%s could not be written\n", file);
            ++unwritten;
        }
    }

    printf("%zu files, %zu failed\n", files.size(), failed.load());
    return unwritten ? 1 : 0;
}
