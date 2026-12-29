#pragma once

#include <cstdint>

struct PacketMetadata
{
    uint8_t sequenceFlags = 0b11;
    uint16_t sequenceCount = 0;
    uint8_t serviceType = 0;
    uint8_t serviceSubtype = 0;
    uint32_t timeSeconds = 0;
    uint16_t timeSubseconds = 0;
};

enum class PacketType : uint8_t
{
    telemetry = 0,
    telecommand = 1
};