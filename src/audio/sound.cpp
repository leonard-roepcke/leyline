#include "audio/sound.hpp"

#include <algorithm>
#include <cmath>

#include "core/random.hpp"

namespace ley {

static constexpr int sampleRate = 22050;
static constexpr float tau = 6.2831853F;

static std::int16_t toSample(float value) {
    return static_cast<std::int16_t>(std::clamp(value, -1.0F, 1.0F) * 32000.0F);
}

std::vector<std::int16_t> synthesize(const std::vector<ToneSpec>& tones, int rate) {
    std::vector<std::int16_t> samples;
    std::uint64_t counter = 0;
    for (const ToneSpec& tone : tones) {
        const int frames = static_cast<int>(tone.seconds * static_cast<float>(rate));
        float phase = 0.0F;
        for (int i = 0; i < frames; ++i) {
            const float progress = static_cast<float>(i) / static_cast<float>(frames);
            const float hz = tone.startHz + (tone.endHz - tone.startHz) * progress;
            phase += tau * hz / static_cast<float>(rate);
            const float attack = std::min(1.0F, progress * 40.0F);
            const float envelope = attack * std::pow(1.0F - progress, 2.0F);
            const float noise =
                unitHash(3, static_cast<std::int64_t>(counter++), 0, 0) * 2.0F - 1.0F;
            const float wave = std::sin(phase) * (1.0F - tone.noise) + noise * tone.noise;
            samples.push_back(toSample(wave * envelope * tone.volume));
        }
    }
    return samples;
}

std::vector<std::int16_t> synthesizeDrone(int rate, float seconds) {
    const int frames = static_cast<int>(seconds * static_cast<float>(rate));
    std::vector<std::int16_t> samples;
    for (int i = 0; i < frames; ++i) {
        const float time = static_cast<float>(i) / static_cast<float>(rate);
        const float swell = 0.6F + 0.4F * std::sin(tau * time / seconds);
        const float value = std::sin(tau * 55.0F * time) * 0.5F +
                            std::sin(tau * 82.5F * time) * 0.3F +
                            std::sin(tau * 110.0F * time) * 0.15F * swell;
        samples.push_back(toSample(value * 0.35F * swell));
    }
    return samples;
}

static Sound toSound(std::vector<std::int16_t> samples) {
    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(samples.size());
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples.data();
    return LoadSoundFromWave(wave);
}

std::vector<ToneSpec> tonesFor(EventKind kind) {
    switch (kind) {
    case EventKind::Placed:
        return {{660, 880, 0.06F, 0.0F, 0.25F}};
    case EventKind::Removed:
        return {{440, 220, 0.08F, 0.1F, 0.25F}};
    case EventKind::Discovered:
        return {{523, 523, 0.12F, 0, 0.3F}, {659, 659, 0.12F, 0, 0.3F}, {784, 784, 0.3F, 0, 0.3F}};
    case EventKind::Shot:
        return {{900, 300, 0.12F, 0.35F, 0.18F}};
    case EventKind::Killed:
        return {{160, 50, 0.3F, 0.3F, 0.4F}};
    case EventKind::Destroyed:
        return {{120, 60, 0.35F, 0.7F, 0.4F}};
    case EventKind::Pulse:
        return {{55, 32, 1.8F, 0.15F, 0.7F}};
    case EventKind::Grew:
        return {{300, 520, 0.16F, 0.05F, 0.25F}};
    case EventKind::PlayerDied:
        return {{220, 110, 0.5F, 0.2F, 0.4F}, {110, 40, 1.2F, 0.3F, 0.4F}};
    case EventKind::Respawned:
        return {{392, 392, 0.15F, 0, 0.3F}, {523, 523, 0.15F, 0, 0.3F}, {784, 1046, 0.4F, 0, 0.3F}};
    case EventKind::Teleported:
        return {{200, 1400, 0.7F, 0.1F, 0.35F}};
    case EventKind::Chipped:
        return {{180, 90, 0.07F, 0.6F, 0.12F}};
    case EventKind::Earned:
        return {{1568, 1568, 0.05F, 0, 0.1F}, {2093, 2093, 0.16F, 0, 0.08F}};
    case EventKind::LevelUp:
        return {{523, 523, 0.09F, 0, 0.3F},
                {659, 659, 0.09F, 0, 0.3F},
                {784, 784, 0.09F, 0, 0.3F},
                {1046, 1046, 0.5F, 0, 0.32F},
                {523, 1046, 0.7F, 0.02F, 0.22F}};
    case EventKind::HeartShattered:
        return {{300, 60, 0.9F, 0.4F, 0.45F}, {150, 40, 1.4F, 0.3F, 0.35F}};
    case EventKind::GameOver:
        return {{196, 98, 1.2F, 0.1F, 0.4F}, {147, 49, 2.0F, 0.2F, 0.35F}};
    case EventKind::Researched:
        return {
            {523, 523, 0.09F, 0, 0.3F}, {784, 784, 0.09F, 0, 0.3F}, {1046, 1046, 0.5F, 0, 0.32F}};
    case EventKind::HeartFormed:
        return {{98, 196, 0.6F, 0.05F, 0.4F},
                {392, 392, 0.12F, 0, 0.3F},
                {494, 494, 0.12F, 0, 0.3F},
                {587, 587, 0.12F, 0, 0.3F},
                {784, 784, 0.8F, 0, 0.32F}};
    }
    return {};
}

int soundCooldown(EventKind kind) {
    return kind == EventKind::Earned ? 18 : 4;
}

SoundBank loadSounds() {
    SoundBank bank;
    if (!IsAudioDeviceReady()) {
        return bank;
    }
    for (int i = 0; i < eventKinds; ++i) {
        bank.effects[static_cast<std::size_t>(i)] =
            toSound(synthesize(tonesFor(static_cast<EventKind>(i)), sampleRate));
    }
    bank.drone = toSound(synthesizeDrone(sampleRate, 8.0F));
    bank.ready = true;
    return bank;
}

void unloadSounds(const SoundBank& bank) {
    if (!bank.ready) {
        return;
    }
    for (const Sound& sound : bank.effects) {
        UnloadSound(sound);
    }
    UnloadSound(bank.drone);
}

SoundBank playEvents(SoundBank bank, const World& world) {
    if (!bank.ready) {
        return bank;
    }
    for (int& wait : bank.cooldown) {
        wait = std::max(0, wait - 1);
    }
    for (const Event& event : world.events) {
        const auto index = static_cast<std::size_t>(event.kind);
        if (bank.cooldown[index] > 0) {
            continue;
        }
        const float dist = distance(event.pos, world.player);
        const float volume = std::clamp(1.0F - dist / 30.0F, 0.0F, 1.0F);
        SetSoundVolume(bank.effects[index], volume);
        SetSoundPitch(bank.effects[index],
                      0.9F + unitHash(5, world.tick, static_cast<int>(index), 0) * 0.2F);
        PlaySound(bank.effects[index]);
        bank.cooldown[index] = soundCooldown(event.kind);
    }
    const float tension = 1.0F - std::min(1.0F, static_cast<float>(ticksToPulse(world)) / 1200.0F);
    SetSoundPitch(bank.drone, 1.0F + tension * 0.12F);
    SetSoundVolume(bank.drone, 0.35F + tension * 0.4F);
    if (!IsSoundPlaying(bank.drone)) {
        PlaySound(bank.drone);
    }
    return bank;
}

} // namespace ley
