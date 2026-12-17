#include <cstdlib>
#include <fstream>
#include <iterator>

#include "app/app.hpp"
#include "app/flow.hpp"
#include "io/save.hpp"

namespace ley {

static std::filesystem::path dataDirectory() {
    const auto env = [](const char* name) -> std::filesystem::path {
        const char* value = std::getenv(name);
        return value == nullptr ? std::filesystem::path{} : std::filesystem::path{value};
    };
#if defined(_WIN32)
    return env("APPDATA") / "Leyline";
#elif defined(__APPLE__)
    return env("HOME") / "Library" / "Application Support" / "Leyline";
#else
    const std::filesystem::path xdg = env("XDG_DATA_HOME");
    return (xdg.empty() ? env("HOME") / ".local" / "share" : xdg) / "leyline";
#endif
}

std::filesystem::path savePath() {
    return dataDirectory() / "world.ley";
}

bool saveWorld(const World& world, const std::filesystem::path& path) {
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    const std::filesystem::path temporary = path.string() + ".tmp";
    {
        std::ofstream file(temporary, std::ios::binary);
        const std::vector<std::uint8_t> bytes = serialize(world);
        file.write(reinterpret_cast<const char*>(bytes.data()),
                   static_cast<std::streamsize>(bytes.size()));
        if (!file) {
            return false;
        }
    }
    std::filesystem::rename(temporary, path, error);
    return !error;
}

bool persistWorld(const World& world, const std::filesystem::path& path) {
    if (keepsSave(world)) {
        return saveWorld(world, path);
    }
    std::error_code error;
    std::filesystem::remove(path, error);
    return !error;
}

std::optional<World> loadWorld(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return std::nullopt;
    }
    const std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(file),
                                          std::istreambuf_iterator<char>()};
    return deserialize(bytes);
}

} // namespace ley
