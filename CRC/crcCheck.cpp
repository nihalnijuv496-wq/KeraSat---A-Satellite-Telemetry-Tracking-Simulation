#include <cstdint>

uint16_t calculateCRC(const uint8_t *data, int length)
{
    uint16_t crc = 0xFFFF;

    for (int i = 0; i < length; ++i)
    {
        crc ^= static_cast<uint16_t>(data[i]) << 8;

        for (int bit = 0; bit < 8; ++bit)
        {
            crc = (crc & 0x1021) ? (crc << 1) ^ 0x1021 : (crc << 1);
        }
    }

    // ITU-T CRC-16 polynomial: x^16 + x^12 + x^5 + 1 (0x1021)
    return crc;
}