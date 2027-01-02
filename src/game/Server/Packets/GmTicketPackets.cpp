#include "GmTicketPackets.h"

#include "GMTicketMgr.h"

void WorldPackets::GmTicket::GmTicketCreate::ReadFromWorldPacket(WorldPacket& recv_data)
{
    uint8 type;
    recv_data >> type;
    ticketType = static_cast<TicketType>(type);

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_4_2
    recv_data >> mapId;
#endif
    recv_data >> x;
    recv_data >> y;
    recv_data >> z;
    recv_data >> ticketText;
    recv_data >> reservedForFutureUse;
}

void WorldPackets::GmTicket::GmTicketUpdateText::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> type;
    recv_data >> ticketText;
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
void WorldPackets::GmTicket::GMSurveySubmit::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> mainSurvey;

    for (uint8 i = 0; i < 10; i++)
    {
        SubSurvey sub;
        recv_data >> sub.subSurveyId;
        if (!sub.subSurveyId)
            break;

        recv_data >> sub.rank;
        recv_data >> sub.comment;
        subSurveys.push_back(std::move(sub));
    }

    recv_data >> comment;
}
#endif

size_t WorldPackets::GmTicket::GmTicketUpdateTextResponse::EstimateFinalSize() const
{
    return sizeof(response);
}

void WorldPackets::GmTicket::GmTicketUpdateTextResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << response;
}

size_t WorldPackets::GmTicket::GmTicketDeleteTicketResponse::EstimateFinalSize() const
{
    return sizeof(response);
}

void WorldPackets::GmTicket::GmTicketDeleteTicketResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << response;
}

size_t WorldPackets::GmTicket::GmTicketCreateResponse::EstimateFinalSize() const
{
    return sizeof(response);
}

void WorldPackets::GmTicket::GmTicketCreateResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << response;
}

size_t WorldPackets::GmTicket::GmTicketSystemStatus::EstimateFinalSize() const
{
    return sizeof(status);
}

void WorldPackets::GmTicket::GmTicketSystemStatus::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << status;
}

size_t WorldPackets::GmTicket::GmTicketGetTicket::EstimateFinalSize() const
{
    if (status != GMTICKET_STATUS_HASTEXT)
        return sizeof(status);

    return sizeof(status) +
           message.size() + sizeof(char) + /*null terminator*/
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
           sizeof(lastModifiedAge) +
           sizeof(oldestTicketAge) +
           sizeof(estimatedWaitTime) +
           sizeof(escalationStatus) +
           sizeof(openedByGMStatus) +
#endif
           sizeof(ticketType);
}

void WorldPackets::GmTicket::GmTicketGetTicket::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << status;
    if (status == GMTICKET_STATUS_HASTEXT)
    {
        buffer << message;
        buffer << ticketType;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
        buffer << lastModifiedAge;
        buffer << oldestTicketAge;
        buffer << estimatedWaitTime;
        buffer << escalationStatus;
        buffer << openedByGMStatus;
#endif
    }
}

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_10_2
size_t WorldPackets::GmTicket::GmTicketStatusUpdate::EstimateFinalSize() const
{
    return sizeof(status);
}

void WorldPackets::GmTicket::GmTicketStatusUpdate::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << status;
}
#endif
