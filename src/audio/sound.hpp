#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <raylib.h>

#include "core/world.hpp"

namespace ley {

inline constexpr int eventKinds = 15;
static_assert(eventKinds == static_cast<int>(EventKind::HeartFormed) + 1);

struct ToneSpec {
    float startHz;
    float endHz;
    float seconds;
    float noise;
    float volume;
};

std::vector<std::int16_t> synthesize(const std::vector<ToneSpec>& tones, int sampleRate);
std::vector<std::int16_t> synthesizeDrone(int sampleRate, float seconds);
std::vector<ToneSpec> tonesFor(EventKind kind);
int soundCooldown(EventKind kind);

struct SoundBank {
    std::array<Sound, eventKinds> effects{};
    std::array<int, eventKinds> cooldown{};
    Sound drone{};
    bool ready = false;
};

SoundBank loadSounds();
void unloadSounds(const SoundBank& bank);
SoundBank playEvents(SoundBank bank, const World& world);

} // namespace ley
