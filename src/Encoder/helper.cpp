#include <vector>
#include <cstdint>
#include <string>
#include <stdexcept>
#include <cstdint>
#include <cstddef>

void appendBigEndian(std::vector<uint8_t> &out, uint64_t value, int byteCount)
{
    for (int i = byteCount - 1; i >= 0; --i)
    {
        out.push_back(static_cast<uint8_t>((value >> (8 * i)) & 0xFF));
    }
}

int getByteCount(const std::string &type)
{
    if (type == "uint8" || type == "int8")
        return 1;
    if (type == "uint16" || type == "int16")
        return 2;
    if (type == "uint32" || type == "int32")
        return 4;
    if (type == "uint64" || type == "int64")
        return 8;
    throw std::invalid_argument("Unsupported type: " + type);
}

uint64_t loadNBytes(const uint8_t *inCopy, size_t n)
{
    if (!inCopy)
        throw std::invalid_argument("input is NULL");

    if (n > sizeof(uint64_t))
        throw std::invalid_argument("Exceeds maximum bytes (8)");

    uint64_t out = 0;
    for (size_t i = 0; i < n; i++)
    {
        out = (out << 8) | inCopy[i];
    }

    return out;
}
