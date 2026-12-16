#include "core/random.hpp"

#include <cmath>

#include "core/geom.hpp"

namespace ley {

Tile tileAt(Vec pos) {
    return {static_cast<int>(std::floor(pos.px)), static_cast<int>(std::floor(pos.py))};
}

float distance(Vec from, Vec to) {
    return std::hypot(to.px - from.px, to.py - from.py);
}

Vec moveToward(Vec from, Vec to, float step) {
    const float dist = distance(from, to);
    if (dist <= step || dist == 0.0F) {
        return to;
    }
    const float ratio = step / dist;
    return {from.px + (to.px - from.px) * ratio, from.py + (to.py - from.py) * ratio};
}

std::uint64_t mixHash(std::uint64_t value) {
    value += 0x9E3779B97F4A7C15ULL;
    value = (value ^ (value >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27U)) * 0x94D049BB133111EBULL;
    return value ^ (value >> 31U);
}

std::uint64_t hashOf(std::uint64_t seed, std::int64_t first, std::int64_t second,
                     std::int64_t salt) {
    std::uint64_t acc = mixHash(seed);
    acc = mixHash(acc ^ static_cast<std::uint64_t>(first));
    acc = mixHash(acc ^ static_cast<std::uint64_t>(second));
    return mixHash(acc ^ static_cast<std::uint64_t>(salt));
}

float unitHash(std::uint64_t seed, std::int64_t first, std::int64_t second, std::int64_t salt) {
    return static_cast<float>(hashOf(seed, first, second, salt) >> 40U) /
           static_cast<float>(1U << 24U);
}

static float smooth(float value) {
    return value * value * (3.0F - 2.0F * value);
}

float valueNoise(std::uint64_t seed, float px, float py) {
    const float floorX = std::floor(px);
    const float floorY = std::floor(py);
    const auto cellX = static_cast<std::int64_t>(floorX);
    const auto cellY = static_cast<std::int64_t>(floorY);
    const float fracX = smooth(px - floorX);
    const float fracY = smooth(py - floorY);
    const float topLeft = unitHash(seed, cellX, cellY, 0);
    const float topRight = unitHash(seed, cellX + 1, cellY, 0);
    const float bottomLeft = unitHash(seed, cellX, cellY + 1, 0);
    const float bottomRight = unitHash(seed, cellX + 1, cellY + 1, 0);
    const float top = topLeft + (topRight - topLeft) * fracX;
    const float bottom = bottomLeft + (bottomRight - bottomLeft) * fracX;
    return top + (bottom - top) * fracY;
}

float fractalNoise(std::uint64_t seed, float px, float py, int octaves) {
    float sum = 0.0F;
    float amplitude = 0.5F;
    float frequency = 1.0F;
    float norm = 0.0F;
    for (int i = 0; i < octaves; ++i) {
        sum += amplitude * valueNoise(seed + static_cast<std::uint64_t>(i) * 7919U, px * frequency,
                                      py * frequency);
        norm += amplitude;
        amplitude *= 0.5F;
        frequency *= 2.0F;
    }
    return sum / norm;
}

} // namespace ley
