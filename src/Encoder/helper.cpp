#include <vector>
#include <cstdint>
#include <string>
#include <stdexcept>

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