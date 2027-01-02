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

#include "Motion.h"

#include <algorithm>
#include <cmath>

namespace Motion
{
    namespace
    {
        double const GRAVITY = 19.29110527038574;
        double const TOP_FALL_SPEED = 60.148003;
        double const TOP_SLOW_FALL_SPEED = 7.0;

        // A player who also walks or swims turns slower than one who stands
        float const TURN_SHARE_WHEN_GOING = 0.75f;

        double TopSpeed(bool isSlow)
        {
            return isSlow ? TOP_SLOW_FALL_SPEED : TOP_FALL_SPEED;
        }
    }

    Gait PickGait(Steering const& steering)
    {
        bool const isBacking = steering.ahead < 0;
        if (steering.isSwimming)
            return isBacking ? Gait::SwimBack : Gait::Swim;
        if (steering.isWalking)
            return Gait::Walk;
        return isBacking ? Gait::RunBack : Gait::Run;
    }

    float FallDistance(float seconds, bool isSlow, float startSpeed)
    {
        double const top = TopSpeed(isSlow);
        double const initial = std::min<double>(startSpeed, top);
        double const speedingUp = std::min<double>(seconds, (top - initial) / GRAVITY);
        return float(speedingUp * (initial + speedingUp * GRAVITY / 2) + (seconds - speedingUp) * top);
    }

    float FallSpeed(float seconds, bool isSlow, float startSpeed)
    {
        return float(std::min(startSpeed + seconds * GRAVITY, TopSpeed(isSlow)));
    }

    float FallTime(float distance, bool isSlow)
    {
        if (distance <= 0.0f)
            return 0.0f;

        double const top = TopSpeed(isSlow);
        double const distanceToTop = top * top / (2 * GRAVITY);
        if (distance < distanceToTop)
            return float(std::sqrt(2 * distance / GRAVITY));
        return float(top / GRAVITY + (distance - distanceToTop) / top);
    }

    Place InLeap(Leap const& leap, float seconds)
    {
        Place place = leap.start;
        place.x += leap.directionX * leap.speed * seconds;
        place.y += leap.directionY * leap.speed * seconds;
        place.z -= FallDistance(seconds, leap.isSlow, -leap.rise);
        return place;
    }

    Place AfterSteering(Place const& start, Steering const& steering, float pitch, float speed, float turnSpeed, float seconds)
    {
        Place place = start;
        if (!steering.IsGoing())
        {
            place.facing += steering.turn * turnSpeed * seconds;
            return place;
        }

        // The way at the start, of length 1. Who goes backward while looking up gets down, and sideways is always level.
        float const tilt = steering.isSwimming ? pitch : 0.0f;
        float const share = steering.ahead && steering.left ? std::sqrt(0.5f) : 1.0f;
        float const ahead = steering.ahead * share * std::cos(tilt);
        float const left = steering.left * share;
        float const headX = ahead * std::cos(start.facing) - left * std::sin(start.facing);
        float const headY = ahead * std::sin(start.facing) + left * std::cos(start.facing);

        float const distance = speed * seconds;
        float const angle = steering.turn * TURN_SHARE_WHEN_GOING * turnSpeed * seconds;
        // On an arc: how much of its length leads along the way at the start, and how much to the left of it
        float along = 1.0f;
        float aside = 0.0f;
        if (std::fabs(angle) > 0.0001f)
        {
            along = std::sin(angle) / angle;
            aside = (1.0f - std::cos(angle)) / angle;
        }

        place.x += distance * (along * headX - aside * headY);
        place.y += distance * (along * headY + aside * headX);
        place.z += distance * steering.ahead * share * std::sin(tilt);
        place.facing += angle;
        return place;
    }
}
