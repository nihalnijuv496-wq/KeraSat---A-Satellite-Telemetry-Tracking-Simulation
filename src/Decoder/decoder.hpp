#pragma once

#include <cstddef>
#include <cstdint>

#include "PacketClasses/Metadata.hpp"
#include "SubSystemLoader/loader.hpp"

// Returns 0 on success, or:
//  -1 packet too short      -2 Bad CRC
//  -3 bad primary header    -4 unknown APID
//  -5 unsupported service   -6 data field does not match the subsystem
//  -7 recieved a telecommand
int decodeSpacePacketToData(
    const uint8_t *packetData,
    size_t packetByteLength,
    PacketMetadata &metadata,
    ParameterValues &parameterValues);