#pragma once

#include <cstdint>

namespace ley {

std::uint64_t mixHash(std::uint64_t value);
std::uint64_t hashOf(std::uint64_t seed, std::int64_t first, std::int64_t second,
                     std::int64_t salt);
float unitHash(std::uint64_t seed, std::int64_t first, std::int64_t second, std::int64_t salt);

float valueNoise(std::uint64_t seed, float px, float py);
float fractalNoise(std::uint64_t seed, float px, float py, int octaves);

} // namespace ley
