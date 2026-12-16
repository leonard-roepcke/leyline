#pragma once

#include <cstdint>
#include <vector>

#include <raylib.h>

#include "core/world.hpp"

namespace ley {

struct Particle {
    Vector2 pos;
    Vector2 vel;
    Color color;
    float life;
    float maxLife;
    float size;
};

struct Particles {
    std::vector<Particle> items;
    std::uint64_t counter = 0;
};

Particles spawnParticles(Particles particles, const std::vector<Event>& events);
Particles updateParticles(Particles particles, float dt);
void drawParticles(const Particles& particles);

} // namespace ley
