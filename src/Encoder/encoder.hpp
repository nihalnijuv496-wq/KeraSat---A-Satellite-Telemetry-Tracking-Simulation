#pragma once

#include <unordered_map>
#include <cstdint>
#include <string>
#include <vector>
#include "SubSystemLoader/loader.hpp"

std::vector<uint8_t> encodePrimaryHeaderToSpacePacket(
    bool secondaryHeaderFlag,
    uint16_t apid,
    uint8_t sequenceFlags,
    uint16_t sequenceCount,
    uint16_t packetLength);

std::vector<uint8_t> encodeSubsystemToSpacePacket(
    const Subsystem &subsystem,
    bool secondaryHeaderFlag,
    uint8_t sequenceFlags,
    uint16_t sequenceCount,
    uint8_t serviceType,
    uint8_t serviceSubtype,
    uint32_t timeSeconds,
    uint16_t timeSubseconds,
    const std::unordered_map<std::string, double> &parameterValues);