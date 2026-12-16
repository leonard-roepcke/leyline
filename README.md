# Leyline

An arcane factory game. You wake on a dark island in the void. Tap leylines with wells, send mana orbs along rune paths, and shape them with glyphs you compose from runes. Feed towers and raise walls to hold back the darkness, light beacons to push it away, grow land to cross the void, and charge portals to reach new islands.

There is no text in the game. Everything is learned by experimenting.

![Leyline](docs/screenshot.png)

## Controls

| Input | Action |
| --- | --- |
| `WASD` / arrows | Walk |
| `1`–`9`, `0` / click hotbar | Take path, well, tower, beacon, grower, portal, glyph A–C, wall into your hand (again: empty hand) |
| Left mouse | Place what is in your hand |
| Left mouse (drag) | Draw a line of paths or walls that follow the drag, corners included |
| Right mouse (hold / drag) | Remove |
| `Q` | Pipette: pick the structure under the cursor, with its direction and glyph |
| `X` / `Esc` | Empty your hand (`Esc` closes the forge first) |
| `R` / `Shift+R` | Rotate clockwise / counter-clockwise |
| `E` / `Tab` | Open or close the rune forge |
| Mouse wheel | Zoom |
| `F5` / `F9` | Save / load (autosaves every minute and on exit) |

## Update

`./update.sh` pulls the latest version, builds it, runs the tests and links `~/.local/bin/leyline`, so afterwards you can start the game with `leyline`.

## Build

Requires CMake 3.24+ and a C++20 compiler. raylib and doctest are fetched automatically.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build
./build/leyline
```

Linux needs the X11/GL dev packages (`libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev`).

Headless screenshot of a demo base: `./build/leyline --snapshot out.png --demo --ticks 420 [--forge] [--seed N] [--frames N] [--zoom F] [--ghost SLOT]` (`--frames` also logs the average frame time).

## Architecture

- `src/core`: the pure, deterministic simulation (`World step(World, Input)`), with no raylib.
- `src/io`: binary save format.
- `src/render`, `src/audio`, `src/app`: raylib drawing with a bloom shader, synthesized sound, and input.
- `tests`: doctest unit and headless simulation tests.
