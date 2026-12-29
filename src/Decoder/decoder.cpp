
#include <vector>
#include <cstdint>
#include <cmath>
#include <unordered_map>
#include <string>

#include "SubSystemLoader/loader.hpp"
#include "CRC/crc16.hpp"
#include "PacketClasses/Metadata.hpp"
#include "SubSystemLoader/loader.hpp"
#include "PacketClasses/Metadata.hpp"
#include "Encoder/helper.hpp"
#include "Decoder/decoder.hpp"
#include "Decoder/serviceType.hpp"
#include "Encoder/helper.hpp"

using ParameterValues = std::unordered_map<std::string, double>;

namespace
{
    int checkPrimaryHeader(const uint8_t *packet, size_t totalSize, size_t headerByte = 6)
    {
        uint8_t versionId = (packet[0] >> 5) & 0x07;
        if (versionId != 0)
            return -1;

        if ((packet[0] & 0x08) == 0)
            return -1;

        if ((packet[2] >> 6) & 0x03 != 0b11)
            return -1;

        uint16_t lengthField = static_cast<uint16_t>(packet[4] << 8) | packet[5];
        if (lengthField + 7 != totalSize)
            return -1;

        uint16_t apid = static_cast<uint16_t>(((packet[0] & 0x07)) << 8) | packet[1];
        return apid;
    }

    PacketMetadata decodeHeaderMetadata(const uint8_t *packet)
    {
        PacketMetadata metadata;
        metadata.hasSecondaryHeader = (packet[0] & 0x08) != 0;
        metadata.sequenceFlags = static_cast<uint8_t>(packet[2] >> 6);
        metadata.sequenceCount = static_cast<uint16_t>(loadNBytes(packet + 2, 2) & 0x3FFF);

        const uint8_t *secondary = packet + 6;
        metadata.serviceType = secondary[0];
        metadata.serviceSubtype = secondary[1];
        metadata.timeSeconds = static_cast<uint32_t>(loadNBytes(secondary + 2, 4));
        metadata.timeSubseconds = static_cast<uint16_t>(loadNBytes(secondary + 6, 2));

        return metadata;
    }
}

int decodeSpacePacketToData(
    const uint8_t *packetData,
    size_t packetByteLength,
    PacketMetadata &metadata,
    ParameterValues &parameterValues)
{
    constexpr size_t primarySize = 6, secondarySize = 8, crcSize = 2;

    if (!packetData || packetByteLength < primarySize + secondarySize + crcSize)
        return -1; // too short

    const uint16_t storedCrc = static_cast<uint16_t>(loadNBytes(packetData + packetByteLength - crcSize, crcSize));
    if (storedCrc != calculateCRC(packetData, static_cast<int>(packetByteLength - crcSize)))
        return -2; // bad CRC

    const int apid = checkPrimaryHeader(packetData, packetByteLength);
    if (apid == -1)
        return -3; // Bad Header

    const Subsystem *subsystem = getSubsystemByApid(static_cast<uint16_t>(apid));
    if (!subsystem)
        return -4; // Unknown apid

    const PacketMetadata decoded = decodeHeaderMetadata(packetData);

    const ServiceDecoder decoder = findServiceDecoder(decoded.serviceType, decoded.serviceSubtype);
    if (!decoder)
        return -5; // Unknown service types

    if (!decoder(*subsystem,
                 packetData + primarySize + secondarySize,
                 packetByteLength - primarySize - secondarySize - crcSize,
                 parameterValues))
        return -6;

    metadata = decoded;
    return 0;
}