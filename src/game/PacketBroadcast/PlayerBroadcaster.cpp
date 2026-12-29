#include "PlayerBroadcaster.h"

#include "MovementBroadcaster.h"
#include "WorldPacket.h"
#include "WorldSocket.h"
#include "Player.h"
#include "World.h"

uint32 PlayerBroadcaster::num_bcaster_created = 0;
uint32 PlayerBroadcaster::num_bcaster_deleted = 0;

PlayerBroadcaster::PlayerBroadcaster(std::shared_ptr<WorldSocket> socket, ObjectGuid const& self, std::size_t max_queue)
    : MAX_QUEUE_SIZE(max_queue), m_socket(std::move(socket)), m_self(self), instanceId(0), lastUpdatePackets(0)
{
    m_queue.reserve(max_queue);
    ++num_bcaster_created;
}

void PlayerBroadcaster::ChangeSocket(std::shared_ptr<WorldSocket> const& new_socket)
{
    std::lock_guard<std::mutex> guard(m_socket_lock);
    m_socket = new_socket;
}

void PlayerBroadcaster::AddListener(Player const* player)
{
    ASSERT(player);
    if (player->GetObjectGuid() == m_self)
        return;

    std::lock_guard<std::mutex> guard(m_listeners_lock);
    m_listeners[player->GetObjectGuid()] = player->m_broadcaster;
}

void PlayerBroadcaster::RemoveListener(Player const* player)
{
    ASSERT(player);
    std::lock_guard<std::mutex> guard(m_listeners_lock);
    m_listeners.erase(player->GetObjectGuid());
}

void PlayerBroadcaster::ClearListeners()
{
    std::lock_guard<std::mutex> guard(m_listeners_lock);
    m_listeners.clear();
}

void PlayerBroadcaster::SendPacket(WorldPacket const& packet)
{
    // The world thread can swap m_socket out concurrently (logout/relogin);
    // copy it under the lock, send outside of it.
    std::shared_ptr<WorldSocket> socket;
    {
        std::lock_guard<std::mutex> guard(m_socket_lock);
        socket = m_socket;
    }
    if (socket)
        socket->SendPacket(packet);

}

void PlayerBroadcaster::ProcessQueue(uint32& num_packets)
{
    if (m_queue.empty())
        return;

    std::unique_lock<std::mutex> queueLock(m_queue_lock);
    std::lock_guard<std::mutex> listenersGuard(m_listeners_lock);
    auto queue = std::move(m_queue);
    queueLock.unlock();

    lastUpdatePackets = queue.size() * m_listeners.size();
    num_packets += lastUpdatePackets;

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_7_1
    if (queue.size() >= sWorld.getConfig(CONFIG_UINT32_COMPRESSION_BROADCASTER_COUNT))
    {
        MovementData movementPacketCompressor;

        auto SendCompressedPackets = [&]()
        {
            auto packet = std::make_unique<WorldPackets::Movement::CompressedMoves>();
            if (movementPacketCompressor.BuildPacket(*packet))
            {
                WorldPacket binaryPacket;
                packet->WritePacket(binaryPacket);

                for (auto it = m_listeners.begin(); it != m_listeners.end(); ++it)
                    it->second->SendPacket(binaryPacket);
            }
            else
                sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "Movement packet compression failed! Packets lost!");
            movementPacketCompressor.ClearBuffer();
        };
        
        for (auto& data : queue)
        {
            WorldPacket binaryPacket;
            data.packet->WritePacket(binaryPacket);

            // Send to self?
            if (data.sendToSelf && data.except != GetGUID())
                SendPacket(binaryPacket);

            if ((data.except.IsEmpty() || data.except == GetGUID()) &&
                movementPacketCompressor.CanAddPacket(binaryPacket))
                movementPacketCompressor.AddPacket(binaryPacket);
            else
            {
                if (movementPacketCompressor.HasData())
                    SendCompressedPackets();

                for (auto it = m_listeners.begin(); it != m_listeners.end(); ++it)
                {
                    if (it->first == data.except)
                        continue;

                    it->second->SendPacket(binaryPacket);
                }
            }
        }

        if (movementPacketCompressor.HasData())
            SendCompressedPackets();
    }
    else
#endif
    {
        for (auto& data : queue)
        {
            WorldPacket binaryPacket;
            data.packet->WritePacket(binaryPacket);

            // Send to self?
            if (data.sendToSelf && data.except != GetGUID())
                SendPacket(binaryPacket);

            for (auto it = m_listeners.begin(); it != m_listeners.end(); ++it)
            {
                if (it->first == data.except)
                    continue;

                it->second->SendPacket(binaryPacket);
            }
        }
    }
}

void PlayerBroadcaster::QueuePacket(std::unique_ptr<ServerPacket const> packet, bool self, ObjectGuid except)
{
    BroadcastData data;
    data.packet = std::move(packet);
    data.sendToSelf = self;
    data.except = except;

    std::lock_guard<std::mutex> guard(m_queue_lock);

    // We need to drop a packet here - if possible
    if (m_queue.size() >= MAX_QUEUE_SIZE)
    {
        if (CanSkipPacket(m_queue.back().packet->GetOpcode()) && CanSkipPacket(data.packet->GetOpcode()))
        {
            m_queue.back() = std::move(data);
            return;
        }
    }

    m_queue.emplace_back(std::move(data));
}

ObjectGuid PlayerBroadcaster::GetGUID() const
{
    return m_self;
}

void PlayerBroadcaster::FreeAtLogout()
{
    {
        std::lock_guard<std::mutex> socketGuard(m_socket_lock);
        m_socket = nullptr;
    }
    std::lock_guard<std::mutex> queueGuard(m_queue_lock);
    std::lock_guard<std::mutex> listenersGuard(m_listeners_lock);
    m_queue.clear();
    m_listeners.clear();
}

PlayerBroadcaster::~PlayerBroadcaster()
{
    m_socket = nullptr;
    ++num_bcaster_deleted;
}
