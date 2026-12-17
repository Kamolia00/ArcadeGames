# ArcadeGames

A collection of classic arcade games built with C++ and [raylib](https://www.raylib.com/). Includes Tic-Tac-Toe (XO), Connect 4, Snake, Pong, Tetris, and Space Invaders — each playable via a GUI with player-vs-player and player-vs-AI modes (Tetris and Space Invaders are single-player with high scores).

This is a native desktop app: it runs as a regular Windows executable with no browser or web server required.

## Games

| Game | Modes |
|------|-------|
| **Tic-Tac-Toe (XO)** | PvP, AI (easy / hard) |
| **Connect 4** | PvP, AI (easy / hard) |
| **Snake** | Classic, Timed |
| **Pong** | PvP, vs AI |
| **Tetris** | Single player, in-memory high scores |
| **Space Invaders** | Single-player 5-level campaign with a boss, random power-ups and in-memory high scores |

### Space Invaders

Enter a pilot name, pick a ship colour (GREEN, RED, BLUE or DARKGREEN), then fight through five levels:

| Level | Challenge |
|-------|-----------|
| 1 | 3 shields, aliens hold position |
| 2 | 2 shields, aliens hold position |
| 3 | 1 shield, armoured aliens, slower formation starts moving |
| 4 | No shields, 6 rows and tougher armoured aliens |
| 5 | Boss fight that keeps spawning escort minions, with spread shots |

Destroyed aliens can drop timed power-ups: **2X** damage, **2B** double shot, or **>>** speed boost. When you are down to your last life, a **1UP** capsule drops to give you an extra ship. In levels 4 and 5, once the bunker shields are down, a **SH** shield capsule spawns and grants a temporary force field. Mystery ships are worth 500 points and always drop a power-up.

| Key | Action |
|-----|--------|
| Left / Right or A / D | Move ship |
| W or Space | Shoot |
| P | Pause / resume |
| Esc | Back to menu |

### Tetris controls

| Key | Action |
|-----|--------|
| Left / Right or A / D | Move |
| Up or W | Rotate |
| Down or S | Soft drop |
| P | Pause / resume |
| Esc | Back to menu |

## Requirements

- **C++14** or later
- **CMake** ≥ 4.2
- **MinGW-w64** (or another compatible compiler)
- **raylib 6.0** — download from [raylib releases](https://github.com/raysan5/raylib/releases) and extract to a known path

## Setup

1. **Clone the repository**
   ```bash
   git clone <repo-url>
   cd ArcadeGamesByKamolia
   ```

2. **Set the raylib path**
   Open `CMakeLists.txt` and update the `RAYLIB_DIR` variable to point to your local raylib installation:
   ```cmake
   set(RAYLIB_DIR "D:/raylib-6.0_win64_mingw-w64")
   ```

3. **Build**
   ```bash
   cmake -B cmake-build-release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
   cmake --build cmake-build-release --target ArcadeGames
   ```
   The build is configured for a static Release build, so the exe does not require MinGW/GCC DLLs at runtime.

4. **Run**
   ```bash
   ./dist/ArcadeGames.exe
   ```
   > The executable is written to `dist/` and the `assets` folder is copied next to it automatically. Because the game changes to its own directory at startup, you can launch it from anywhere. Zip `dist/` to distribute the game.

## Project Structure

```
ArcadeGamesByKamolia/
├── main.cpp                  # Entry point — main menu and game launcher
├── CMakeLists.txt            # Build configuration
├── assets/
│   ├── Pictures/             # Game images (Connect 4, XO)
│   ├── space_invaders/       # Space Invaders sprites and retro font
│   └── sounds/               # Sound effects and music
├── xo/                       # Tic-Tac-Toe game logic and menus
├── connect 4/                # Connect 4 game logic and menus
├── snake_game/
│   ├── snake/                # Snake entity and constants
│   └── main_game/            # Snake game loop and menus
├── pong/
│   ├── pong game/            # Pong game logic and ball physics
│   └── menus/                # Pong menus
├── tetris/                   # Tetris game logic, menus and high scores
├── space_invaders/           # Space Invaders gameplay, menus and high scores
├── player stuff/             # Shared player class and input validation
└── dist/                     # Build output: exe + copied assets (generated)
```

## Scripts & Build Targets

| Command | Description |
|---------|-------------|
| `cmake --build <build-dir> --target ArcadeGames` | Build the executable |

A post-build step copies `assets/` into `dist/assets` automatically.

## Environment Variables

No environment variables are required. The raylib path is configured directly in `CMakeLists.txt`.

## Tests

<!-- TODO: No automated tests are currently configured. -->
No automated test suite is present. The project can be verified by building and running the executable manually.

## License

<!-- TODO: Add a project license. -->
Sound assets are provided under their own license — see [`assets/sounds/License.txt`](assets/sounds/License.txt) for details.
