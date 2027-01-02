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

// Limits how many threads work at the same time, of several maps that each have their own threads
#ifndef PATHING_SEATS_H
#define PATHING_SEATS_H

#include <condition_variable>
#include <mutex>

namespace Pathing
{
    class Seats
    {
        public:
            explicit Seats(unsigned count) : m_free(count) { }

            // One seat, for as long as this lives. Nobody may wait for another thread's work on it.
            class Taken
            {
                public:
                    explicit Taken(Seats& seats) : m_seats(seats)
                    {
                        std::unique_lock<std::mutex> lock(m_seats.m_mutex);
                        m_seats.m_change.wait(lock, [this] { return m_seats.m_free > 0; });
                        --m_seats.m_free;
                    }
                    ~Taken()
                    {
                        std::lock_guard<std::mutex> guard(m_seats.m_mutex);
                        ++m_seats.m_free;
                        m_seats.m_change.notify_one();
                    }
                    Taken(Taken const&) = delete;

                private:
                    Seats& m_seats;
            };

        private:
            std::mutex m_mutex;
            std::condition_variable m_change;
            unsigned m_free;
    };
}

#endif
