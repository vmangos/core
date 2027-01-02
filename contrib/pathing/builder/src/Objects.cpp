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

#include "Objects.h"
#include "Limits.h"

#include <unordered_map>

using namespace Pathing;

Object::Object(Building const* source, Placement const& where, Box const& extents, uint32_t number)
    : place(where), id(number), drawn(extents), building(source)
{
    for (Room const& room : building->rooms)
        for (uint16_t triangle : room.solid)
            for (int i = 0; i < 3; ++i)
                solid.Add(place.ToWorld<X, X>(room.Corner(triangle, i)));
}

Object::Object(Doodad const* source, Placement const& where, uint32_t number)
    : place(where), id(number), drawn(where.ToWorld(source->drawn)), doodad(source)
{
    for (Triangle const& triangle : doodad->triangles)
        for (uint16_t corner : triangle.corners)
            solid.Add(place.ToWorld<Z, X>(doodad->points[corner]));
}

// Whether a line, from end to end, meets a triangle
static bool IsStopped(Vec3 const& from, Vec3 const& way, Vec3 const& a, Vec3 const& b, Vec3 const& c, float slack)
{
    float t;
    return MeetsTriangle(from, way, a, b, c, slack, t) && t >= 0.0f && t <= 1.0f;
}

static bool IsStoppedIn(Room const& room, Vec3 const& from, Vec3 const& to, float slack, std::vector<uint16_t>& found)
{
    Vec3 const way = to - from;
    room.Query(from, to, found);
    return std::any_of(found.begin(), found.end(), [&](uint16_t triangle)
    {
        return IsStopped(from, way, room.Corner(triangle, 0), room.Corner(triangle, 1), room.Corner(triangle, 2), slack);
    });
}

static bool IsHidden(Object const& object, Vec3 const& from, Vec3 const& to, std::vector<uint16_t>& rooms, std::vector<uint16_t>& found)
{
    Vec3 const start = object.place.ToModelForView(from);
    Vec3 const end = object.place.ToModelForView(to);
    if (object.building)
    {
        object.building->roomMap.Find(start, end, rooms);
        return std::any_of(rooms.begin(), rooms.end(), [&](uint16_t room)
        {
            return IsStoppedIn(object.building->rooms[room], start, end, Limits::SLACK_WMO, found);
        });
    }

    // Some doodads are solid where nothing is drawn. There they do not count; the height is not looked at.
    if (!object.drawn.Column().IsMetBy(from, to))
        return false;
    std::vector<Vec3> const& points = object.doodad->points;
    return std::any_of(object.doodad->triangles.begin(), object.doodad->triangles.end(), [&](Triangle const& triangle)
    {
        Vec3 const& a = points[triangle.corners[0]];
        Vec3 const& b = points[triangle.corners[1]];
        Vec3 const& c = points[triangle.corners[2]];
        return IsStopped(start, end - start, a, b, c, Limits::SLACK_DOODAD)
            && std::min({ Distance(a, b), Distance(b, c), Distance(c, a) }) >= Limits::SHORTEST_EDGE;
    });
}

Sight Pathing::SightInside(Building const& building)
{
    std::vector<Box> bounds;
    for (Room const& room : building.rooms)
        bounds.push_back(room.points.empty() ? Box() : BoxAround(room.points).Grown(0.25f));
    RoomMap map;
    map.Draw(bounds);
    std::vector<uint16_t> rooms, found;
    return [&building, map, rooms, found](Vec3 const& from, Vec3 const& to) mutable
    {
        map.Find(from, to, rooms);
        return std::any_of(rooms.begin(), rooms.end(), [&](uint16_t room)
        {
            return IsStoppedIn(building.rooms[room], from, to, Limits::SLACK_NONE, found);
        });
    };
}

namespace
{
    // Finds objects by their west-east range. They are sorted into drawers by width, so that in each one only those have to
    // be looked at that begin at most that width before the line.
    class Drawers
    {
        public:
            explicit Drawers(std::vector<Object const*> const& objects)
            {
                std::unordered_multimap<uint32_t, Object const*> known;
                for (Object const* object : objects)
                {
                    auto const same = known.equal_range(object->id);
                    bool const isRepeated = std::any_of(same.first, same.second, [=](std::pair<uint32_t const, Object const*> const& entry)
                    {
                        return entry.second->building == object->building && entry.second->doodad == object->doodad && entry.second->place == object->place;
                    });
                    if (isRepeated || object->solid.IsEmpty())
                        continue;
                    known.emplace(object->id, object);
                    size_t drawer = 0;
                    while (drawer + 1 < COUNT && object->solid.Size().y > WidthOf(drawer))
                        ++drawer;
                    m_drawers[drawer].push_back(object);
                }
                for (std::vector<Object const*>& drawer : m_drawers)
                    std::sort(drawer.begin(), drawer.end(), [](Object const* a, Object const* b) { return a->solid.low.y < b->solid.low.y; });
            }

            bool IsHidden(Vec3 const& from, Vec3 const& to)
            {
                Box line;
                line.Add(from);
                line.Add(to);
                line = line.Grown(1.0f);                    // more would find hits far beside huge triangles
                for (size_t i = 0; i < COUNT; ++i)
                {
                    std::vector<Object const*> const& drawer = m_drawers[i];
                    auto it = i + 1 == COUNT ? drawer.begin() : std::lower_bound(drawer.begin(), drawer.end(), line.low.y - WidthOf(i),
                        [](Object const* object, float west) { return object->solid.low.y < west; });
                    for (; it != drawer.end() && (*it)->solid.low.y <= line.high.y; ++it)
                        if ((*it)->solid.Overlaps(line) && ::IsHidden(**it, from, to, m_rooms, m_found))
                            return true;
                }
                return false;
            }

        private:
            static size_t const COUNT = 8;                  // up to 2, 4, 8 ... 128 yards, and all the others
            std::vector<Object const*> m_drawers[COUNT];
            std::vector<uint16_t> m_rooms, m_found;

            static float WidthOf(size_t drawer) { return float(2 << drawer); }
    };
}

Sight Pathing::SightAmong(std::vector<Object const*> const& objects)
{
    Drawers drawers(objects);
    return [drawers](Vec3 const& from, Vec3 const& to) mutable { return drawers.IsHidden(from, to); };
}
