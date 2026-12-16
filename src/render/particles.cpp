#include "render/particles.hpp"

#include <algorithm>
#include <cmath>

#include "core/random.hpp"
#include "render/palette.hpp"
#include "render/scene.hpp"

namespace ley {

struct Burst {
    int count;
    float speed;
    float life;
    Color color;
};

static Burst burstFor(const Event& event) {
    switch (event.kind) {
    case EventKind::Shot:
        return {6, 40, 0.3F, elementColor(event.element)};
    case EventKind::Killed:
        return {24, 90, 0.9F, {180, 80, 255, 255}};
    case EventKind::Destroyed:
        return {20, 70, 0.8F, {255, 59, 92, 255}};
    case EventKind::Discovered:
        return {40, 120, 1.4F, {200, 170, 255, 255}};
    case EventKind::Grew:
        return {12, 40, 0.8F, elementColor(Element::Life)};
    case EventKind::PlayerDied:
        return {60, 140, 1.6F, {255, 255, 255, 255}};
    case EventKind::Respawned:
        return {50, 110, 1.2F, {255, 226, 150, 255}};
    case EventKind::Teleported:
        return {50, 160, 1.2F, elementColor(Element::Air)};
    case EventKind::Chipped:
        return {7, 55, 0.5F, {196, 186, 240, 255}};
    case EventKind::Placed:
        return {6, 30, 0.35F, elementColor(Element::Raw)};
    default:
        return {0, 0, 0, BLANK};
    }
}

Particles spawnParticles(Particles particles, const std::vector<Event>& events) {
    for (const Event& event : events) {
        const Burst burst = burstFor(event);
        for (int i = 0; i < burst.count; ++i) {
            particles.counter += 1;
            const auto salt = static_cast<std::int64_t>(particles.counter);
            const float angle = unitHash(9, salt, i, 1) * 6.2831853F;
            const float speed = burst.speed * (0.3F + unitHash(9, salt, i, 2));
            const float life = burst.life * (0.5F + unitHash(9, salt, i, 3) * 0.5F);
            particles.items.push_back({toPx(event.pos),
                                       {std::cos(angle) * speed, std::sin(angle) * speed},
                                       burst.color,
                                       life,
                                       life,
                                       1.5F + unitHash(9, salt, i, 4) * 2.0F});
        }
    }
    return particles;
}

Particles updateParticles(Particles particles, float dt) {
    for (Particle& particle : particles.items) {
        particle.pos.x += particle.vel.x * dt;
        particle.pos.y += particle.vel.y * dt;
        particle.vel.x *= 0.94F;
        particle.vel.y *= 0.94F;
        particle.life -= dt;
    }
    std::erase_if(particles.items, [](const Particle& particle) { return particle.life <= 0.0F; });
    return particles;
}

void drawParticles(const Particles& particles) {
    for (const Particle& particle : particles.items) {
        const float alpha = std::clamp(particle.life / particle.maxLife, 0.0F, 1.0F);
        DrawCircleV(particle.pos, particle.size, fade(particle.color, alpha));
    }
}

} // namespace ley
