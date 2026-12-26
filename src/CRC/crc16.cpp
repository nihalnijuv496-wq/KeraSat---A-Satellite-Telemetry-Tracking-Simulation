#include <cstdint>
#include <vector>
#include <cstddef>

uint16_t calculateCRC(const uint8_t *data, int length)
{
    uint16_t crc = 0xFFFF;

    for (int i = 0; i < length; ++i)
    {
        crc ^= static_cast<uint16_t>(data[i]) << 8;

        for (int bit = 0; bit < 8; ++bit)
        {
            crc = (crc & 0x8000) ? static_cast<uint16_t>((crc << 1) ^ 0x1021)
                                 : static_cast<uint16_t>(crc << 1);
        }
    }

    // ITU-T CRC-16 polynomial: x^16 + x^12 + x^5 + 1 (0x1021)
    return crc;
}

bool isCrcValid(const std::vector<uint8_t> &data)
{
    size_t headerSize = 6; // fixed CCSDS header size
    size_t crcSize = 2;    // CRC size

    if (data.size() < headerSize + crcSize)
    {
        return false;
    }

    uint16_t receivedCrc = static_cast<uint16_t>((data[data.size() - 2] << 8) | data[data.size() - 1]);
    uint16_t calculatedCrc = calculateCRC(data.data(), data.size() - crcSize);

    return receivedCrc == calculatedCrc;
}