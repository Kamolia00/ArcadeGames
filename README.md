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
| **Space Invaders** | Solo and local 2-player Co-op, 5-level campaign with a boss, random power-ups and in-memory high scores |

### Space Invaders

Choose **Solo** or **Co-op (2 Players)** and pick a ship colour (GREEN, RED, BLUE or DARKGREEN) for each pilot. Player 1 uses your login name automatically; local Player 2 is called `Player 2`. Both modes fight through five levels:

| Level | Challenge |
|-------|-----------|
| 1 | 3 shields, aliens hold position |
| 2 | 2 shields, aliens hold position |
| 3 | 1 shield, armoured aliens, slower formation starts moving |
| 4 | No shields, 6 rows and tougher armoured aliens |
| 5 | Boss fight that keeps spawning escort minions, with spread shots |

Destroyed aliens can drop timed power-ups: **2X** damage, **2B** double shot, or **>>** speed boost. When you are down to your last life, a **1UP** capsule drops to give you an extra ship. In levels 4 and 5, once the bunker shields are down, a **SH** shield capsule spawns and grants a temporary force field. Mystery ships are worth 500 points and always drop a power-up.

#### Co-op rules

- Both ships share one score; the team entry on the high-score board is stored as `Pilot1 & Pilot2`.
- Each pilot has their own lives, shields and power-up timers. Power-ups are first-come, first-served.
- If a pilot runs out of lives, a **REV** capsule drops. The surviving pilot can catch it to revive their partner with 1 life (the revived pilot gets a short invulnerability window).
- More **REV** capsules keep dropping every few seconds while a pilot is down, including in the next level, so the survivor gets repeated chances to catch one.
- A fallen pilot does **not** come back automatically at the next level; they stay out until a REV capsule is picked up (or a fresh run is started after game over).
- The level only ends in game over when both pilots are out, or when the aliens reach the bottom. Active pilots get their lives reset to 3 at the start of each new level.
- The game is paused for both pilots with `P` and ended with `Esc`.

| Mode | Key | Action |
|------|-----|--------|
| Solo | Left / Right or A / D | Move ship |
| Solo | W or Space | Shoot |
| Co-op Player 1 | A / D | Move ship |
| Co-op Player 1 | W | Shoot |
| Co-op Player 2 | Left / Right | Move ship |
| Co-op Player 2 | Up or Enter | Shoot |
| Both | P | Pause / resume |
| Both | Esc | Back to menu |

### Tetris controls

| Key | Action |
|-----|--------|
| Left / Right or A / D | Move |
| Up or W | Rotate |
| Down or S | Soft drop |
| P | Pause / resume |
| Esc | Back to menu |

## Desktop login (local accounts)

The native Windows GUI build (desktop only, not the web build) shows a **Log In** screen before the arcade menu. Accounts are tracked locally in a plain text file next to `ArcadeGames.exe`:

```text
dist/users.txt
```

One account per line:

```text
username|password
```

- On startup, and again before every login/register attempt, the game reloads `users.txt` from disk.
- A hidden built-in admin account is added automatically to `users.txt` whenever it is missing. It is not shown anywhere in the login UI.
- Existing matching username + password logs in and opens the main menu.
- No match shows **"No account found with that username and password. Please create a new account."**
- Click **Create Account** (or press Tab to move between fields, Enter to submit) to append a new account to `users.txt` and log in immediately.
- Username rules: 3-20 letters, numbers or `_`; case-insensitive. Password rules: 4-32 characters, cannot contain `|`.
- Taking an existing username shows "That username already exists. Please log in instead."
- The signed-in username is shown at the top-right of the main menu.
- Games no longer ask for a username: **every game uses your login name automatically**. In local PvP/Co-op the second player is simply called `Player 2`.

> The local text file stores passwords in plain text as requested; it is only for local desktop login. Web builds skip this file completely and use Firebase instead (see the `firebase-test` branch).

This feature is on the local `local-login-test` branch and has not been pushed/merged into `gui` yet.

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
