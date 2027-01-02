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

// Files by the names that the client has for them, and what they are made of
#ifndef PATHING_FILES_H
#define PATHING_FILES_H

#include <cstdint>
#include <cstring>
#include <functional>
#include <mutex>
#include <string>
#include <vector>
#include "nonstd/optional.hpp"
#include "Geometry.h"

namespace Pathing
{
    typedef std::vector<uint8_t> Bytes;

    class Checksum                                          // CRC-32
    {
        public:
            void Add(void const* data, size_t size);
            void Add(Bytes const& bytes) { Add(bytes.data(), bytes.size()); }
            void Add(uint32_t value) { Add(&value, sizeof(value)); }
            uint32_t Get() const { return ~m_value; }

        private:
            uint32_t m_value = 0xFFFFFFFF;
    };

    // A piece of a file. Reading past its end gives zeros, Has() tells before.
    class View
    {
        public:
            View() = default;
            View(uint8_t const* data, size_t size) : m_begin(data), m_length(size) { }
            View(Bytes const& bytes) : View(bytes.data(), bytes.size()) { }

            size_t Size() const { return m_length; }
            bool Has(size_t offset, size_t size) const { return offset <= m_length && size <= m_length - offset; }
            View From(size_t offset) const { return offset <= m_length ? View(m_begin + offset, m_length - offset) : View(); }
            View First(size_t size) const { return View(m_begin, std::min(size, m_length)); }

            template <class T>
            T Get(size_t offset) const
            {
                T value = {};
                if (Has(offset, sizeof(T)))
                    memcpy(&value, m_begin + offset, sizeof(T));
                return value;
            }
            uint8_t U8(size_t offset) const { return Get<uint8_t>(offset); }
            uint16_t U16(size_t offset) const { return Get<uint16_t>(offset); }
            uint32_t U32(size_t offset) const { return Get<uint32_t>(offset); }
            float F32(size_t offset) const { return Get<float>(offset); }
            Vec3 Vector(size_t offset) const { return { F32(offset), F32(offset + 4), F32(offset + 8) }; }
            Box Bounds(size_t offset) const { return { Vector(offset), Vector(offset + 12) }; }

            // The text that starts there, nothing when it does not end
            std::string Text(size_t offset) const;

        private:
            uint8_t const* m_begin = nullptr;
            size_t m_length = 0;
    };

    // Calls use(name, contents) for the chunks of a file, with the names as they are meant to be read: "MVER". False when
    // the file ends inside one
    bool ForChunks(View file, std::function<void(std::string const& name, View contents)> const& use);

    // Writes numbers and chunks
    class Writer
    {
        public:
            Bytes const& GetBytes() const { return m_bytes; }

            void U8(uint32_t value) { Put(uint8_t(value)); }
            void U16(uint32_t value) { Put(uint16_t(value)); }
            void U32(uint32_t value) { Put(value); }
            void F32(float value) { Put(value); }
            void Vector(Vec3 const& v) { F32(v.x); F32(v.y); F32(v.z); }
            void Raw(Bytes const& bytes) { m_bytes.insert(m_bytes.end(), bytes.begin(), bytes.end()); }

            // A chunk of what write() writes
            template <class Write>
            void Chunk(char const (&name)[5], Write write)
            {
                for (int i = 3; i >= 0; --i)
                    U8(uint8_t(name[i]));
                size_t const start = m_bytes.size();
                U32(0);
                write();
                uint32_t const size = uint32_t(m_bytes.size() - start - sizeof(uint32_t));
                memcpy(&m_bytes[start], &size, sizeof(size));
            }

        private:
            Bytes m_bytes;

            template <class T>
            void Put(T value)
            {
                uint8_t const* bytes = reinterpret_cast<uint8_t const*>(&value);
                m_bytes.insert(m_bytes.end(), bytes, bytes + sizeof(T));
            }
    };

    // The directories that a run reads from and the one it writes to. Names are the client's: "World\Maps\Azeroth\...",
    // in any case.
    class FileStore
    {
        public:
            typedef std::function<void(bool isBad, std::string const& line)> Log;

            FileStore(std::vector<std::string> const& sources, std::string const& output, Log log);

            // From the first source that has it. Nothing without a file, or for an empty one
            nonstd::optional<Bytes> Read(std::string const& name) const;
            nonstd::optional<Bytes> ReadOutput(std::string const& name) const;
            // A reader never sees half a file.
            bool Write(std::string const& name, Bytes const& bytes);
            bool Append(std::string const& name, std::string const& line);
            void Remove(std::string const& name);

            // Threads may call these together.
            void Say(char const* format, ...) const;
            void Complain(char const* format, ...) const;

        private:
            std::vector<std::string> m_sources;
            std::string m_output;
            Log m_sink;
            mutable std::mutex m_logLock;
            std::mutex m_writeLock;
            uint32_t m_writes = 0;

            std::string MakePlace(std::string const& name);
    };

    std::string Lower(std::string text);
    // "a\b.wmo" and ".pd4" to "a\b.pd4"
    std::string WithExtension(std::string const& name, char const* extension);
}

#endif
