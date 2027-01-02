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

#ifndef MANGOS_MOTION_H
#define MANGOS_MOTION_H

// How units move between two messages of a client: falling, jumping, turning, and the speed that applies.
// Nothing here knows of the server, a map or the protocol, so that tools and tests can use it alone.
// Distances are in yards, times in seconds, angles in radians. Angles grow to the left.
namespace Motion
{
    struct Place
    {
        float x, y, z;
        float facing;
    };

    // What the controls ask for. Opposite keys at once cancel out.
    struct Steering
    {
        int ahead = 0;                                      // 1 forward, -1 backward
        int left = 0;                                       // 1 to the left, -1 to the right
        int turn = 0;                                       // 1 to the left, -1 to the right
        bool isSwimming = false;
        bool isWalking = false;

        bool IsGoing() const { return ahead || left; }
    };

    // In the order of the speeds in the protocol
    enum class Gait
    {
        Walk,
        Run,
        RunBack,
        Swim,
        SwimBack,
    };

    Gait PickGait(Steering const& steering);

    // How far down something is after some time. startSpeed is downwards, negative for a jump.
    float FallDistance(float seconds, bool isSlow = false, float startSpeed = 0.0f);
    // The speed downwards after some time
    float FallSpeed(float seconds, bool isSlow = false, float startSpeed = 0.0f);
    // How long a fall from rest over this distance takes, 0 when it does not go down
    float FallTime(float distance, bool isSlow = false);

    // A jump or knockback. The direction stays what it was at the start, whatever the controls say.
    struct Leap
    {
        Place start;
        float directionX, directionY;
        float speed;                                        // over the ground
        float rise;                                         // speed upwards at the start
        bool isSlow;
    };

    Place InLeap(Leap const& leap, float seconds);

    // Where a unit is when it keeps to the same controls. Pitch, upwards, counts only for swimmers. The ground and
    // obstacles are left to the caller.
    Place AfterSteering(Place const& start, Steering const& steering, float pitch, float speed, float turnSpeed, float seconds);
}

#endif
