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


#include "FloorIndex.h"

using namespace Pathing;

FloorIndex::Range::Range(Box const& box)
{
    for (int axis = X; axis <= Z; ++axis)
    {
        low[axis] = int(box.low[axis]);
        high[axis] = int(box.high[axis]);
    }
}

FloorIndex::FloorIndex(Use use, Box const& area) : m_use(use), m_area(area), m_halves(1), m_counts(1), m_lists(1)
{
}

// Everything is entered, and looked for, with a yard to spare.
FloorIndex::Range FloorIndex::Around(Box const& box)
{
    return Range(box.Grown(1.0f));
}

bool FloorIndex::IsUndivided(Place const& place, int longest) const
{
    return m_use == Use::Model ? longest <= 2 : longest <= 0 || place.depth == 8;
}

// Whether a range reaches into a place. What lies beyond the area counts for the places at its border.
bool FloorIndex::IsIn(Range const& range, Range const& space) const
{
    for (int axis = X; axis <= Z; ++axis)
        if ((range.high[axis] < space.low[axis] && space.low[axis] > m_area.low[axis]) || (range.low[axis] > space.high[axis] && space.high[axis] < m_area.high[axis]))
            return false;
    return true;
}

// Calls use(ids) for each undivided place that a range reaches into, until that returns false. Nothing in a place is looked
// at if canEnter(place) says so.
template <class Enter, class Use_>
void FloorIndex::ForPlaces(Range const& range, bool canAdd, Enter canEnter, Use_ use)
{
    m_ahead.assign(1, Place{ 0, 0, m_area });
    while (!m_ahead.empty())
    {
        Place const place = m_ahead.back();
        m_ahead.pop_back();
        if (!canEnter(place))
            continue;
        int const sides[3] = { place.space.high[X] - place.space.low[X], place.space.high[Y] - place.space.low[Y], place.space.high[Z] - place.space.low[Z] };
        int const longest = std::max({ sides[X], sides[Y], sides[Z] });
        if (IsUndivided(place, longest))
        {
            if (!m_halves[place.number][0] && canAdd)
            {
                m_halves[place.number][0] = uint32_t(m_lists.size());
                m_lists.emplace_back();
            }
            if (!use(m_lists[m_halves[place.number][0]]))
                return;
            continue;
        }

        // Of equal sides, y goes before z and z before x.
        int const axis = sides[Y] == longest ? Y : sides[Z] == longest ? Z : X;
        int const middle = (place.space.low[axis] + place.space.high[axis]) >> 1;   // rounds down, also below 0
        // The low half is put on top.
        for (int half = 1; half >= 0; --half)
        {
            if (half ? range.high[axis] <= middle : range.low[axis] > middle)
                continue;
            uint32_t number = m_halves[place.number][half];
            if (!number)
            {
                if (!canAdd)
                    continue;
                number = m_halves[place.number][half] = uint32_t(m_halves.size());
                m_halves.push_back({});
                m_counts.push_back(0);
            }
            m_ahead.push_back({ number, place.depth + 1, place.space });
            if (half)
                m_ahead.back().space.low[axis] = middle + 1;
            else
                m_ahead.back().space.high[axis] = middle;
        }
    }
}

void FloorIndex::List(uint32_t id)
{
    ForPlaces(m_entries[id].range, true, [=](Place const& place) { return ++m_counts[place.number] > 0; }, [=](std::vector<uint32_t>& ids)
    {
        ids.insert(ids.empty() || ids.back() < id ? ids.end() : std::upper_bound(ids.begin(), ids.end(), id), id);
        return true;
    });
}

void FloorIndex::Unlist(uint32_t id)
{
    ForPlaces(m_entries[id].range, false, [=](Place const& place) { return m_counts[place.number]-- > 0; }, [=](std::vector<uint32_t>& ids)
    {
        ids.erase(std::lower_bound(ids.begin(), ids.end(), id));
        return true;
    });
}

uint32_t FloorIndex::Insert(Floor* floor, Box const& box)
{
    uint32_t const id = NextId();
    m_entries.push_back({ floor, Around(box), box, false });
    List(id);
    return id;
}

void FloorIndex::Erase(uint32_t id)
{
    Unlist(id);
    m_entries[id].floor = nullptr;
}

void FloorIndex::EraseFrom(uint32_t id)
{
    for (; id < m_entries.size(); ++id)
        Erase(id);
}

void FloorIndex::Update(uint32_t id, Box const& box)
{
    Unlist(id);
    m_entries[id].range = Around(box);
    m_entries[id].box = box;
    List(id);
}

bool FloorIndex::Search(Box const& box, std::vector<Hit>& hits)
{
    hits.clear();
    ForPlaces(Around(box), false, [=](Place const& place) { return m_counts[place.number] > 0; }, [&](std::vector<uint32_t> const& ids)
    {
        for (uint32_t id : ids)
        {
            Entry& entry = m_entries[id];
            if (entry.isListed)
                continue;
            if (hits.size() == MOST_HITS)
            {
                m_wasOverrun = true;
                return false;
            }
            entry.isListed = true;
            hits.push_back({ id, entry.floor });
        }
        return true;
    });
    for (Hit const& hit : hits)
        m_entries[hit.id].isListed = false;
    return hits.size() < MOST_HITS;
}

bool FloorIndex::IsCrowded(Box const& box)
{
    // By the largest places that do not hold too many themselves. A floor in two of them counts twice.
    size_t count = 0;
    ForPlaces(Around(box), false, [&](Place const& place)
    {
        if (m_counts[place.number] >= MOST_HITS)
            return true;
        count += m_counts[place.number];
        return false;
    }, [&](std::vector<uint32_t> const& ids)
    {
        count += ids.size();
        return true;
    });
    return count >= MOST_HITS;
}

void FloorIndex::FindTouching(Box const& box, std::vector<Hit>& hits)
{
    hits.clear();
    // Without the spare yard: what touches has a point in common with the box, and that lies in a place of both.
    ForPlaces(Range(box), false, [=](Place const& place) { return m_counts[place.number] > 0; }, [&](std::vector<uint32_t> const& ids)
    {
        for (uint32_t id : ids)
        {
            Entry& entry = m_entries[id];
            if (entry.isListed || !entry.box.Overlaps(box))
                continue;
            entry.isListed = true;
            hits.push_back({ id, entry.floor });
        }
        return true;
    });
    for (Hit const& hit : hits)
        m_entries[hit.id].isListed = false;
}

void FloorIndex::Arrange(Box const& box, std::vector<Hit>& hits)
{
    if (hits.empty())
        return;
    std::sort(hits.begin(), hits.end(), [](Hit const& a, Hit const& b) { return a.id < b.id; });
    hits.erase(std::unique(hits.begin(), hits.end(), [](Hit const& a, Hit const& b) { return a.id == b.id; }), hits.end());

    // The same way as for a search, but only to where one of them is that was not met before
    std::vector<Hit> arranged;
    ForPlaces(Around(box), false, [&](Place const& place)
    {
        return std::any_of(hits.begin(), hits.end(), [&](Hit const& hit) { return !m_entries[hit.id].isListed && IsIn(m_entries[hit.id].range, place.space); });
    }, [&](std::vector<uint32_t> const& ids)
    {
        for (Hit const& hit : hits)
            if (!m_entries[hit.id].isListed && std::binary_search(ids.begin(), ids.end(), hit.id))
            {
                m_entries[hit.id].isListed = true;
                arranged.push_back(hit);
            }
        return arranged.size() < hits.size();
    });
    for (Hit const& hit : arranged)
        m_entries[hit.id].isListed = false;
    hits.swap(arranged);
}
