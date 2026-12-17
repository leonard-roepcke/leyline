#pragma once

#include "core/world.hpp"

namespace ley {

World applyInput(World world, const Input& input);
World discoverRelics(World world);
World runWells(World world);
World moveOrbs(World world);
World runGlyphs(World world);
World emitOutputs(World world, Kind kind);
World runProcessors(World world);
World runConsumers(World world);
World runMints(World world);
World runLabs(World world);
World shatterHeart(World world, Tile tile);
World runHeart(World world);
World runRegeneration(World world);
World runTowers(World world);
World runDarkness(World world);
World moveCreatures(World world);
World ageBeams(World world);
World updatePlayer(World world);

CreatureKind waveMember(int wave, int index, Difficulty difficulty = Difficulty::Normal);
int waveSize(int wave, Difficulty difficulty);
float waveHp(int wave, Difficulty difficulty);

int inputCapacity(Kind kind);
Knowledge learn(Knowledge knowledge, Relic relic);
World removeStructure(World world, Tile tile, EventKind kind);

} // namespace ley
