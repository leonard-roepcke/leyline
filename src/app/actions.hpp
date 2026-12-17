#pragma once

#include <vector>

#include "core/world.hpp"

namespace ley {

struct Stroke {
    std::vector<Placement> place;
    Dir dir = Dir::East;
};

std::vector<Tile> tileLine(Tile from, Tile to);
Stroke connectorStroke(Tile from, Tile to, Dir dir);
Stroke wallStroke(Tile from, Tile to, Dir dir);
Stroke strokeOf(Kind kind, Tile from, Tile to, Dir dir);
Input mergeInput(Input pending, Input next);
Input withoutActions(Input input);

} // namespace ley
