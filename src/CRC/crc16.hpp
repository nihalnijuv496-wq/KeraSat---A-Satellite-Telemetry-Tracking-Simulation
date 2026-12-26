#pragma once

#include <cstdint>
#include <vector>
#include <cstddef>

uint16_t calculateCRC(const uint8_t *data, int length);

bool isCrcValid(const std::vector<uint8_t> &data);
