
#include <vector>
#include <cstdint>
#include <cmath>
#include <unordered_map>
#include <string>
#include <nlohmann/json.hpp>

#include "SubSystemLoader/loader.hpp"
#include "helper.hpp"
#include "CRC/crc16.hpp"
#include "PacketClasses/Metadata.hpp"

using ParameterValues = std::unordered_map<std::string, double>;

namespace
{
    bool checkPacketLength(size_t packetLen)
    {
        return packetLen <= 65535; // 65535 instead of 65536 as there is a -1 offset
    }
}

std::vector<uint8_t> encodePrimaryHeaderToSpacePacket(
    PacketType packetType,
    uint16_t apid,
    uint8_t sequenceFlags,
    uint16_t sequenceCount,
    uint16_t packetLength)
{
    constexpr uint64_t version = 0;             // packet version number, always 000
    constexpr uint64_t secondaryHeaderFlag = 1; // this mission always has a secondary header

    uint64_t header = 0;
    header = (header << 3) | version;                           // version, 3 bits
    header = (header << 1) | static_cast<uint64_t>(packetType); // type, 1 bit
    header = (header << 1) | secondaryHeaderFlag;               // secondary header flag, 1 bit
    header = (header << 11) | (apid & 0x7FF);                   // APID, 11 bits
    header = (header << 2) | (sequenceFlags & 0x03);            // sequence flags, 2 bits
    header = (header << 14) | (sequenceCount & 0x3FFF);         // sequence count, 14 bits
    header = (header << 16) | packetLength;                     // packet data length, 16 bits

    std::vector<uint8_t> bytes;
    appendBigEndian(bytes, header, 6);
    return bytes;
}

std::vector<uint8_t> encodeDataToSpacePacket(
    const Subsystem &subsystem,
    const PacketMetadata &metadata,
    const ParameterValues &parameterValues,
    const PacketType packetType)
{

    // secondary header - service type (1 byte) + service subtype (1 byte) + time seconds (4 bytes) + time subseconds (2 bytes) = total 8 bytes
    std::vector<uint8_t> secondaryHeader;
    secondaryHeader.push_back(metadata.serviceType);
    secondaryHeader.push_back(metadata.serviceSubtype);
    appendBigEndian(secondaryHeader, metadata.timeSeconds, 4);
    appendBigEndian(secondaryHeader, metadata.timeSubseconds, 2);

    // data field
    std::vector<uint8_t> dataField;
    for (const auto &param : subsystem.parameters)
    {
        double value = parameterValues.at(param.name);
        int64_t rawValue = std::llround(value / param.scale);

        appendBigEndian(dataField, static_cast<uint64_t>(rawValue), getByteCount(param.type));
    }

    size_t dataFieldLengthMinusOne = (secondaryHeader.size() + dataField.size() + 1); // +1 = +2 - 1

    if (!checkPacketLength(dataFieldLengthMinusOne))
    {
        throw std::length_error("Invalid length field " + std::to_string(dataFieldLengthMinusOne) + ", max is 65535 after -1 offset");
    }

    uint16_t packetLength = static_cast<uint16_t>(dataFieldLengthMinusOne);

    // primary header
    std::vector<uint8_t> primaryHeader = encodePrimaryHeaderToSpacePacket(packetType, subsystem.apid, metadata.sequenceFlags, metadata.sequenceCount, packetLength);

    // merging all the parts together
    std::vector<uint8_t> packet;
    packet.insert(packet.end(), primaryHeader.begin(), primaryHeader.end());
    packet.insert(packet.end(), secondaryHeader.begin(), secondaryHeader.end());
    packet.insert(packet.end(), dataField.begin(), dataField.end());

    uint16_t crc = calculateCRC(packet.data(), packet.size());

    appendBigEndian(packet, crc, 2);

    return packet;
}