# ArcadeGamesByKamolia

A collection of classic arcade games built with C++ and [raylib](https://www.raylib.com/). Includes Tic-Tac-Toe (XO), Connect 4, Snake, Pong, Tetris, and Space Invaders — each playable via a GUI with player-vs-player and player-vs-AI modes (Tetris and Space Invaders are single-player with high scores).

🌐 **Play it online:** [https://arcade-games-black.vercel.app/](https://arcade-games-black.vercel.app/)
💾 **Windows desktop build:** download `ArcadeGames-Windows.zip` from [GitHub Releases](https://github.com/Kamolia00/ArcadeGamesByKamolia/releases).

## Login (web build)

The web build opens a **Log In** screen that is a pixel-exact copy of the desktop GUI login (same raylib pixel font, layout, animated starfield + flying rocket, tabs, inputs, buttons, and **MUTE** button) before the arcade menu and blocks all game input until the player signs in.

- Enter a username and password and press **Log In**.
- If the account exists and the password is correct, the overlay closes and the game unlocks.
- If no matching account exists, it says **"No account found with that username and password. Please create a new account."** and highlights the **Create Account** button.
- Click **Create Account**, pick a username/password (username: 3-20 letters, numbers or `_`; password: at least 6 characters), and the new account is created and logged in automatically.
- Taking an existing username shows "That username already exists. Please log in instead."
- The bottom-left **MUTE / SOUND** button matches the desktop GUI (red **MUTE** when playing, green **SOUND** when muted) and toggles the game music from the login screen too.
- A small **Log Out (username)** button appears at the bottom-right corner of the game canvas (mirroring the bottom-left MUTE button) while signed in, so it never covers the top-right pause buttons or side panels; logging out immediately covers the game with the login screen and reloads smoothly so the starfield/rocket animation keeps its phase without glitching, resetting the game to the main menu.
- There is no built-in admin account in the web build; accounts are only created through the normal Create Account flow.
- Games no longer ask for a username: **every game uses your login name automatically**. In local PvP/Co-op the second player is simply called `Player 2`.

### Phones and tablets (same URL, same hosting)

Phones and touch devices use the exact same deployment and link (`https://arcade-games-black.vercel.app/`) - no separate mobile site or host. `public/web/mobile.js` is loaded by the shell, stays completely inactive on mouse/keyboard PCs, and turns on automatically for touch devices:

- The login screen switches to a responsive DOM form sized for the phone (portrait or landscape, safe-area aware, no zoom on input focus).
- The 1280x720 canvas is fitted to the visual viewport and a rotate-phone hint appears in portrait; rotating to landscape gives the full-size game view.
- On-screen touch controls appear for each game and send real keyboard events to raylib: D-pad + **P**/**ESC** for Snake and Tetris (plus **Enter** for Tetris), **P1 W/S** and **P2 Up/Down** for Pong PvP (**W/S** for Pong vs AI), **P1 A/D/Fire(W)** and **P2 Left/Right/Fire(Up)** for Space Invaders Co-op, and **ESC/Enter** shortcuts for XO/Connect 4. Menus and boards are tapped directly on the canvas.
- Add `?touch=1` to force touch mode on a hybrid device or `?touch=0` to keep desktop mode.

### Hosted Firebase mode (configured)

The web login uses one Firebase project: **Firebase Authentication** for username/password accounts and **Cloud Firestore** for profiles + the global leaderboard.

The hosted build is already wired to Firebase project **`arcadegames-c6e07`**:

- `public/web/firebase-config.js` contains the real Web app config (the login screen shows **FIREBASE CONNECTED**).
- **Authentication -> Sign-in method**: **Email/Password** is enabled; no email verification is used.
- **Authorized domains** include `arcade-games-black.vercel.app` (live site) and `localhost`, so Vercel and local testing can use Firebase Auth.
- **Cloud Firestore** default database is in `me-central1` (Doha) with `firebase/firestore.rules` deployed.
- `firebase/.firebaserc` selects `arcadegames-c6e07`, so future rules deploys can run from the `firebase/` folder with `firebase deploy --only firestore:rules`.

To recreate this for a different Firebase project:

1. In the Firebase console create **one project** (Spark/free plan, no card needed) and add a **Web app**.
2. Copy the Web app config into `public/web/firebase-config.js`.
3. **Authentication -> Sign-in method**: enable **Email/Password** only. Do not enable email verification.
4. **Firestore Database**: create the default database in production mode.
5. Publish the security rules from `firebase/firestore.rules` (paste them in **Firestore -> Rules**, or edit `firebase/.firebaserc`, then run `firebase deploy --only firestore:rules` from the `firebase/` folder).
6. Reload the web page. The login screen switches from local test mode to **Firebase mode** (the footer hint and mode badge update).
7. Admin accounts: no hidden admin account is built into the page. If you need one, create it manually in **Firebase Console -> Authentication -> Users -> Add user** (using the `username@users.arcadegames.app` alias).

How usernames work without email:

- Firebase Auth needs an email-shaped login, so the page maps `username` -> `username@users.arcadegames.app` internally.
- That alias is never shown, no email is sent, and no verification is used.
- The lowercase username is the identity: `Kamal` and `kamal` are the same account.
- Because there is no real email, password-reset emails cannot work; forgotten web passwords are unrecoverable for now.

Firestore layout used by the web page:

```text
users/{uid}
  username, usernameLower, createdAt

leaderboards/{gameKey}/entries/{uid}
  username, score, level, updatedAt
```

### Local test mode (no Firebase needed)

While `public/web/firebase-config.js` still has placeholder values, the web build runs a **local test backend** in `localStorage` so the login/create-account screens can be tested offline. The footer hint says **"Local test mode - accounts stay in this browser. Games use your login name automatically."** (the mode badge stays hidden). Accounts created in this mode are only in that browser and do not exist in Firebase once the config is filled in. There is no built-in admin account in this mode either.

### Leaderboards

Each web game board is one shared leaderboard for **all signed-in players**: every player's best score is listed together, highest first, and each account has exactly one entry per board. Playing again with the same account updates that player's existing entry instead of adding a duplicate or lowering it with a worse score. Players do not need to enter a name.

- The full board is loaded before the login overlay closes (and refreshed in the background), so games show all players' scores from the first frame. Open leaderboard screens also redraw live when another player's score arrives.
- Login sessions are kept per browser tab/device session (they survive reloads in that tab), so two tabs in the same browser can stay logged in as two different accounts.
- Scores survive page reloads and are stored in Firestore, so every account sees the same leaderboard from any browser or device.
- **Firebase mode** (the live site) shares one board across every browser and device. In **local test mode** (only when `public/web/firebase-config.js` has placeholders) the board is shared by every account created in that same browser profile.

| Board key | Game / mode |
|-----------|-------------|
| `snake_default` | Snake - Free for all mode |
| `snake_levels` | Snake - Level based mode |
| `tetris` | Tetris |
| `space_invaders_solo` | Space Invaders - Solo |
| `space_invaders_coop` | Space Invaders - Co-op (stored as `LoginName & Player 2`; shown in the combined Space Invaders panel) |

Games read the saved top scores through `arcadeLeaderboard` (see `src/web_leaderboard.h` for the C++ bridge). The same helpers are also available to DOM code:

```js
// Signed-in account; saves only if this score is the player's new best.
await arcadeLeaderboard.submitScore("space_invaders_solo", 12500, 3);

// For local co-op, pass the team name as the 4th argument:
await arcadeLeaderboard.submitScore("space_invaders_coop", 18000, 4, "Pilot1 & Pilot2");

// Top scores, highest first.
const top = await arcadeLeaderboard.getTop("space_invaders_solo", 50);

// Cached boards synced with the C++ game screens.
arcadeLeaderboard.getCached("tetris");
arcadeLeaderboard.refresh("tetris");
```

The native desktop build keeps its high-score tables in memory for the current run.

### Running the web build locally

```powershell
cd D:\ArcadeGames
python -m http.server 8000 --directory public
# open http://localhost:8000/
```

This is the `web` branch build.

## Games

| Game | Modes |
|------|-------|
| **Tic-Tac-Toe (XO)** | PvP, AI (easy / hard) |
| **Connect 4** | PvP, AI (easy / hard) |
| **Snake** | Classic / Free for all, Level based; high scores saved on the web build |
| **Pong** | PvP, vs AI |
| **Tetris** | Single player; high scores saved on the web build |
| **Space Invaders** | Solo and local 2-player Co-op, 5-level campaign with a boss, random power-ups; high scores saved on the web build |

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

#### Hidden mode

After clearing level 5, choose **Hidden Mode** to replay the same 5 levels in endless hidden loops:

- Every loop uses the same five level layouts (including the boss), and each loop runs faster: hidden loop 1 is 1.25x speed, loop 2 is 1.50x, and so on up to a 4x cap. Aliens (even on levels 1-2), alien drops, power-up fall speed, enemy fire rate, lasers, the mystery ship and the boss all scale up.
- Lives are carried over between hidden levels and loops instead of resetting to 3, so the ships you kept from the normal campaign stay with you.
- Dying in hidden mode still allows up to two respawns with a single life each, then the run ends.
- The HUD shows the current hidden loop and speed multiplier (for example `HIDDEN LOOP 2 - LV 03`, `x1.50`).

#### Co-op rules

- Both ships share one score; the team entry on the high-score board is stored as `Pilot1 & Pilot2`.
- Each pilot has their own lives, shields and power-up timers. Power-ups are first-come, first-served.
- If a pilot runs out of lives, a **REV** capsule drops. The surviving pilot can catch it to revive their partner with 1 life (the revived pilot gets a short invulnerability window).
- More **REV** capsules keep dropping every few seconds while a pilot is down, including in the next level, so the survivor gets repeated chances to catch one.
- A fallen pilot does **not** come back automatically at the next level; they stay out until a REV capsule is picked up (or a fresh run is started after game over).
- The level only ends in game over when both pilots are out, or when the aliens reach the bottom. In the normal campaign active pilots get their lives reset to 3 at the start of each new level; in hidden mode lives carry over between hidden levels and loops without resetting.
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
   Open `cmake/CMakeLists.txt` and update the `RAYLIB_DIR` variable to point to your local raylib installation:
   ```cmake
   set(RAYLIB_DIR "D:/raylib-6.0_win64_mingw-w64")
   ```

3. **Build**
   ```bash
   cmake -S cmake -B cmake-build-debug -G "MinGW Makefiles"
   cmake --build cmake-build-debug --target ArcadeGames
   ```

4. **Run**
   ```bash
   ./cmake-build-debug/ArcadeGames.exe
   ```
   > Assets (images and sounds) are automatically copied to the build directory after a successful build.

## Hosting

The web build is a static site on **Vercel**, served from the `public/` folder of the `web` branch. Vercel does not compile C++: it only serves the committed build files (`public/index.html`, `public/index.js`, `public/index.wasm`, `public/index.data` and `public/web/`).

| Host | URL | Notes |
|------|-----|-------|
| **Vercel** | <https://arcade-games-black.vercel.app/> | Deployed automatically from the `web` branch. `vercel.json` sets `outputDirectory` to `public` plus the WASM MIME type and cache/security headers. |

To publish a game change:

```bash
scripts\build_web.bat
git add public src
git commit -m "describe change"
git push origin web
```

`scripts\build_web.bat` writes the WebAssembly bundle into `public/`, and Vercel picks up the new files from the push. (GitHub Pages is disabled; Vercel is the only host.) The desktop `dist/` folder is local-only and git-ignored — release zips are attached to GitHub Releases instead.

## Project Structure

```text
ArcadeGamesByKamolia/
|-- public/                  # Deployed static site (Vercel serves this folder)
|   |-- index.html, index.js, index.wasm, index.data  # Built web (WebAssembly) bundle
|   `-- web/                 # Browser shell and login/account frontend
|       |-- shell.html       # HTML shell loaded by Emscripten
|       |-- mobile.js        # Touch/mobile responsive shell + on-screen game controls (inactive on PCs)
|       |-- arcade-auth.js   # Login overlay, Firebase/local auth and leaderboard API
|       `-- firebase-config.js  # Real Firebase web config (project arcadegames-c6e07)
|-- cmake/
|   `-- CMakeLists.txt       # Native CMake build configuration
|-- assets/                  # Sprites, fonts, music and sound effects
|-- src/                     # C++ game source code
|   |-- main.cpp             # Entry point - main menu and game launcher
|   |-- connect4/            # Connect 4 logic, menus and AI
|   |-- player/              # Shared player class and input validation
|   |-- pong/                # Pong game logic, physics and menus
|   |-- snake/               # Snake entity, constants, game loop and menus
|   |-- space_invaders/      # Space Invaders gameplay, menus and high scores
|   |-- tetris/              # Tetris logic, menus and high scores
|   |-- ui/                  # Shared menu/button drawing helpers
|   `-- xo/                  # Tic-Tac-Toe logic and menus
|-- firebase/                # Firebase project config and Firestore rules
|   |-- .firebaserc
|   |-- firebase.json
|   `-- firestore.rules
|-- scripts/
|   `-- build_web.bat        # Emscripten WebAssembly build script
|-- vercel.json              # Serves public/ + WASM MIME type, cache and security headers
`-- README.md
```

## Scripts & Build Targets

| Command | Description |
|---------|-------------|
| `cmake --build <build-dir> --target ArcadeGames` | Build the native executable |
| `scripts\build_web.bat` | Build the WebAssembly bundle into `public/` |

A post-build step copies `assets/` into the build directory automatically.

## Environment Variables

No environment variables are required. The raylib path is configured directly in `cmake/CMakeLists.txt`.

## Tests

<!-- TODO: No automated tests are currently configured. -->
No automated test suite is present. The project can be verified by building and running the executable manually.

## License

<!-- TODO: Add a project license. -->
Sound assets are provided under their own license — see [`assets/sounds/License.txt`](assets/sounds/License.txt) for details.
