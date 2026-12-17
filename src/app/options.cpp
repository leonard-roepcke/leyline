#include <algorithm>
#include <cstdlib>

#include "app/game.hpp"

namespace ley {

static std::optional<Difficulty> parseDifficulty(const std::string& name) {
    if (name == "easy") {
        return Difficulty::Easy;
    }
    if (name == "normal") {
        return Difficulty::Normal;
    }
    if (name == "hard") {
        return Difficulty::Hard;
    }
    return std::nullopt;
}

static MenuItem parseHover(const std::string& name) {
    if (name == "continue") {
        return MenuItem::Continue;
    }
    if (name == "quit") {
        return MenuItem::Quit;
    }
    const std::optional<Difficulty> difficulty = parseDifficulty(name);
    return difficulty ? difficultyItem(*difficulty) : MenuItem::None;
}

static int toInt(const char* text) {
    return static_cast<int>(std::strtol(text, nullptr, 10));
}

static Options parseFlag(Options options, const std::string& arg) {
    if (arg == "--hidden") {
        options.hidden = true;
    } else if (arg == "--demo") {
        options.demo = true;
    } else if (arg == "--title") {
        options.title = true;
    } else if (arg == "--dead") {
        options.dead = true;
    } else if (arg == "--gameover") {
        options.gameOver = true;
    }
    return options;
}

static Options parseValue(Options options, const std::string& arg, const char* value) {
    if (arg == "--snapshot") {
        options.snapshot = value;
    } else if (arg == "--ticks") {
        options.ticks = toInt(value);
    } else if (arg == "--seed") {
        options.seed = std::strtoull(value, nullptr, 10);
    } else if (arg == "--frames") {
        options.frames = std::max(1, toInt(value));
    } else if (arg == "--zoom") {
        options.zoom = std::strtof(value, nullptr);
    } else if (arg == "--ghost") {
        options.ghost = toInt(value);
    } else if (arg == "--dead-ticks") {
        options.deadTicks = toInt(value);
    } else if (arg == "--hp") {
        options.hp = std::strtof(value, nullptr);
    } else if (arg == "--difficulty") {
        options.difficulty = parseDifficulty(value);
    } else if (arg == "--speed") {
        options.speed = toInt(value);
    } else if (arg == "--hover-slot") {
        options.hoverSlot = toInt(value);
    } else if (arg == "--hover") {
        options.hover = parseHover(value);
    }
    return options;
}

static bool takesValue(const std::string& arg) {
    constexpr const char* names[] = {"--snapshot",   "--ticks", "--seed",       "--frames",
                                     "--zoom",       "--ghost", "--dead-ticks", "--hp",
                                     "--difficulty", "--hover", "--speed",      "--hover-slot"};
    return std::ranges::any_of(names, [&arg](const char* name) { return arg == name; });
}

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (takesValue(arg) && i + 1 < argc) {
            options = parseValue(std::move(options), arg, argv[++i]);
        } else {
            options = parseFlag(std::move(options), arg);
        }
    }
    return options;
}

} // namespace ley
