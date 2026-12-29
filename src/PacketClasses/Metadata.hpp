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

struct PrimaryHeader
{
    uint8_t version = 0;
    PacketType packetType = PacketType::telemetry;
    bool hasSecondaryHeader = false;
    uint16_t apid = 0;
    uint8_t sequenceFlags = 0;
    uint16_t sequenceCount = 0;
    uint16_t packetDataLength = 0;
};

enum class HeaderStatus
{
    ok,
    badVersion,
    wrongPacketType,
    missingSecondaryHeader,
    segmentedPacket,
    lengthMismatch,
    idlePacket
};