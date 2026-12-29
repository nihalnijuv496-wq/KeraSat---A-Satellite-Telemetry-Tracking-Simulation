#pragma once

#include <unordered_map>
#include <cstdint>
#include <string>
#include <vector>
#include "SubSystemLoader/loader.hpp"
#include "PacketClasses/Metadata.hpp"

std::vector<uint8_t> encodePrimaryHeaderToSpacePacket(
    uint16_t apid,
    uint8_t sequenceFlags,
    uint16_t sequenceCount,
    uint16_t packetLength);

std::vector<uint8_t> encodeDataToSpacePacket(
    const Subsystem &subsystem,
    const PacketMetadata &metadata,
    const ParameterValues &parameterValues,
    const PacketType packetType);