
#include <vector>
#include <cstdint>
#include <cmath>
#include <unordered_map>
#include <string>

#include "SubSystemLoader/loader.hpp"
#include <nlohmann/json.hpp>
#include "helper.hpp"
#include "CRC/crc16.hpp"

using ParameterValues = std::unordered_map<std::string, double>;

std::vector<uint8_t> encodePrimaryHeaderToSpacePacket(
    bool secondaryHeaderFlag,
    uint16_t apid,
    uint8_t sequenceFlags,
    uint16_t sequenceCount,
    uint16_t packetLength

)
{

    std::vector<uint8_t> header;
    uint64_t byte = 0;                                  // Initialize packet ID to 0
    byte = (byte << 3) | (secondaryHeaderFlag ? 1 : 0); // secondary header flag - 1 bit
    byte = (byte << 11) | (apid & 0x7FF);               // APID - 11 bits

    byte = (byte << 2) | (sequenceFlags & 0x3);     // sequence flags - 2 bits
    byte = (byte << 14) | (sequenceCount & 0x3FFF); // sequence count - 14 bits

    byte = (byte << 16) | (packetLength & 0xFFFF); // packet length - 16 bits

    appendBigEndian(header, byte, 6);
    return header;
}

std::vector<uint8_t> encodeSubsystemToSpacePacket(
    const Subsystem &subsystem,
    bool secondaryHeaderFlag,
    uint8_t sequenceFlags,
    uint16_t sequenceCount,
    uint8_t serviceType,
    uint8_t serviceSubtype,
    uint32_t timeSeconds,
    uint16_t timeSubseconds,
    const ParameterValues &parameterValues)
{

    // secondary header - service type (1 byte) + service subtype (1 byte) + time seconds (4 bytes) + time subseconds (2 bytes) = total 8 bytes
    std::vector<uint8_t> secondaryHeader;
    secondaryHeader.push_back(serviceType);
    secondaryHeader.push_back(serviceSubtype);
    appendBigEndian(secondaryHeader, timeSeconds, 4);
    appendBigEndian(secondaryHeader, timeSubseconds, 2);

    // data field
    std::vector<uint8_t> dataField;
    for (const auto &param : subsystem.parameters)
    {
        double value = parameterValues.at(param.name);
        int64_t rawValue = std::llround(value / param.scale);

        appendBigEndian(dataField, static_cast<uint64_t>(rawValue), getByteCount(param.type));
    }

    uint16_t packetLength = static_cast<uint16_t>(secondaryHeader.size() + dataField.size() + 2 - 1);

    // primary header
    std::vector<uint8_t> primaryHeader = encodePrimaryHeaderToSpacePacket(secondaryHeaderFlag, subsystem.apid, sequenceFlags, sequenceCount, packetLength);

    // merging all the parts together
    std::vector<uint8_t> packet;
    packet.insert(packet.end(), primaryHeader.begin(), primaryHeader.end());
    packet.insert(packet.end(), secondaryHeader.begin(), secondaryHeader.end());
    packet.insert(packet.end(), dataField.begin(), dataField.end());

    uint16_t crc = calculateCRC(packet.data(), packet.size());

    appendBigEndian(packet, crc, 2);

    return packet;
}