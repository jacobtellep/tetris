# tetris

A fully playable, terminal-based Tetris clone written in C using ncurses. Built entirely in a single [Claude Dispatch](https://claude.ai) session using [Claude Code](https://github.com/anthropics/claude-code).

```
+--------------------+  NEXT:
|                    |  [][]
|                    |  [][]
|      []            |
|      [][]          |  SCORE
|    [][]            |  3400
|                    |
|                    |  LEVEL
|                    |  2
|                    |
|                    |  LINES
|                    |  14
|          ::        |
|        ::[][]      |  CONTROLS
|    [][][][]        |  ← →  move
|  [][][][]          |  ↑    rotate
|    [][]  [][]      |  ↓    soft drop
|  [][][]  [][]      |  SPC  hard drop
|[][][][][][][][][]  |  P    pause
|  [][][][][][][]    |  Q    quit
+--------------------+
```

## Requirements

- C compiler (GCC or Clang)
- `make`
- `ncurses` library
  - **macOS (Homebrew):** `brew install ncurses`
  - **Debian/Ubuntu:** `sudo apt install libncurses-dev`
  - **Fedora/RHEL:** `sudo dnf install ncurses-devel`

## Build & Run

```bash
# Clone the repo
git clone https://github.com/jacobtellep/tetris.git
cd tetris

# Build
make

# Run
./tetris

# Or build and run in one step
make run

# Clean build artifacts
make clean
```

> **Note:** On Apple Silicon Macs the Makefile automatically detects and uses Homebrew's ncurses (`/opt/homebrew/opt/ncurses`). On Linux or Intel Macs it falls back to the system ncurses via `pkg-config`.

## Controls

| Key | Action |
|-----|--------|
| `←` / `→` | Move piece left / right |
| `↑` | Rotate clockwise |
| `Z` | Rotate counter-clockwise |
| `↓` | Soft drop (1 pt per row) |
| `Space` | Hard drop (2 pts per row) |
| `P` | Pause / resume |
| `Q` | Quit |

## Features

- **All 7 standard tetrominoes** — I, O, T, S, Z, J, L with correct spawn orientations
- **Full rotation system** — clockwise and counter-clockwise with wall-kick offsets (±1, ±2 columns)
- **Ghost piece** — dimmed shadow shows exactly where the piece will land
- **Next-piece preview** — always know what's coming
- **Line clearing** — complete rows are removed and the board compacts downward
- **Scoring** — standard Tetris line-clear points multiplied by level:
  - Single: 100 × level
  - Double: 300 × level
  - Triple: 500 × level
  - Tetris (4 lines): 800 × level
  - Soft drop: 1 pt / row
  - Hard drop: 2 pts / row
- **Levels & increasing speed** — level increases every 10 lines; gravity interval drops from 800 ms down to a 50 ms floor
- **Game over detection** — triggered when a newly spawned piece collides at the spawn position
- **Pause / resume** — gravity timer resets on resume so the piece doesn't immediately drop
- **Terminal size guard** — displays a warning if the terminal is smaller than 24 × 50

## Project Structure

```
tetris/
├── Makefile          — build rules; auto-detects Homebrew vs system ncurses
└── src/
    ├── main.c        — entry point and game loop
    ├── pieces.h/.c   — tetromino definitions: all 7 pieces × 4 rotations (4×4 bit grids)
    ├── game.h/.c     — game state, collision detection, gravity, scoring, line clearing
    ├── render.h/.c   — ncurses rendering: board, ghost piece, HUD, overlays
    └── input.h/.c    — keyboard input dispatch
```

### Architecture

The game loop runs at ~20 fps driven by a 50 ms `getch()` timeout. Gravity is wall-clock based (independent of frame rate) — each frame checks whether the configured interval has elapsed and drops the piece if so. This keeps input responsive at all speed levels.

```
main()
 └─ loop (50 ms tick):
      input_handle()       ← getch(); dispatch to game_try_move / rotate / drop
      game_tick_gravity()  ← wall-clock check; auto-drop if interval elapsed
                              └─ on land: lock piece → clear lines → spawn next
      render_frame()       ← erase, draw board / ghost / active piece / HUD, refresh
```

## License

MIT
