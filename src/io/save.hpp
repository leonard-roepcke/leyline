#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "core/world.hpp"

namespace ley {

std::vector<std::uint8_t> serialize(const World& world);
std::optional<World> deserialize(const std::vector<std::uint8_t>& bytes);

} // namespace ley
