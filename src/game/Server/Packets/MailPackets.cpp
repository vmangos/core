#include "MailPackets.h"
#include "Mail/Mail.h"

void WorldPackets::Mail::SendMail::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> mailboxGuid;
    recv_data >> receiverName;
    recv_data >> subject;
    recv_data >> body;
    recv_data >> stationeryId;
    recv_data >> packageId;
    recv_data >> itemGuid;
    recv_data >> money;
    recv_data >> COD;

#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    recv_data.read_skip<uint64>(); // const 0
    recv_data.read_skip<uint8>(); // const 0
#endif

}


void WorldPackets::Mail::MailReturnToSender::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> mailboxGuid;
    recv_data >> mailId;
}

void WorldPackets::Mail::MailMarkAsRead::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> mailboxGuid;
    recv_data >> mailId;
}

void WorldPackets::Mail::MailTakeItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> mailboxGuid;
    recv_data >> mailId;
}

void WorldPackets::Mail::MailTakeMoney::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> mailboxGuid;
    recv_data >> mailId;
}

void WorldPackets::Mail::GetMailList::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> mailboxGuid;
}

void WorldPackets::Mail::MailDelete::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> mailboxGuid;
    recv_data >> mailId;
}

void WorldPackets::Mail::MailCreateTextItem::ReadFromWorldPacket(WorldPacket& recv_data)
{
    recv_data >> mailboxGuid;
    recv_data >> mailId;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
    recv_data >> mailTemplateId;
#endif
}

// --- Server Packets ---

size_t WorldPackets::Mail::ReceivedMail::EstimateFinalSize() const
{
    return sizeof(notifyDelay);
}

void WorldPackets::Mail::ReceivedMail::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << notifyDelay;
}

size_t WorldPackets::Mail::ItemTextQueryResponse::EstimateFinalSize() const
{
    return sizeof(itemTextId) +
           text.size() + sizeof(char) /*null terminator*/;
}

void WorldPackets::Mail::ItemTextQueryResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << itemTextId;
    buffer << text;
}

size_t WorldPackets::Mail::QueryNextMailTimeResponse::EstimateFinalSize() const
{
    return sizeof(nextMailTime);
}

void WorldPackets::Mail::QueryNextMailTimeResponse::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << nextMailTime;
}

size_t WorldPackets::Mail::SendMailResult::EstimateFinalSize() const
{
    size_t size = sizeof(mailId) +
                  sizeof(mailAction) +
                  sizeof(mailError);

    if (mailError == MAIL_ERR_EQUIP_ERROR)
        size += sizeof(equipError);
    else if (mailAction == MAIL_ITEM_TAKEN)
        size += sizeof(itemGuidLow) +
                sizeof(itemCount);

    return size;
}

void WorldPackets::Mail::SendMailResult::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << mailId;
    buffer << mailAction;
    buffer << mailError;
    if (mailError == MAIL_ERR_EQUIP_ERROR)
    {
        buffer << equipError;
    }
    else if (mailAction == MAIL_ITEM_TAKEN)
    {
        buffer << itemGuidLow;
        buffer << itemCount;
    }
}

size_t WorldPackets::Mail::MailListResult::EstimateFinalSize() const
{
    size_t size = sizeof(uint8); /*mails count*/

    for (auto const& mail : mails)
    {
        size += sizeof(mail.mailId) +
                sizeof(mail.messageType) +
                sizeof(mail.senderGuid) +
                mail.subject.size() + sizeof(char) + /*null terminator*/
                sizeof(mail.itemTextId) +
                sizeof(mail.packageId) +
                sizeof(mail.stationeryId) +
                sizeof(mail.itemId) +
                sizeof(mail.enchantmentId) +
                sizeof(mail.randomPropertyId) +
                sizeof(mail.suffixFactor) +
                sizeof(mail.stackCount) +
                sizeof(mail.spellCharges) +
                sizeof(mail.maxDurability) +
                sizeof(mail.durability) +
                sizeof(mail.money) +
                sizeof(mail.cashOnDelivery) +
                sizeof(mail.flags) +
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
                sizeof(mail.mailTemplateId) +
#endif
                sizeof(mail.daysLeft);
    }

    return size;
}

void WorldPackets::Mail::MailListResult::AppendBodyTo(ByteBuffer& buffer) const
{
    buffer << uint8(mails.size());
    for (auto const& mail : mails)
    {
        buffer << mail.mailId;
        buffer << mail.messageType;
        if (mail.messageType == MAIL_NORMAL)
            buffer << mail.senderGuid;
        else if (mail.messageType <= MAIL_GAMEOBJECT)
            buffer << mail.senderId;
        buffer << mail.subject;
        buffer << mail.itemTextId;
        buffer << mail.packageId;
        buffer << mail.stationeryId;
        buffer << mail.itemId;
        buffer << mail.enchantmentId;
        buffer << mail.randomPropertyId;
        buffer << mail.suffixFactor;
        buffer << mail.stackCount;
        buffer << mail.spellCharges;
        buffer << mail.maxDurability;
        buffer << mail.durability;
        buffer << mail.money;
        buffer << mail.cashOnDelivery;
        buffer << mail.flags;
        buffer << mail.daysLeft;
#if SUPPORTED_CLIENT_BUILD > CLIENT_BUILD_1_9_4
        buffer << mail.mailTemplateId;
#endif
    }
}
