---
name: snapshot
description: Visually check Leyline's rendering without opening a visible window. Use after any change to src/render, src/app or the look of the game.
---

1. `cmake --build build/release`
2. `./build/release/leyline --snapshot /tmp/leyline.png --demo --seed 3 --ticks 420` (add `--forge` to render the rune forge).
3. Read the PNG and check: leylines thin and connected, paths visible, orbs glowing, beams on towers, HUD icons crisp, no text anywhere.

The window is created hidden (`FLAG_WINDOW_HIDDEN`), so this never takes focus or shows anything on the desktop.

To smoke-test the real game loop (input, saving, loading) without a visible window or sound:
`XDG_DATA_HOME=/tmp/leyline-smoke ./build/release/leyline --hidden --frames 300 --seed 5`, then run it again to check the save loads.
