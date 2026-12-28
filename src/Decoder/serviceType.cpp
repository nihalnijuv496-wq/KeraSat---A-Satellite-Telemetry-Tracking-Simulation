#include <map>
#include <string>
#include <utility>

#include "Decoder/serviceType.hpp"
#include "Encoder/helper.hpp"

namespace
{
    // Service 3, subtype 25: housekeeping parameter report
    bool decodeHousekeepingReport(
        const Subsystem &subsystem,
        const uint8_t *data,
        size_t length,
        ParameterValues &out)
    {
        ParameterValues values;
        size_t offset = 0;

        for (const Parameter &param : subsystem.parameters)
        {
            const size_t byteCount = static_cast<size_t>(getByteCount(param.type));
            if (byteCount > length - offset)
                return false; // data field too short

            uint64_t raw = loadNBytes(data + offset, byteCount);
            offset += byteCount;

            double value;
            if (param.type.rfind("int", 0) == 0) // signed type
            {
                // two's complement stores negative numbers,  -n is stored as 2^width − n
                const uint64_t signBit = uint64_t{1} << (8 * byteCount - 1);
                if (raw & signBit)
                    raw |= ~((signBit << 1) - 1); // sign-extend to 64 bits
                value = static_cast<double>(static_cast<int64_t>(raw));
            }
            else
            {
                value = static_cast<double>(raw);
            }

            values[param.name] = value * param.scale;
        }

        if (offset != length)
            return false; // unexpected extra bytes

        out = std::move(values);
        return true;
    }

    using ServiceKey = std::pair<uint8_t, uint8_t>;

    const std::map<ServiceKey, ServiceDecoder> serviceDecoders = {
        {{3, 25}, decodeHousekeepingReport},
    };
}

ServiceDecoder findServiceDecoder(uint8_t serviceType, uint8_t serviceSubtype)
{
    const auto it = serviceDecoders.find({serviceType, serviceSubtype});
    return it == serviceDecoders.end() ? nullptr : it->second;
}
