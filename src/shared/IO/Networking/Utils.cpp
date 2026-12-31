#include "./Utils.h"
#include "../../Errors.h"

/// Checks whether two addresses of the same type are in the same subnet.
bool IO::Networking::IsInSameSubnet(IpAddress const& ipAddressInQuestion, IpAddress const& subnetIpAddress, uint8_t subnetMaskInCidrNotation)
{
    if (ipAddressInQuestion.GetType() != subnetIpAddress.GetType())
        return false;

    uint8_t maxPrefixLength = ipAddressInQuestion.GetType() == IpAddress::Type::IPv4 ? 32 : 128;
    MANGOS_ASSERT(subnetMaskInCidrNotation <= maxPrefixLength);

    if (ipAddressInQuestion.GetType() == IpAddress::Type::IPv4)
    {
        // Avoid shifting by the width of the type for a /0 prefix.
        uint32_t binarySubnetMask = subnetMaskInCidrNotation == 0
            ? 0
            : 0xFFFFFFFFu << (32 - subnetMaskInCidrNotation);
        uint32_t inQuestionNet = ipAddressInQuestion._getInternalIPv4ReprAsUint32() & binarySubnetMask;
        uint32_t subnetNet = subnetIpAddress._getInternalIPv4ReprAsUint32() & binarySubnetMask;
        return inQuestionNet == subnetNet;
    }

    // Scope IDs distinguish IPv6 zones (for example, link-local interfaces).
    if (ipAddressInQuestion.GetScopeId() != subnetIpAddress.GetScopeId())
        return false;

    auto const& inQuestionAddress = ipAddressInQuestion._getInternalIPv6ReprAsUint16Array();
    auto const& subnetAddress = subnetIpAddress._getInternalIPv6ReprAsUint16Array();
    uint8_t fullSegments = subnetMaskInCidrNotation / 16;
    for (uint8_t i = 0; i < fullSegments; ++i)
    {
        if (inQuestionAddress[i] != subnetAddress[i])
            return false;
    }

    uint8_t remainingBits = subnetMaskInCidrNotation % 16;
    if (remainingBits == 0)
        return true;

    uint16_t partialSegmentMask = static_cast<uint16_t>(0xFFFFu << (16 - remainingBits));
    return (inQuestionAddress[fullSegments] & partialSegmentMask) ==
           (subnetAddress[fullSegments] & partialSegmentMask);
}
