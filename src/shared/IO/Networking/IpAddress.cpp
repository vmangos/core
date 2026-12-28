#include "IpAddress.h"
#include "Errors.h"

#include <limits>
#include <sstream>

IO::Networking::IpAddress IO::Networking::IpAddress::FromIpv4Uint32(uint32_t ip)
{
    IpAddress result;
    result.m_address.type = Type::IPv4;
    result.m_address.ipv4 = ip;
    result.UpdateCachedString();
    return result;
}

IO::Networking::IpAddress IO::Networking::IpAddress::FromIpv6Bytes(std::array<uint8_t, 16> const& ip, uint32_t scopeId)
{
    IpAddress result;
    result.m_address.type = Type::IPv6;
    result.m_ipv6ScopeId = scopeId;
    for (size_t i = 0; i < result.m_address.ipv6.size(); ++i)
        result.m_address.ipv6[i] = static_cast<uint16_t>((ip[i * 2] << 8) | ip[i * 2 + 1]);
    result.UpdateCachedString();
    return result;
}

/// IPv4 Format: 255.255.255.255
/// IPv6 Format: [FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF]
nonstd::optional<IO::Networking::IpAddress> IO::Networking::IpAddress::TryParseFromString(std::string const& ipAddressString)
{
    IpAddress result;

    size_t ipv6Begin = ipAddressString.find('[');
    if (ipv6Begin == std::string::npos)
    {
        result.m_address.type = Type::IPv4;
        result.m_address.ipv4 = 0;

        // IPv4 expected format: 255.255.255.255
        const char* const fixEndPtr = ipAddressString.c_str() + ipAddressString.size();
        const char* tmpLastEndPtr = ipAddressString.c_str();
        for (int i = 0; i < 4; i++)
        {
            char const* tmpStartPtr = tmpLastEndPtr;
            unsigned int segment = 0;
            size_t segmentLength = 0;
            while (tmpLastEndPtr < fixEndPtr && *tmpLastEndPtr != '.')
            {
                if (*tmpLastEndPtr < '0' || *tmpLastEndPtr > '9' || ++segmentLength > 3)
                    return nonstd::nullopt;
                segment = segment * 10 + (*tmpLastEndPtr - '0');
                ++tmpLastEndPtr;
            }

            if (segmentLength == 0 || segment > 255 ||
                (segmentLength > 1 && *tmpStartPtr == '0'))
                return nonstd::nullopt; // Octets are decimal [0..255] without leading zeros.

            if (i != 3)
            { // We should not be at the end, and the next character should be a dot
                if (tmpLastEndPtr >= fixEndPtr || tmpLastEndPtr[0] != '.')
                    return nonstd::nullopt;
                tmpLastEndPtr++; // Skip the '.'
            }
            else
            { // Last segment, we should be at the end
                if (tmpLastEndPtr != fixEndPtr)
                    return nonstd::nullopt;
            }
            result.m_address.ipv4 <<= 8;
            result.m_address.ipv4 |= (uint8_t) segment;
        }
    }
    else
    {
        result.m_address.type = Type::IPv6;
        if (ipv6Begin != 0 || ipAddressString.size() < 3 || ipAddressString.back() != ']')
            return nonstd::nullopt;

        std::string address = ipAddressString.substr(1, ipAddressString.size() - 2);
        size_t scopeSeparator = address.find('%');
        if (scopeSeparator != std::string::npos)
        {
            if (address.find('%', scopeSeparator + 1) != std::string::npos || scopeSeparator + 1 == address.size())
                return nonstd::nullopt;

            for (size_t i = scopeSeparator + 1; i < address.size(); ++i)
            {
                char c = address[i];
                if (c < '0' || c > '9')
                    return nonstd::nullopt;

                uint32_t digit = static_cast<uint32_t>(c - '0');
                if (result.m_ipv6ScopeId > (std::numeric_limits<uint32_t>::max() - digit) / 10)
                    return nonstd::nullopt;
                result.m_ipv6ScopeId = result.m_ipv6ScopeId * 10 + digit;
            }
            address.resize(scopeSeparator);
        }

        result.m_address.ipv6 = {};
        std::array<uint16_t, 8> leftSegments{}, rightSegments{};
        size_t leftCount = 0, rightCount = 0;
        std::array<uint16_t, 2> ipv4Segments{};
        bool hasIpv4Suffix = false;

        if (address.find('.') != std::string::npos)
        {
            if (address.find(":::") != std::string::npos)
                return nonstd::nullopt;

            size_t separator = address.rfind(':');
            size_t firstDot = address.find('.');
            if (separator == std::string::npos || separator + 1 == address.size() || firstDot <= separator)
                return nonstd::nullopt;

            std::string const ipv4Address = address.substr(separator + 1);
            size_t octetBegin = 0;
            uint8_t octets[4];
            for (size_t i = 0; i < 4; ++i)
            {
                size_t octetEnd = ipv4Address.find('.', octetBegin);
                if (i == 3)
                {
                    if (octetEnd != std::string::npos)
                        return nonstd::nullopt;
                    octetEnd = ipv4Address.size();
                }
                else if (octetEnd == std::string::npos)
                    return nonstd::nullopt;

                size_t length = octetEnd - octetBegin;
                if (length == 0 || length > 3)
                    return nonstd::nullopt;
                if (length > 1 && ipv4Address[octetBegin] == '0')
                    return nonstd::nullopt;

                unsigned int octet = 0;
                for (size_t j = octetBegin; j < octetEnd; ++j)
                {
                    char c = ipv4Address[j];
                    if (c < '0' || c > '9')
                        return nonstd::nullopt;
                    octet = octet * 10 + (c - '0');
                }
                if (octet > 255)
                    return nonstd::nullopt;
                octets[i] = static_cast<uint8_t>(octet);
                octetBegin = octetEnd + 1;
            }

            ipv4Segments[0] = static_cast<uint16_t>((octets[0] << 8) | octets[1]);
            ipv4Segments[1] = static_cast<uint16_t>((octets[2] << 8) | octets[3]);
            hasIpv4Suffix = true;

            size_t compression = address.find("::");
            size_t prefixLength = separator;
            if (compression != std::string::npos && separator == compression + 1)
                ++prefixLength;
            address.resize(prefixLength);
        }

        auto parseSegments = [&address](size_t begin, size_t end, std::array<uint16_t, 8>& segments, size_t& count)
        {
            if (begin == end)
                return true;
            if (address[end - 1] == ':')
                return false;

            while (begin < end)
            {
                size_t segmentEnd = address.find(':', begin);
                if (segmentEnd == std::string::npos || segmentEnd > end)
                    segmentEnd = end;

                size_t segmentLength = segmentEnd - begin;
                if (segmentLength == 0 || segmentLength > 4 || count == segments.size())
                    return false;

                uint16_t segment = 0;
                for (size_t i = begin; i < segmentEnd; ++i)
                {
                    char c = address[i];
                    uint8_t digit;
                    if (c >= '0' && c <= '9')
                        digit = c - '0';
                    else if (c >= 'a' && c <= 'f')
                        digit = c - 'a' + 10;
                    else if (c >= 'A' && c <= 'F')
                        digit = c - 'A' + 10;
                    else
                        return false;

                    segment = static_cast<uint16_t>((segment << 4) | digit);
                }

                segments[count++] = segment;
                begin = segmentEnd + 1;
                if (segmentEnd == end)
                    break;
            }

            return true;
        };

        size_t compression = address.find("::");
        if (compression == std::string::npos)
        {
            if (address.empty() || address.back() == ':' ||
                !parseSegments(0, address.size(), leftSegments, leftCount) ||
                leftCount + (hasIpv4Suffix ? 2 : 0) != 8)
                return nonstd::nullopt;
            for (size_t i = 0; i < leftCount; ++i)
                result.m_address.ipv6[i] = leftSegments[i];
            if (hasIpv4Suffix)
            {
                result.m_address.ipv6[6] = ipv4Segments[0];
                result.m_address.ipv6[7] = ipv4Segments[1];
            }
        }
        else
        {
            if (address.find("::", compression + 2) != std::string::npos)
                return nonstd::nullopt;

            // "::" must compress at least one group, counting the IPv4 suffix as two.
            if (!parseSegments(0, compression, leftSegments, leftCount) ||
                !parseSegments(compression + 2, address.size(), rightSegments, rightCount) ||
                leftCount + rightCount + (hasIpv4Suffix ? 2 : 0) >= 8)
                return nonstd::nullopt;

            for (size_t i = 0; i < leftCount; ++i)
                result.m_address.ipv6[i] = leftSegments[i];
            for (size_t i = 0; i < rightCount; ++i)
                result.m_address.ipv6[8 - rightCount - (hasIpv4Suffix ? 2 : 0) + i] = rightSegments[i];
            if (hasIpv4Suffix)
            {
                result.m_address.ipv6[6] = ipv4Segments[0];
                result.m_address.ipv6[7] = ipv4Segments[1];
            }
        }
    }

    result.UpdateCachedString();

    return result;
}

