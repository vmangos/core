#ifndef MANGOS_IPADDRESS_H
#define MANGOS_IPADDRESS_H

#include <string>
#include <array>
#include <utility>
#include <cstdint>
#include "nonstd/optional.hpp"

namespace IO { namespace Networking
{
    class IpAddress
    {
    public:
        enum class Type { IPv4, IPv6 };

        static IpAddress FromIpv4Uint32(uint32_t ip);
        /// Bytes are in network order, beginning with the most significant byte.
        static IpAddress FromIpv6Bytes(std::array<uint8_t, 16> const& ip, uint32_t scopeId = 0);

        /// IPv4 Format: 255.255.255.255
        /// IPv6 Format: [FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF%scopeId]
        static nonstd::optional<IpAddress> TryParseFromString(std::string const& ipAddressString);

        /// IPv4 Format: 255.255.255.255
        /// IPv6 Format: [FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF%scopeId]
        std::string const& ToString() const { return m_cachedToString; }

        Type GetType() const;
        /// Returns the IPv6 scope ID, or zero for IPv4 addresses.
        uint32_t GetScopeId() const { return m_ipv6ScopeId; }

        /// "127.0.0.1" would return 2130706433
        uint32_t _getInternalIPv4ReprAsUint32() const;
        std::array<uint16_t, 8> const& _getInternalIPv6ReprAsUint16Array() const;
     private:
        struct // NOLINT(*-pro-type-member-init) we manage the initialization on our own.
        {
            Type type = Type::IPv4;
            union
            {
                uint32_t                ipv4; // "127.0.0.1" would be 2130706433
                std::array<uint16_t, 8> ipv6; // index[0] is leftmost element in string representation
            };
        } m_address;
        uint32_t m_ipv6ScopeId = 0;

        // Since IPs are used in a lot of logging, we just cache the result, so it is not re-created all the time
        void UpdateCachedString();
        std::string m_cachedToString;

    public:
        friend bool operator==(IpAddress const& lhs, IpAddress const& rhs);
    };

    class IpEndpoint
    {
    public:
        IpAddress ip;
        uint16_t port;

    public:
        IpEndpoint() : ip{}, port{0} {}
        IpEndpoint(IO::Networking::IpAddress ip, uint16_t port) : ip{std::move(ip)}, port{port} {}

        /// IPv4 Format: 255.255.255.255:1337
        /// IPv6 Format: [FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF:FFFF%scopeId]:1337
        std::string toString() const
        {
            return ip.ToString() + ':' + std::to_string(port);
        };

    public:
        friend bool operator==(IpEndpoint const& lhs, IpEndpoint const& rhs);
    };

    // Forward declaration for operator==
    bool operator==(IO::Networking::IpAddress const& lhs, IO::Networking::IpAddress const& rhs);
    bool operator==(IO::Networking::IpEndpoint const& lhs, IO::Networking::IpEndpoint const& rhs);
}} // namespace IO::Networking


#endif //MANGOS_IPADDRESS_H
