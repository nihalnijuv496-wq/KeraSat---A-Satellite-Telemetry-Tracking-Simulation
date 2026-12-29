#include <gtest/gtest.h>

#include <vector>

#include "CRC/crc16.hpp"
#include "Decoder/decoder.hpp"
#include "Encoder/encoder.hpp"
#include "Encoder/helper.hpp"

namespace
{
    std::vector<uint8_t> makePacket(uint8_t serviceSubtype)
    {
        PacketMetadata metadata;
        metadata.sequenceCount = 1;
        metadata.serviceType = 3;
        metadata.serviceSubtype = serviceSubtype;
        metadata.timeSeconds = 123456;
        metadata.timeSubseconds = 0x8000;

        const ParameterValues values = {
            {"batteryVoltage", 7.82}, {"batteryCurrent", -0.412}, {"stateOfCharge", 76}, {"solarPanelCurrent", 1.130}, {"batteryTemp", -18.4}, {"eclipseFlag", 1}};

        PacketType packetType = PacketType::telemetry;

        return encodeDataToSpacePacket(*getSubsystemByApid(100), metadata, values, packetType);
    }
}

TEST(decoder, roundTrip)
{
    const auto packet = makePacket(25);
    PacketMetadata metadata;
    ParameterValues values;

    ASSERT_EQ(decodeSpacePacketToData(packet.data(), packet.size(), metadata, values), 0);
    EXPECT_EQ(metadata.sequenceCount, 1);
    EXPECT_EQ(metadata.timeSeconds, 123456u);
    EXPECT_EQ(metadata.timeSubseconds, 0x8000);
    EXPECT_NEAR(values.at("batteryVoltage"), 7.82, 1e-9);
    EXPECT_NEAR(values.at("batteryCurrent"), -0.412, 1e-9);
    EXPECT_NEAR(values.at("batteryTemp"), -18.4, 1e-9);
    EXPECT_NEAR(values.at("eclipseFlag"), 1, 1e-9);
}

TEST(decoder, rejectsBadInput)
{
    PacketMetadata metadata;
    ParameterValues values;

    auto unsupported = makePacket(99);
    EXPECT_EQ(decodeSpacePacketToData(unsupported.data(), unsupported.size(), metadata, values), -5);

    auto damaged = makePacket(25);
    damaged[15] ^= 1;
    EXPECT_EQ(decodeSpacePacketToData(damaged.data(), damaged.size(), metadata, values), -2);

    // one data byte removed, with length and CRC made consistent again
    auto truncated = makePacket(25);
    truncated.resize(truncated.size() - 3);
    truncated[5] -= 1;
    appendBigEndian(truncated, calculateCRC(truncated.data(), truncated.size()), 2);
    EXPECT_EQ(decodeSpacePacketToData(truncated.data(), truncated.size(), metadata, values), -6);
}
