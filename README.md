# Leyline

An arcane factory game. You wake on a dark island in the void. Tap leylines with wells, send mana orbs along rune paths, and shape them with glyphs you compose from runes. Feed towers and raise walls to hold back the darkness, light beacons to push it away, grow land to cross the void, and charge portals to reach new islands.

There is no text in the game. Everything is learned by experimenting.

![Title screen](docs/title.png)

![Leyline](docs/screenshot.png)

## Title screen

Three shadow buttons start a new world: one shadow is easy, two are normal, three are hard. Starting a new world overwrites the save. The portal with the play triangle continues the saved world; its badge shows the save's difficulty. The cross in the corner quits.

## The Heart

The big golden crystal heart is the core of your base. It beats slowly, and one ring orbits it for every level it has reached. Feed it orbs along paths: it swallows them one at a time in a spiral, flashes in the orb's colour, and gold sparks fly from it to the essence counter.

Above the heart floats what it wants right now: the element's rune (compound elements show the runes of both parts) inside a ring that fills with every matching orb delivered. Matching orbs glow brighter on their way in and are worth double. When the ring is full the heart levels up in a golden nova, heals completely, pays a bonus and asks for something new. The same badge sits next to the essence counter at the top of the screen.

Shadows can crack the heart. If it breaks, a ghostly outline stays behind and a golden ring around it fills; when the ring closes (twenty seconds) the heart re-forms nearby, half healed, and its current request starts over.

## Essence

Essence is the only currency, shown as gold digits next to a gold crystal at the top of the screen. The counter jumps when you earn and drains when you spend. You earn it by feeding the heart, by levelling it up and from every shadow a tower destroys (a small gold burst flies from the shadow to the counter). Removing a structure refunds half its cost.

| Structure | Cost | Unlocked at heart level |
| --- | --- | --- |
| Path | 1 | 1 |
| Wall | 3 | 1 |
| Well | 20 | 1 |
| Glyph | 25 | 1 |
| Tower | 35 | 1 |
| Beacon | 45 | 1 |
| Grower | 60 | 2 |
| Portal | 120 | 3 |

Each hotbar slot shows its cost as gold digits. A slot you cannot afford dims and shows a small red lock; a slot that needs a stronger heart shows a heart with one dot per required level. The placement ghost turns red when the spot is invalid and shows a crossed-out crystal when you lack essence.

## Elemental leylines

Every leyline carries one element and glows in its colour: fire lines flicker and throw embers upward, water lines ripple, earth lines are thick and pulse slowly and heavily, air lines are thin with fast streaks. Wells produce orbs of their leyline's element. Where two elements touch, a leyline node shows a slowly turning sigil in both colours: a well built on a node alternates between both elements and works faster. The minimap shows leylines in their element colours and the heart as a gold dot.

Towers standing on a leyline slowly make their own ammunition of that element; the arc under the tower fills in the leyline's colour until the next shot is ready.

## Regeneration and walls

The heart and beacons shelter everything close to them. Damaged structures in that light heal over time and give off small rising green-gold motes while they do. Walls are cheap, sturdy blocks that shadows must bite through before they can reach what is behind them.

## Health and respawn

The heart gem next to the hotbar and the arc around the mage show health; the screen edge pulses red when you are hurt. Shadows hunt a mage who comes close. When the mage dies, the world keeps running in grey while the soul rises; after two seconds the golden ring around the flame is full, and clicking it (or `Enter`) relights the mage at the nearest beacon in a burst of light.

## Controls

| Input | Action |
| --- | --- |
| `WASD` / arrows | Walk |
| `1`–`9`, `0` / click hotbar | Take path, well, tower, beacon, grower, portal, glyph A–C, wall into your hand (again: empty hand) |
| Left mouse | Place what is in your hand |
| Left mouse (drag) | Draw a line of paths or walls that follow the drag, corners included |
| Right mouse (hold / drag) | Remove |
| `Q` | Pipette: pick the structure under the cursor, with its direction and glyph |
| `X` / `Esc` | Empty your hand (`Esc` closes the forge first, then empties the hand, then saves and returns to the title screen) |
| `R` / `Shift+R` | Rotate clockwise / counter-clockwise |
| `E` / `Tab` | Open or close the rune forge |
| Mouse wheel | Zoom |
| `Space` / click the clock icon | Pause / resume (clicking cycles pause, 1x, 2x, 4x); building, the forge and the camera still work while paused |
| `+` / `-` | Speed up / slow down time (1x, 2x, 4x) |
| `F` | Toggle between 1x and 4x speed |
| `Enter` / click the flame | Respawn when the ring is full |
| `F5` / `F9` | Save / load (autosaves every minute, on exit and when returning to the title) |

On the title screen: click a button, or pick with `1`–`3` / arrow keys and confirm with `Enter`.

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

Headless screenshot of a demo base: `./build/leyline --snapshot out.png --demo --ticks 420 [--forge] [--seed N] [--frames N] [--zoom F] [--ghost SLOT] [--hp F] [--dead] [--dead-ticks N] [--speed 0|1|2|4]` (`--frames` also logs the average frame time; `--dead` shows the respawn screen). Title screen: `./build/leyline --snapshot title.png --title [--hover easy|normal|hard|continue|quit]`.

`--difficulty easy|normal|hard` skips the title screen and starts a new world (also for `--hidden` smoke tests).

## Architecture

- `src/core`: the pure, deterministic simulation (`World step(World, Input)`), with no raylib.
- `src/io`: binary save format.
- `src/render`, `src/audio`, `src/app`: raylib drawing with a bloom shader, synthesized sound, and input.
- `tests`: doctest unit and headless simulation tests.
