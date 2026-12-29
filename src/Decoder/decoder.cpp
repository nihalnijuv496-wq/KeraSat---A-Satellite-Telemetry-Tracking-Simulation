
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

    PacketMetadata decodeHeaderMetadata(const uint8_t *packet, const PrimaryHeader &primaryHeader)
    {

        PacketMetadata metadata;
        metadata.sequenceFlags = primaryHeader.sequenceFlags;
        metadata.sequenceCount = primaryHeader.sequenceCount;

        const uint8_t *secondary = packet + 6;
        metadata.serviceType = secondary[0];
        metadata.serviceSubtype = secondary[1];
        metadata.timeSeconds = static_cast<uint32_t>(loadNBytes(secondary + 2, 4));
        metadata.timeSubseconds = static_cast<uint16_t>(loadNBytes(secondary + 6, 2));

        return metadata;
    }

    PrimaryHeader decodePrimaryHeader(const uint8_t *packet)
    {
        const uint64_t header = loadNBytes(packet, 6); // the 48 header bits, read as one number

        PrimaryHeader decoded;
        decoded.packetDataLength = static_cast<uint16_t>(header & 0xFFFF);      // bits 15..0
        decoded.sequenceCount = static_cast<uint16_t>((header >> 16) & 0x3FFF); // bits 29..16
        decoded.sequenceFlags = static_cast<uint8_t>((header >> 30) & 0x03);    // bits 31..30
        decoded.apid = static_cast<uint16_t>((header >> 32) & 0x7FF);           // bits 42..32
        decoded.hasSecondaryHeader = ((header >> 43) & 0x01) != 0;              // bit 43
        decoded.packetType = static_cast<PacketType>((header >> 44) & 0x01);    // bit 44
        decoded.version = static_cast<uint8_t>((header >> 45) & 0x07);          // bits 47..45
        return decoded;
    }

    HeaderStatus validatePrimaryHeader(const PrimaryHeader &header, size_t totalSize)
    {
        if (header.version != 0)
            return HeaderStatus::badVersion;

        if (header.packetType != PacketType::telemetry)
            return HeaderStatus::wrongPacketType;

        if (!header.hasSecondaryHeader)
            return HeaderStatus::missingSecondaryHeader;

        if (header.sequenceFlags != 0b11)
            return HeaderStatus::segmentedPacket;

        if (static_cast<size_t>(header.packetDataLength) + 7 != totalSize)
            return HeaderStatus::lengthMismatch;
        if (header.apid == 2047)
            return HeaderStatus::idlePacket;

        return HeaderStatus::ok;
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

    const PrimaryHeader header = decodePrimaryHeader(packetData);

    const HeaderStatus status = validatePrimaryHeader(header, packetByteLength);

    if (status == HeaderStatus::wrongPacketType)
        return -7; // received a telecommand

    if (status != HeaderStatus::ok)
        return -3; // bad primary header

    if (status == HeaderStatus::idlePacket)
    {
        // TODO: counter here when that is implemented
    }

    const Subsystem *subsystem = getSubsystemByApid(header.apid);

    if (!subsystem)
        return -4; // Unknown apid

    const PacketMetadata decoded = decodeHeaderMetadata(packetData, header);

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