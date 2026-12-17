#include "render/fx.hpp"

#include <algorithm>
#include <cmath>

namespace ley {

float flourishDuration(FlourishKind kind) {
    switch (kind) {
    case FlourishKind::Nova:
        return 2.2F;
    case FlourishKind::Bounty:
        return 1.3F;
    case FlourishKind::Unlock:
        return 2.6F;
    case FlourishKind::Shatter:
        return 1.8F;
    default:
        return 1.2F;
    }
}

static std::optional<FlourishKind> flourishFor(EventKind kind) {
    switch (kind) {
    case EventKind::Researched:
        return FlourishKind::Unlock;
    case EventKind::HeartShattered:
        return FlourishKind::Shatter;
    case EventKind::LevelUp:
    case EventKind::HeartFormed:
        return FlourishKind::Nova;
    case EventKind::Earned:
        return FlourishKind::Digest;
    case EventKind::Killed:
        return FlourishKind::Bounty;
    default:
        return std::nullopt;
    }
}

Flourishes spawnFlourishes(Flourishes fx, const std::vector<Event>& events) {
    for (const Event& event : events) {
        const std::optional<FlourishKind> kind = flourishFor(event.kind);
        if (kind) {
            fx.items.push_back({*kind, event.pos, event.element, 0.0F, event.value});
        }
    }
    return fx;
}

Flourishes ageFlourishes(Flourishes fx, float dt) {
    for (Flourish& item : fx.items) {
        item.age += dt;
    }
    std::erase_if(fx.items,
                  [](const Flourish& item) { return item.age >= flourishDuration(item.kind); });
    return fx;
}

float shakeStrength(const Flourishes& fx) {
    float strength = 0.0F;
    for (const Flourish& item : fx.items) {
        if (item.kind != FlourishKind::Shatter) {
            continue;
        }
        const float rest = std::max(0.0F, 1.0F - item.age / 0.9F);
        strength = std::max(strength, rest * rest * 14.0F);
    }
    return strength;
}

MachineCycle machineCycle(const Structure& structure) {
    const bool working = structure.timer > 0;
    const float progress = working ? digestProgress(structure.timer, structure.kind) : 1.0F;
    return {progress, working, !working && structure.inputs.empty()};
}

float stampLift(float progress) {
    return std::clamp((progress - 0.06F) / 0.3F, 0.0F, 1.0F);
}

float burstAmount(float progress) {
    const float rest = std::clamp(1.0F - progress / 0.25F, 0.0F, 1.0F);
    return rest * rest;
}

int filledShards(const World& world) {
    return std::clamp(world.heartShards, 0, maxHeartShards(world.difficulty));
}

float gameOverProgress(float age) {
    return std::clamp(age / 3.0F, 0.0F, 1.0F);
}

Counter startCounter(int value) {
    return {static_cast<float>(value), 0.0F, 0.0F, value};
}

Counter followCounter(Counter counter, int value, float dt) {
    if (value > counter.last) {
        counter.bump = 1.0F;
    }
    if (value < counter.last) {
        counter.drain = 1.0F;
    }
    counter.last = value;
    const auto target = static_cast<float>(value);
    counter.shown += (target - counter.shown) * std::min(1.0F, dt * 7.0F);
    if (std::abs(target - counter.shown) < 0.5F) {
        counter.shown = target;
    }
    counter.bump = std::max(0.0F, counter.bump - dt * 3.0F);
    counter.drain = std::max(0.0F, counter.drain - dt * 2.5F);
    return counter;
}

int shownValue(const Counter& counter) {
    return std::max(0, static_cast<int>(std::lround(counter.shown)));
}

std::vector<int> digitsOf(int value) {
    std::vector<int> digits;
    int rest = std::max(0, value);
    do {
        digits.push_back(rest % 10);
        rest /= 10;
    } while (rest > 0);
    std::ranges::reverse(digits);
    return digits;
}

unsigned segmentMask(int digit) {
    constexpr unsigned masks[] = {0x3FU, 0x06U, 0x5BU, 0x4FU, 0x66U,
                                  0x6DU, 0x7DU, 0x07U, 0x7FU, 0x6FU};
    return digit >= 0 && digit <= 9 ? masks[digit] : 0U;
}

bool segmentLit(int digit, int segment) {
    if (segment < 0 || segment >= 7) {
        return false;
    }
    return ((segmentMask(digit) >> static_cast<unsigned>(segment)) & 1U) != 0U;
}

float digitsWidth(int count, float height) {
    const float width = height * 0.5F;
    const float gap = height * 0.22F;
    return count <= 0 ? 0.0F
                      : static_cast<float>(count) * width + static_cast<float>(count - 1) * gap;
}

static float beatPulse(float phase) {
    if (phase < 0.0F) {
        return 0.0F;
    }
    const float fall = std::max(0.0F, 1.0F - phase / 0.2F);
    const float rise = std::min(1.0F, phase / 0.04F);
    return rise * fall * fall;
}

float heartbeat(float time) {
    constexpr float period = 1.3F;
    const float phase = std::fmod(std::max(time, 0.0F), period);
    return std::max(beatPulse(phase), 0.65F * beatPulse(phase - 0.24F));
}

int orbitRings(int level) {
    return std::clamp(level, 1, 6);
}

float reformProgress(int heartTimer) {
    return std::clamp(static_cast<float>(heartTimer) / heartReformTicks, 0.0F, 1.0F);
}

float demandProgress(const Demand& demand) {
    if (demand.needed <= 0) {
        return 0.0F;
    }
    return std::clamp(static_cast<float>(demand.delivered) / static_cast<float>(demand.needed),
                      0.0F, 1.0F);
}

float digestProgress(int timer, Kind kind) {
    const auto total = static_cast<float>(digestTicks(kind));
    return std::clamp(1.0F - static_cast<float>(timer) / total, 0.0F, 1.0F);
}

std::pair<Element, Element> elementParts(Element element) {
    using enum Element;
    constexpr Element bases[] = {Fire, Water, Earth, Air};
    for (const Element first : bases) {
        for (const Element second : bases) {
            if (first != second && react(first, second) == element) {
                return {first, second};
            }
        }
    }
    return {element, element};
}

float sparkProgress(float age, int index) {
    const float start = 0.12F + static_cast<float>(index) * 0.05F;
    const float linear = std::clamp((age - start) / sparkFlight, 0.0F, 1.0F);
    return linear * linear * (3.0F - 2.0F * linear);
}

Vec sparkPoint(Vec from, Vec to, float progress, float bend) {
    const float dx = to.px - from.px;
    const float dy = to.py - from.py;
    const Vec control{from.px + dx * 0.5F - dy * bend, from.py + dy * 0.5F + dx * bend};
    const float rest = 1.0F - progress;
    return {
        rest * rest * from.px + 2.0F * rest * progress * control.px + progress * progress * to.px,
        rest * rest * from.py + 2.0F * rest * progress * control.py + progress * progress * to.py};
}

} // namespace ley
