/*
 * Copyright (C) 2005-2013 MaNGOS <http://getmangos.com/>
 * Copyright (C) 2009-2013 MaNGOSZero <https:// github.com/mangos/zero>
 *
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

#ifndef MANGOSSERVER_PACKET_BUILDER_H
#define MANGOSSERVER_PACKET_BUILDER_H

class ByteBuffer;

namespace WorldPackets { namespace Movement { class MonsterMove; } }

namespace Movement
{
    class MoveSpline;
    class PacketBuilder
    {
        public:

            // index of the last point that fits into a packet starting with firstPoint, point 0 is the start of the path
            static int32 GetLastPointInPacket(MoveSpline const& mov, int32 firstPoint);
            // returns the index of the last added point, or -1 if the path is complete
            static int FillMonsterMove(MoveSpline const& mov, WorldPackets::Movement::MonsterMove& packet, int firstPoint = 1);
            static void WriteCreate(MoveSpline const& mov, ByteBuffer& data);
    };
}
#endif // MANGOSSERVER_PACKET_BUILDER_H
