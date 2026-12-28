#pragma once

#include <cstddef>
#include <cstdint>

#include "SubSystemLoader/loader.hpp"

// Decodes the data field of one packet into parameter values.
using ServiceDecoder = bool (*)(
    const Subsystem &subsystem,
    const uint8_t *data,
    size_t length,
    ParameterValues &out);

ServiceDecoder findServiceDecoder(uint8_t serviceType, uint8_t serviceSubtype);
