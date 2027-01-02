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

#include "Geometry.h"

using namespace Pathing;

Plane Plane::Through(Vec3 const& a, Vec3 const& b, Vec3 const& c)
{
    Plane plane;
    plane.normal = Cross(a, b, c);
    plane.normal = plane.normal * (1.0f / Length<X>(plane.normal));
    plane.offset = -Dot<Y>(plane.normal, a);
    return plane;
}

bool Box::IsMetBy(Vec3 const& from, Vec3 const& to) const
{
    // The line can only come in through one of the sides that its start is beyond, and of these it crosses the one it
    // comes in through last.
    float const tolerance = 0.00001f;
    Vec3 const way = to - from;
    int entry = -1;
    float entryTime = -1.0f;
    for (int i = X; i <= Z; ++i)
    {
        bool const isBelow = from[i] < low[i];
        if (!isBelow && from[i] <= high[i])
            continue;
        float const side = isBelow ? low[i] : high[i];
        if (isBelow ? to[i] < side : to[i] > side)
            return false;
        float const time = (side - from[i]) / way[i];
        if (entry < 0 || time > entryTime)
        {
            entry = i;
            entryTime = time;
        }
    }
    if (entry < 0)
        return true;                                        // it starts inside

    for (int i = X; i <= Z; ++i)
    {
        float const there = from[i] + entryTime * way[i];
        if (i != entry && (there < low[i] - tolerance || there > high[i] + tolerance))
            return false;
    }
    return true;
}

// Turns the axes round one of them
static void Turn(Vec3 (&axes)[3], int around, float degrees)
{
    // In double, then rounded: the float functions of the C libraries do not agree on the last bit.
    double const angle = degrees * 0.017453292f;
    float const cosine = float(std::cos(angle));
    float const sine = float(std::sin(angle));
    Vec3& first = axes[(around + 1) % 3];
    Vec3& second = axes[(around + 2) % 3];
    Vec3 const before = first;
    first = before * cosine + second * sine;
    second = second * cosine - before * sine;
}

Placement::Placement(Vec3 const& position, Vec3 const& rotation, float scale) : m_origin(position.z, position.x, position.y)
{
    Turn(m_axes, Z, rotation.y);
    Turn(m_axes, Y, rotation.x);
    Turn(m_axes, X, rotation.z);

    bool const isScaled = !(std::fabs(scale - 1.0f) < 8.0f * FLT_EPSILON);
    float const back = 1.0f / (scale * scale);
    for (int i = X; i <= Z; ++i)
    {
        m_axes[i] = m_axes[i] * scale;
        m_back[i] = isScaled ? m_axes[i] * back : m_axes[i];
        m_sightOrigin[i] = Dot<Y>(m_back[i], -m_origin);
        m_coverOrigin[i] = Dot<Z>(m_back[i], -m_origin);
    }
}

Box Placement::ToWorld(Box const& box) const
{
    // Each side of the model's box moves the two ends apart along every axis.
    Box placed = { m_origin, m_origin };
    for (int side = X; side <= Z; ++side)
    {
        Vec3 const atLow = m_axes[side] * box.low[side];
        Vec3 const atHigh = m_axes[side] * box.high[side];
        for (int i = X; i <= Z; ++i)
        {
            placed.low[i] += std::min(atLow[i], atHigh[i]);
            placed.high[i] += std::max(atLow[i], atHigh[i]);
        }
    }
    return placed;
}
