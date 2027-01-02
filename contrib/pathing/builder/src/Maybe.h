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

#ifndef PATHING_MAYBE_H
#define PATHING_MAYBE_H

#include <new>
#include <type_traits>
#include <utility>

namespace Pathing
{
    struct NothingType { };
    constexpr NothingType Nothing = {};

    // A value or nothing. C++14 has none of its own.
    template <class T>
    class Maybe
    {
        public:
            Maybe() { }
            Maybe(NothingType) { }
            Maybe(T const& value) { Make(value); }
            Maybe(T&& value) { Make(std::move(value)); }
            Maybe(Maybe const& from) { if (from) Make(*from); }
            Maybe(Maybe&& from) noexcept(std::is_nothrow_move_constructible<T>::value) { if (from) Make(std::move(*from)); }
            ~Maybe() { Clear(); }

            Maybe& operator=(Maybe const& from)
            {
                if (this != &from)
                {
                    Clear();
                    if (from)
                        Make(*from);
                }
                return *this;
            }

            Maybe& operator=(Maybe&& from) noexcept(std::is_nothrow_move_constructible<T>::value)
            {
                if (this != &from)
                {
                    Clear();
                    if (from)
                        Make(std::move(*from));
                }
                return *this;
            }

            // Makes a new value in place of any old one
            template <class... Args>
            void Make(Args&&... args)
            {
                Clear();
                new (&m_raw) T(std::forward<Args>(args)...);
                m_isThere = true;
            }

            void Clear()
            {
                if (m_isThere)
                    (**this).~T();
                m_isThere = false;
            }

            explicit operator bool() const { return m_isThere; }
            T& operator*() { return *reinterpret_cast<T*>(&m_raw); }
            T const& operator*() const { return *reinterpret_cast<T const*>(&m_raw); }
            T* operator->() { return &**this; }
            T const* operator->() const { return &**this; }

        private:
            typename std::aligned_storage<sizeof(T), alignof(T)>::type m_raw;
            bool m_isThere = false;
    };
}

#endif