IO::Networking::IpAddress::Type IO::Networking::IpAddress::GetType() const
{
    return m_address.type;
}

/// "127.0.0.1" would return 2130706433
uint32_t IO::Networking::IpAddress::_getInternalIPv4ReprAsUint32() const
{
    MANGOS_ASSERT(m_address.type == Type::IPv4);
    return m_address.ipv4;
}

std::array<uint16_t, 8> const& IO::Networking::IpAddress::_getInternalIPv6ReprAsUint16Array() const
{
    MANGOS_ASSERT(m_address.type == Type::IPv6);
    return m_address.ipv6;
}

/// IPv4 Format: 255.255.255.255
/// IPv6 Format: [FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF]
void IO::Networking::IpAddress::UpdateCachedString()
{
    if (m_address.type == Type::IPv4)
    {
        m_cachedToString = std::to_string((m_address.ipv4 >> (3*8)) & 0xFF) + "." +
                           std::to_string((m_address.ipv4 >> (2*8)) & 0xFF) + "." +
                           std::to_string((m_address.ipv4 >> (1*8)) & 0xFF) + "." +
                           std::to_string((m_address.ipv4 >> (0*8)) & 0xFF);
    }
    else
    {
        // The IPv6 spec allows multiple zeros in a row to be truncated _once_ to just "::"
        // And segments where the number is just :FFFF: can be represented by :0:
        // Leading zeros in a segment can be completely omitted.
        // For example 1111:1100:0000:0000:0222:FFFF:0033:3333
        // Can be      1111:1100::222:0:33:3333
        int zeroStart = -1, zeroLength = 0;

        // Find the longest sequence of zeros for compression
        {
            bool inZeroSeq = false;
            for (int i = 0; i < m_address.ipv6.size(); i++)
            {
                if (m_address.ipv6[i] == 0)
                {
                    int length = 0;
                    while (i < 8 && m_address.ipv6[i] == 0)
                    {
                        ++length;
                        ++i;
                    }
                    if (length > zeroLength && length > 1)
                    {
                        zeroStart = i - length;
                        zeroLength = length;
                    }
                }
            }
        }

        std::stringstream result;
        result << std::hex << std::uppercase; // enable number conversion to hex output
        result << '[';
        for (int i = 0; i < m_address.ipv6.size(); i++)
        {
            if (i == zeroStart)
            { // we are in a zero truncation part
                result << "::";

                i += zeroLength - 1;
            }
            else
            {
                if (i > 0 && i != zeroStart + zeroLength)
                    result << ':'; // add : separator

                result << m_address.ipv6[i];
            }
        }
        if (m_ipv6ScopeId != 0)
            result << std::dec << '%' << m_ipv6ScopeId;
        result << ']';
        m_cachedToString = result.str();
    }
}

bool IO::Networking::operator==(IpAddress const& lhs, IpAddress const& rhs)
{
    if (lhs.GetType() != rhs.GetType())
        return false;

    switch (lhs.GetType())
    {
        case IpAddress::Type::IPv4:
            return lhs.m_address.ipv4 == rhs.m_address.ipv4;
        case IpAddress::Type::IPv6:
            return lhs.m_address.ipv6 == rhs.m_address.ipv6 &&
                   lhs.m_ipv6ScopeId == rhs.m_ipv6ScopeId;
    }

    return false;
}

bool IO::Networking::operator==(IpEndpoint const& lhs, IpEndpoint const& rhs)
{
    return lhs.ip == rhs.ip && lhs.port == rhs.port;
}
