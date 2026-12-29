#include <gtest/gtest.h>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "PacketClasses/Metadata.hpp"
#include "CRC/crc16.hpp"
#include "Encoder/encoder.hpp"
#include "SubSystemLoader/loader.hpp"

using ParameterValues = std::unordered_map<std::string, double>;

namespace
{

    // Loads the eps subsystem from mission.json
    Subsystem loadEpsSubsystem()
    {
        // the squiggle line works as it is defined in tests/CMakeLists.txt
        for (const auto &subsystem : loadSubsystemsFromJsonFile(SYSTEM_JSON_PATH))

        {
            if (subsystem.name == "eps")
            {
                return subsystem;
            }
        }
        throw std::runtime_error("eps subsystem not found in mission.json");
    }

    std::vector<uint8_t> buildExampleEpsPacket()
    {
        Subsystem subsystem = loadEpsSubsystem();
        PacketType packetType = PacketType::telemetry;
        ParameterValues parameterValues = {
            {"batteryVoltage", 7.82},
            {"batteryCurrent", -0.412},
            {"stateOfCharge", 76},
            {"solarPanelCurrent", 1.130},
            {"batteryTemp", 18.4},
            {"eclipseFlag", 0}};

        PacketMetadata metadata = {
            .sequenceFlags = 0b11,
            .sequenceCount = 1,
            .serviceType = 3,
            .serviceSubtype = 25,
            .timeSeconds = 123456,
            .timeSubseconds = 0x8000};

        return encodeDataToSpacePacket(
            subsystem,       // subsystem
            metadata,        // packet metadata
            parameterValues, // parameter values
            packetType       // packet type
        );
    }

} // namespace

TEST(crc16, matchesKnownCheckValue)
{
    const uint8_t data[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    EXPECT_EQ(calculateCRC(data, 9), 0x29B1);
}

TEST(spacePacket, workedExampleMatchesDocumentedLayout)
{
    const std::vector<uint8_t> packet = buildExampleEpsPacket();

    EXPECT_EQ(packet.size(), 26u);

    const uint16_t apid = static_cast<uint16_t>(((packet[0] & 0x07) << 8) | packet[1]);
    EXPECT_EQ(apid, 100);

    const uint16_t dataLength = static_cast<uint16_t>((packet[4] << 8) | packet[5]);
    EXPECT_EQ(dataLength, 19);
}

TEST(spacePacket, encodedValuesMatchWorkedExample)
{
    const std::vector<uint8_t> packet = buildExampleEpsPacket();
    ASSERT_EQ(packet.size(), 26u);

    auto readUint16 = [&](size_t offset)
    { return static_cast<uint16_t>((packet[offset] << 8) | packet[offset + 1]); };

    EXPECT_EQ(readUint16(14), 782);                        // batteryVoltage: 7.82 V
    EXPECT_EQ(static_cast<int16_t>(readUint16(16)), -412); // batteryCurrent: -0.412 A
    EXPECT_EQ(packet[18], 76);                             // stateOfCharge: 76 %
    EXPECT_EQ(readUint16(19), 1130);                       // solarPanelCurrent: 1.130 A
    EXPECT_EQ(static_cast<int16_t>(readUint16(21)), 184);  // batteryTemp: 18.4 C
    EXPECT_EQ(packet[23], 0);                              // eclipseFlag: sunlit
}

TEST(spacePacket, tooShortPacketIsRejected)
{
    EXPECT_FALSE(isCrcValid({}));
    EXPECT_FALSE(isCrcValid(std::vector<uint8_t>(7, 0)));
}

TEST(spacePacket, everySingleBitFlipIsDetected)
{
    std::vector<uint8_t> packet = buildExampleEpsPacket();
    ASSERT_TRUE(isCrcValid(packet));

    for (size_t byteIndex = 0; byteIndex < packet.size(); ++byteIndex)
    {
        for (int bit = 0; bit < 8; ++bit)
        {
            std::vector<uint8_t> damaged = packet;
            damaged[byteIndex] ^= static_cast<uint8_t>(1 << bit);
            EXPECT_FALSE(isCrcValid(damaged))
                << "undetected flip at byte " << byteIndex << " bit " << bit;
        }
    }
}