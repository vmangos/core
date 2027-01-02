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

// The numbers that more than one part needs, in yards. The others are where they are used. Any change would show in the
// files.
#ifndef PATHING_LIMITS_H
#define PATHING_LIMITS_H

namespace Pathing
{
namespace Limits
{
    // When are two points one, and when is a point on a plane?
    constexpr float WELD_DISTANCE = 0.01f;
    constexpr float CLIP_THICKNESS = 0.01f;

    // What is smaller is dropped
    constexpr float SMALLEST_AREA = 0.01f;
    constexpr float SHORTEST_EDGE = 0.1f;

    // The z that the normal of a floor has at least: the cosine of the steepest slope
    constexpr float STEEPEST_SUBMERGED = 0.25f;             // no file shows the exact one
    constexpr float STEEPEST_WMO_RELEASE = 0.642788f;       // 50 degrees, inside buildings
    constexpr float STEEPEST = 0.601815f;                   // 53 degrees

    // A unit: how tall it is, and the depth from which on it swims
    constexpr float WADING_DEPTH = 1.5f;
    constexpr float HEADROOM = 2.0f;

    // How far beside a triangle a line may pass and still hit it, as a share of the triangle
    constexpr float SLACK_NONE = 1e-9f;
    constexpr float SLACK_DOODAD = 1e-6f;
    constexpr float SLACK_WMO = 0.01f;
}
}

#endif
