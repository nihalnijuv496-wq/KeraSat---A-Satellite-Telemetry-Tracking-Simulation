#pragma once

#include <vector>
#include <cstdint>
#include <string>

void appendBigEndian(std::vector<uint8_t> &out, uint64_t value, int byteCount);

int getByteCount(const std::string &type);

uint64_t loadNBytes(const uint8_t *inCopy, size_t n);
