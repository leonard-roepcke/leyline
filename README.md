# Leyline

An arcane factory game. You wake on a dark island in the void. Tap leylines with wells, send mana orbs through arcane connectors, and shape them with glyphs you compose from runes. Feed towers and raise walls to hold back the darkness, light beacons to push it away, grow land to cross the void, and charge portals to reach new islands.

There is no text in the game. Everything is learned by experimenting.

![Title screen](docs/title.png)

![Leyline](docs/screenshot.png)

## Title screen

Three shadow buttons start a new world: one shadow is easy, two are normal, three are hard. Starting a new world overwrites the save. The portal with the play triangle continues the saved world; its badge shows the save's difficulty. The cross in the corner quits.

## The Heart

The big golden crystal heart is your life core and the brightest light of your base. It does not eat orbs; it shelters everything around it and is the shadows' first target. You start with a few heart shards (lives): five on easy, three on normal, one on hard. When shadows break the heart it loses a shard, a ghostly outline stays behind and a golden ring fills; after twenty seconds the heart re-forms nearby, half healed. When the last shard breaks, the game is over.

## Leylines

Leylines come in three tiers. Blue lines are common, red lines are rarer and lie further out (one end of the first leyline is always red), and gold lines are very rare and far away. A well on a leyline makes raw mana orbs of its tier: red orbs are three times as strong as blue, gold three times as strong as red. Higher tier wells are a little slower. Towers standing on a leyline slowly make their own ammunition of that tier.

## Essence, mints and research

Essence is the only currency. It comes from **mints**: a mint swallows one orb per second and pays for it by quality (raw 1, element 2, compound 5, times 1 / 4 / 16 for blue / red / gold). If every mint is destroyed, income stops, apart from a small bounty for each shadow a tower destroys. A faint blueprint near the heart shows the first chain to build at the start: a well on a leyline, a short connector and a mint; you start with enough essence for it and one tower.

**Labs** research new buildings. The heart's request (an element and a tier, for example ten red raw orbs or ten blue steam orbs) is shown on the lab; every lab helps. Each finished research unlocks the next buildings, heals the heart and widens its light.

Processing is slow on purpose: one well feeds many processors, so big factories split one stream into many parallel machines.

| Structure | Cost | Research | Role |
| --- | --- | --- | --- |
| Connector | 1 | 1 | Joins everything it touches; orbs flow from producers to whatever needs them and split evenly at junctions |
| Wall | 3 | 1 | Blocks shadows |
| Pylon | 15 | 2 | Cheap light, extends where you can build |
| Well | 20 | 1 | Makes raw orbs of its leyline tier |
| Infuser (fire, water, earth, air) | 25 | 1 | Adds its element to an orb; on another element it makes the compound |
| Tower | 35 | 1 | Shoots shadows with the orbs it gets |
| Mint | 40 | 1 | Turns orbs into essence |
| Beacon | 45 | 1 | Light and healing sanctuary, grows with orbs |
| Combiner | 45 | 3 | Fuses two different elements into their compound |
| Lab | 50 | 1 | Research |
| Grower | 60 | 3 | Turns void into ground |
| Condenser | 70 | 2 | Three orbs of one tier become one orb of the next tier |
| Portal | 120 | 4 | Travel to far islands |

Removing a structure refunds half its cost.

## Regeneration and walls

The heart and beacons shelter everything close to them. Damaged structures in that light heal over time and give off small rising green-gold motes while they do. Walls are cheap, sturdy blocks that shadows must bite through before they can reach what is behind them.

## Health and respawn

The heart gem next to the hotbar and the arc around the mage show health; the screen edge pulses red when you are hurt. Shadows hunt a mage who comes close. When the mage dies, the world keeps running in grey while the soul rises; after two seconds the golden ring around the flame is full, and clicking it (or `Enter`) relights the mage at the nearest beacon in a burst of light.

## Controls

| Input | Action |
| --- | --- |
| `WASD` / arrows | Walk |
| `1`–`9`, `0` / click hotbar | Take path, well, the four infusers, combiner, condenser, mint, lab into your hand; the remaining slots are clicked (again: empty hand) |
| Left mouse | Place what is in your hand |
| Left mouse (drag) | Draw a line of connectors or walls that follow the drag, corners included |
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
