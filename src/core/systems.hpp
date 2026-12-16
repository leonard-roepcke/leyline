#pragma once

#include "core/world.hpp"

namespace ley {

World applyInput(World world, const Input& input);
World discoverRelics(World world);
World runWells(World world);
World moveOrbs(World world);
World runGlyphs(World world);
World runConsumers(World world);
World runTowers(World world);
World runDarkness(World world);
World moveCreatures(World world);
World ageBeams(World world);

int inputCapacity(Kind kind);
Knowledge learn(Knowledge knowledge, Relic relic);
World removeStructure(World world, Tile tile, EventKind kind);

} // namespace ley
