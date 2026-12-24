#include "space_invaders/space_invaders.h"
#include "ui/button_helpers.h"
#include "web_leaderboard.h"
#include "mobile_context.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

extern bool mutedBGm;
extern Music bgm;
extern Rectangle mute_btn;
extern int STAR_COUNT;
extern float starX[], starY[], starSpeed[], starSize[];
extern float rocketX, rocketY, rocketSpeed;

namespace si
{
    namespace
    {
        std::map<std::string, int> spaceLeaderboard;

        // Both solo and co-op boards are shown in one combined panel.
        void RefreshSpaceLeaderboards()
        {
            web_lb::Refresh("space_invaders_solo");
            web_lb::Refresh("space_invaders_coop");
        }

        void MergeSpaceLeaderboards()
        {
            web_lb::Merge("space_invaders_solo", spaceLeaderboard);
            web_lb::Merge("space_invaders_coop", spaceLeaderboard);
            spaceLeaderboard["kamolia"] = 999999;
        }

        enum class PostMode
        {
            LevelComplete,
            GameOver,
            Victory,
            HiddenComplete,
            HiddenGameOver
        };

        void UpdateSpaceMusic()
        {
            if (!IsMusicValid(bgm))
                return;
            UpdateMusicStream(bgm);
            if (mutedBGm)
                PauseMusicStream(bgm);
            else
                ResumeMusicStream(bgm);
        }

        void DrawMenuBackground()
        {
            for (int i = 0; i < STAR_COUNT; i++)
            {
                starY[i] -= starSpeed[i];
                if (starY[i] < 0)
                {
                    starY[i] = 720;
                    starX[i] = rand() % 1280;
                }
            }
            rocketX += rocketSpeed;
            rocketY -= rocketSpeed * 0.4f;
            if (rocketX > 1400)
            {
                rocketX = -60;
                rocketY = 600;
            }

            ClearBackground(uiBackground);
            for (int i = 0; i < STAR_COUNT; i++)
                DrawCircle(starX[i], starY[i], starSize[i], {255, 255, 255, 180});
            DrawRectanglePro({rocketX, rocketY, 40, 20}, {20, 10}, -25.0f, DARKGRAY);
            DrawTriangle({rocketX + 28, rocketY - 8}, {rocketX + 28, rocketY + 8}, {rocketX + 48, rocketY}, RED);
            DrawTriangle({rocketX - 10, rocketY - 5}, {rocketX - 10, rocketY + 5}, {rocketX - 25, rocketY}, ORANGE);
            DrawCircle(rocketX + 10, rocketY, 5, SKYBLUE);
        }

        void DrawTitle(float y, float size)
        {
            const char *title = "SPACE INVADERS";
            Vector2 tw = MeasureRetro(title, size);
            DrawRetro(title, (WINDOW_W - tw.x) / 2.0f, y, size, yellow);
        }

        void DrawPanelBox(int x, int y, int w, int h)
        {
            DrawRectangle(x, y, w, h, uiPanel);
            DrawRectangleLinesEx({(float)x, (float)y, (float)w, (float)h}, 2, uiAccent);
        }

        bool UpdateLeaderboard(const std::string &name, int score)
        {
            auto it = spaceLeaderboard.find(name);
            if (it == spaceLeaderboard.end() || score > it->second)
            {
                bool newHigh = (it == spaceLeaderboard.end()) ? (score > 0) : (score > it->second);
                spaceLeaderboard[name] = score;
                return newHigh;
            }
            return false;
        }

        int LeaderboardBest()
        {
            int best = 0;
            for (const auto &entry : spaceLeaderboard)
                best = std::max(best, entry.second);
            return best;
        }

        void DrawLeaderboard(int x, int y, int titleSize, int lineSize)
        {
            std::vector<std::pair<std::string, int>> entries(spaceLeaderboard.begin(), spaceLeaderboard.end());
            std::sort(entries.begin(), entries.end(),
                      [](const std::pair<std::string, int> &a, const std::pair<std::string, int> &b)
                      {
                          return b.second < a.second;
                      });

            DrawText("HIGH SCORES", x, y, titleSize, GOLD);
            int top = std::min((int)entries.size(), 5);
            if (top == 0)
            {
                DrawText("No scores yet - be the first!", x, y + titleSize + 14, lineSize, LIGHTGRAY);
                return;
            }
            for (int i = 0; i < top; i++)
            {
                std::string shown = entries[i].first;
                if (shown.size() > 24)
                    shown = shown.substr(0, 23) + "~";
                const char *line = TextFormat("%d. %s - %d",
                                              i + 1, shown.c_str(), entries[i].second);
                DrawText(line, x, y + titleSize + 14 + i * (lineSize + 9), lineSize, WHITE);
            }
        }

        int ShowModeScreen()
        {
            Rectangle soloBtn = {490, 330, 300, 60};
            Rectangle coopBtn = {490, 410, 300, 60};
            Rectangle backBtn = {490, 500, 300, 60};

            BeginDrawing();
            EndDrawing();

            while (!WindowShouldClose())
            {
                UpdateSpaceMusic();
                MergeSpaceLeaderboards();

                if (IsKeyPressed(KEY_ESCAPE))
                    return 0;

                if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
                {
                    Vector2 mouse = GetMousePosition();
                    if (CheckCollisionPointRec(mouse, mute_btn))
                        ToggleMute();
                    if (CheckCollisionPointRec(mouse, soloBtn))
                        return 1;
                    if (CheckCollisionPointRec(mouse, coopBtn))
                        return 2;
                    if (CheckCollisionPointRec(mouse, backBtn))
                        return 0;
                }

                BeginDrawing();
                DrawMenuBackground();
                DrawTitle(84.0f, 56.0f);

                const char *subtitle = "5 LEVELS + HIDDEN LOOPS - 1 BOSS - POWER-UPS";
                Vector2 sw = MeasureRetro(subtitle, 20.0f);
                DrawRetro(subtitle, (WINDOW_W - sw.x) / 2.0f, 172.0f, 20.0f, LIGHTGRAY);

                const char *prompt = "Choose game mode:";
                Vector2 pw = MeasureRetro(prompt, 28.0f);
                DrawRetro(prompt, (WINDOW_W - pw.x) / 2.0f, 244.0f, 28.0f, WHITE);

                const char *coopHint = "Co-op: 2 ships, own lives, shared score";
                Vector2 chw = MeasureRetro(coopHint, 16.0f);
                DrawRetro(coopHint, (WINDOW_W - chw.x) / 2.0f, 290.0f, 16.0f, cyan);

                menu_ui::DrawMenuButton(soloBtn, "Solo", 25);
                menu_ui::DrawMenuButton(coopBtn, "Co-op (2 Players)", 25);
                menu_ui::DrawMenuButton(backBtn, "Back", 25);
                menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);

                DrawLeaderboard(60, 330, 24, 18);

                const char *hint = "Esc = Back";
                int hw = MeasureText(hint, 18);
                DrawText(hint, (WINDOW_W - hw) / 2, 590, 18, GRAY);

                EndDrawing();
            }
            return 0;
        }

        bool ShowColorScreen(const std::string &name, Color &shipColor)
        {
            Rectangle greenBtn = {260, 310, 150, 60};
            Rectangle redBtn = {440, 310, 150, 60};
            Rectangle blueBtn = {620, 310, 150, 60};
            Rectangle darkBtn = {800, 310, 150, 60};
            Rectangle backBtn = {490, 460, 300, 60};

            const Color colors[4] = {GREEN, RED, BLUE, DARKGREEN};
            const char *labels[4] = {"GREEN", "RED", "BLUE", "DARKGREEN"};
            int hovered = -1;

            BeginDrawing();
            EndDrawing();

            while (!WindowShouldClose())
            {
                UpdateSpaceMusic();

                if (IsKeyPressed(KEY_ESCAPE))
                    return false;

                // Number keys 1-4 select a colour directly.
                for (int i = 0; i < 4; i++)
                {
                    if (IsKeyPressed(KEY_ONE + i))
                    {
                        shipColor = colors[i];
                        return true;
                    }
                }

                if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
                {
                    Vector2 mouse = GetMousePosition();
                    if (CheckCollisionPointRec(mouse, mute_btn))
                        ToggleMute();
                    if (CheckCollisionPointRec(mouse, backBtn))
                    {
                        BeginDrawing();
                        EndDrawing();
                        return false;
                    }
                    if (CheckCollisionPointRec(mouse, greenBtn))
                    {
                        shipColor = GREEN;
                        BeginDrawing();
                        EndDrawing();
                        return true;
                    }
                    if (CheckCollisionPointRec(mouse, redBtn))
                    {
                        shipColor = RED;
                        BeginDrawing();
                        EndDrawing();
                        return true;
                    }
                    if (CheckCollisionPointRec(mouse, blueBtn))
                    {
                        shipColor = BLUE;
                        BeginDrawing();
                        EndDrawing();
                        return true;
                    }
                    if (CheckCollisionPointRec(mouse, darkBtn))
                    {
                        shipColor = DARKGREEN;
                        BeginDrawing();
                        EndDrawing();
                        return true;
                    }
                }

                Vector2 mouse = GetMousePosition();
                hovered = -1;
                if (CheckCollisionPointRec(mouse, greenBtn))
                    hovered = 0;
                else if (CheckCollisionPointRec(mouse, redBtn))
                    hovered = 1;
                else if (CheckCollisionPointRec(mouse, blueBtn))
                    hovered = 2;
                else if (CheckCollisionPointRec(mouse, darkBtn))
                    hovered = 3;

                BeginDrawing();
                DrawMenuBackground();
                DrawTitle(64.0f, 40.0f);

                std::string prompt = name + ", choose your ship color:";
                Vector2 pw = MeasureRetro(prompt.c_str(), 26.0f);
                DrawRetro(prompt.c_str(), (WINDOW_W - pw.x) / 2.0f, 164.0f, 26.0f, WHITE);

                // Preview ship tinted with the hovered colour.
                Color preview = hovered >= 0 ? colors[hovered] : WHITE;
                DrawShip((WINDOW_W - 44) / 2.0f, 226.0f, 4.0f, preview);

                const char *hint = "(or press 1-4, or ESC to go back)";
                int hw = MeasureText(hint, 18);
                DrawText(hint, (WINDOW_W - hw) / 2, 272, 18, GRAY);

                const Rectangle buttons[4] = {greenBtn, redBtn, blueBtn, darkBtn};
                for (int i = 0; i < 4; i++)
                {
                    const Rectangle &btn = buttons[i];
                    DrawRectangleRec(btn, hovered == i ? uiAccent : uiPanel);
                    int fontSize = (i == 3) ? 24 : 30;
                    int textW = MeasureText(labels[i], fontSize);
                    DrawText(labels[i],
                             btn.x + (btn.width - textW) / 2,
                             btn.y + (btn.height - fontSize) / 2,
                             fontSize, colors[i]);
                }

                menu_ui::DrawMenuButton(backBtn, "Back", 25);
                menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);

                EndDrawing();
            }
            return false;
        }

        int ShowPostGameScreen(PostMode mode, int level, int score,
                               const std::string &name, Color shipColor,
                               bool newHigh, int livesLeft = 0, int respawnsLeft = 0,
                               bool coop = false, const std::string &name2 = "",
                               Color color2 = BLUE, int hiddenLoop = 0)
        {
            Rectangle playBtn = {470, 540, 160, 55};
            Rectangle menuBtn = {650, 540, 160, 55};
            bool respawnAvailable = !(mode == PostMode::HiddenGameOver && respawnsLeft <= 0);

            BeginDrawing();
            EndDrawing();

            while (!WindowShouldClose())
            {
                UpdateSpaceMusic();
                // Keep the shared high-score panel live while it is open.
                MergeSpaceLeaderboards();

                if (IsKeyPressed(KEY_ESCAPE))
                    return 0;
                if (IsKeyPressed(KEY_ENTER))
                    return respawnAvailable ? 1 : 0;

                if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
                {
                    Vector2 mouse = GetMousePosition();
                    if (CheckCollisionPointRec(mouse, mute_btn))
                        ToggleMute();
                    if (respawnAvailable && CheckCollisionPointRec(mouse, playBtn))
                        return 1;
                    if (CheckCollisionPointRec(mouse, menuBtn))
                        return 0;
                }

                BeginDrawing();
                DrawMenuBackground();
                DrawTitle(34.0f, 36.0f);

                const char *heading;
                Color headingColor = yellow;
                if (mode == PostMode::Victory)
                {
                    heading = "YOU BEAT ALL LEVELS!";
                    headingColor = GOLD;
                }
                else if (mode == PostMode::HiddenComplete)
                {
                    heading = TextFormat("HIDDEN LOOP %d CLEARED!", hiddenLoop);
                    headingColor = cyan;
                }
                else if (mode == PostMode::LevelComplete)
                {
                    if (hiddenLoop > 0)
                    {
                        heading = TextFormat("HIDDEN LV %02d CLEARED!", level);
                        headingColor = cyan;
                    }
                    else
                    {
                        heading = TextFormat("LEVEL %02d COMPLETE!", level);
                    }
                }
                else
                {
                    heading = "GAME OVER";
                    headingColor = RED;
                }
                Vector2 hw = MeasureRetro(heading, 44.0f);
                DrawRetro(heading, (WINDOW_W - hw.x) / 2.0f, 112.0f, 44.0f, headingColor);

                std::string displayName = coop ? (name + " & " + name2) : name;
                std::string scoreLine = TextFormat("%s  -  %d points", displayName.c_str(), score);
                Vector2 slw = MeasureRetro(scoreLine.c_str(), 24.0f);
                // Ship preview(s) next to the score line in each pilot's colour.
                float prefixW = coop ? 76.0f : 40.0f;
                float shipX = (WINDOW_W - (slw.x + prefixW)) / 2.0f;
                DrawShip(shipX, 174.0f, 2.5f, shipColor);
                if (coop)
                    DrawShip(shipX + 34.0f, 174.0f, 2.5f, color2);
                DrawRetro(scoreLine.c_str(), shipX + prefixW, 174.0f, 24.0f, WHITE);

                float infoY = 208.0f;
                if (newHigh)
                {
                    const char *nh = "NEW HIGH SCORE!";
                    Vector2 nw = MeasureRetro(nh, 20.0f);
                    DrawRetro(nh, (WINDOW_W - nw.x) / 2.0f, infoY, 20.0f, GOLD);
                    infoY += 28.0f;
                }
                if (mode == PostMode::Victory)
                {
                    const char *hint = "Hidden mode: same 5 levels, faster each loop, lives carried!";
                    Vector2 hw2 = MeasureRetro(hint, 18.0f);
                    DrawRetro(hint, (WINDOW_W - hw2.x) / 2.0f, infoY, 18.0f, cyan);
                }
                else if (mode == PostMode::GameOver)
                {
                    std::string reached = TextFormat("Reached Level %d of %d", level, MAX_LEVEL);
                    Vector2 rw = MeasureRetro(reached.c_str(), 18.0f);
                    DrawRetro(reached.c_str(), (WINDOW_W - rw.x) / 2.0f, infoY, 18.0f, LIGHTGRAY);
                }
                else if (mode == PostMode::HiddenComplete)
                {
                    std::string line = TextFormat("Lives carried over: %d - next loop is faster!", livesLeft);
                    Vector2 lw = MeasureRetro(line.c_str(), 18.0f);
                    DrawRetro(line.c_str(), (WINDOW_W - lw.x) / 2.0f, infoY, 18.0f, LIGHTGRAY);
                }
                else if (mode == PostMode::HiddenGameOver)
                {
                    std::string line = respawnsLeft > 0
                                           ? TextFormat("Loop %d LV %02d - spawn with 1 life (%d left)",
                                                        hiddenLoop, level, respawnsLeft)
                                           : std::string("No respawns left");
                    Vector2 lw = MeasureRetro(line.c_str(), 18.0f);
                    DrawRetro(line.c_str(), (WINDOW_W - lw.x) / 2.0f, infoY, 18.0f,
                              respawnsLeft > 0 ? GREEN : LIGHTGRAY);
                }
                else if (mode == PostMode::LevelComplete && hiddenLoop > 0)
                {
                    std::string line = TextFormat("Loop %d - lives carried over: %d (no reset)",
                                                  hiddenLoop, livesLeft);
                    Vector2 lw = MeasureRetro(line.c_str(), 18.0f);
                    DrawRetro(line.c_str(), (WINDOW_W - lw.x) / 2.0f, infoY, 18.0f, LIGHTGRAY);
                }

                // Leaderboard panel (kept low enough that the NEW HIGH SCORE
                // line above it is always fully visible).
                DrawPanelBox(400, 276, 480, 198);
                DrawLeaderboard(440, 290, 26, 20);

                if (mode == PostMode::LevelComplete)
                {
                    const LevelConfig &next = GetLevelConfig(level + 1);
                    std::string nextLine;
                    if (hiddenLoop > 0)
                        nextLine = next.bossLevel
                                       ? TextFormat("Next up: Loop %d LV 05 - BOSS LEVEL", hiddenLoop)
                                       : TextFormat("Next up: Loop %d LV %02d - %s",
                                                    hiddenLoop, next.level, next.name);
                    else if (next.bossLevel)
                        nextLine = "Next up: Level 05 - BOSS LEVEL";
                    else
                        nextLine = TextFormat("Next up: Level %02d - %s", next.level, next.name);
                    Vector2 nlw = MeasureRetro(nextLine.c_str(), 18.0f);
                    DrawRetro(nextLine.c_str(), (WINDOW_W - nlw.x) / 2.0f, 492.0f, 18.0f,
                              next.bossLevel ? orangeRed : LIGHTGRAY);
                }

                const char *playLabel = "Play Again";
                if (mode == PostMode::Victory)
                    playLabel = "Hidden Mode";
                else if (mode == PostMode::HiddenComplete)
                    playLabel = "Next Loop";
                else if (mode == PostMode::LevelComplete)
                    playLabel = "Next Level";
                else if (mode == PostMode::HiddenGameOver)
                    playLabel = "Spawn Again";
                menu_ui::DrawMenuButton(playBtn, playLabel, 22, respawnAvailable ? WHITE : GRAY);
                menu_ui::DrawMenuButton(menuBtn, "Main Menu", 22);
                menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);

                EndDrawing();
            }
            return 0;
        }
    } // namespace
} // namespace si

void playSpaceInvaders()
{
    using namespace si;

    SetExitKey(KEY_NULL);
    SetRandomSeed((unsigned int)time(0));

    // Consume the click that launched Space Invaders from the main menu.
    BeginDrawing();
    EndDrawing();

    std::string name1 = menu_ui::GetLoggedInPlayerName();
    std::string name2 = "Player 2";
    Color color1 = GREEN;
    Color color2 = BLUE;
    bool exitToMenu = false;

    while (!WindowShouldClose() && !exitToMenu)
    {
        RefreshSpaceLeaderboards();
        MergeSpaceLeaderboards();
        int mode = ShowModeScreen();
        if (mode == 0)
            break;
        bool coop = (mode == 2);

        // Setup: P1 colour -> (co-op) P2 colour. Names come from the login.
        bool cancel = false;
        int step = 0; // 0 = P1 colour, 1 = P2 colour (co-op only)
        while (!cancel && step < (coop ? 2 : 1) && !WindowShouldClose())
        {
            if (step == 0)
            {
                if (ShowColorScreen(name1, color1))
                    step = coop ? 1 : 2;
                else
                    cancel = true; // back -> mode select
            }
            else
            {
                if (ShowColorScreen(name2, color2))
                    step = 2;
                else
                    step = 0; // back -> P1 colour
            }
        }
        if (WindowShouldClose())
            break;
        if (cancel || step < (coop ? 2 : 1))
            continue;

        std::string teamName = coop ? (name1 + " & " + name2) : name1;

        Game game(name1, color1, coop, name2, color2);
        int score = 0;
        int level = 1;
        int startingLives = 3;
        int hiddenLoop = 0; // 0 = normal 5-level campaign, 1+ = hidden loops
        int respawnsLeft = 2; // Hidden mode: spawn again with 1 life, max twice.
        bool freshStart = true;
        bool preserveLives = false;

        while (!WindowShouldClose())
        {
            // Only show the solo / co-op touch pads while a level is actually
            // running; mode, setup and post-game screens keep just Esc/Enter.
            setMobileContext(coop ? MOBILE_CTX_SPACE_COOP : MOBILE_CTX_SPACE_SOLO);
            int startingHigh = LeaderboardBest();
            LevelOutcome outcome = game.runLevel(level, score, startingHigh, startingLives,
                                                 freshStart, hiddenLoop, preserveLives);
            setMobileContext(MOBILE_CTX_SPACE_MENU);
            freshStart = false;
            preserveLives = false;

            if (outcome == LevelOutcome::ExitToMenu)
                break;

            bool newHigh = UpdateLeaderboard(teamName, score);
            web_lb::Submit(coop ? "space_invaders_coop" : "space_invaders_solo",
                           score, level, teamName);
            MergeSpaceLeaderboards();

            // Hidden mode: replay the same 5 levels. Lives never reset between
            // hidden levels/loops and every loop runs faster; dying allows up
            // to two respawns with a single life.
            if (hiddenLoop > 0)
            {
                int livesLeft = game.LivesLeft();
                if (outcome == LevelOutcome::GameOver)
                {
                    int choice = ShowPostGameScreen(PostMode::HiddenGameOver, level, score, name1,
                                                    color1, newHigh, livesLeft, respawnsLeft,
                                                    coop, name2, color2, hiddenLoop);
                    if (WindowShouldClose())
                        break;
                    if (choice == 1 && respawnsLeft > 0)
                    {
                        respawnsLeft--;
                        startingLives = 1;
                        freshStart = true; // Spawn again: both pilots get 1 life.
                        continue;
                    }
                    break;
                }

                if (level >= MAX_LEVEL)
                {
                    int choice = ShowPostGameScreen(PostMode::HiddenComplete, level, score, name1,
                                                    color1, newHigh, livesLeft, respawnsLeft,
                                                    coop, name2, color2, hiddenLoop);
                    if (WindowShouldClose())
                        break;
                    if (choice == 1)
                    {
                        // Next hidden loop: back to level 1, lives kept, faster.
                        hiddenLoop++;
                        level = 1;
                        preserveLives = true;
                        continue;
                    }
                    break;
                }

                int choice = ShowPostGameScreen(PostMode::LevelComplete, level, score, name1,
                                                color1, newHigh, livesLeft, respawnsLeft,
                                                coop, name2, color2, hiddenLoop);
                if (WindowShouldClose())
                    break;
                if (choice == 1)
                {
                    // Next hidden level: keep every pilot's lives (no reset).
                    level++;
                    preserveLives = true;
                    continue;
                }
                break;
            }

            if (outcome == LevelOutcome::GameOver)
            {
                int choice = ShowPostGameScreen(PostMode::GameOver, level, score, name1, color1,
                                                newHigh, 0, 0, coop, name2, color2, 0);
                if (WindowShouldClose())
                    break;
                if (choice == 1)
                {
                    score = 0;
                    level = 1;
                    startingLives = 3;
                    hiddenLoop = 0;
                    respawnsLeft = 2;
                    freshStart = true; // New run: both pilots start fresh.
                    continue;
                }
                break;
            }

            if (level >= MAX_LEVEL)
            {
                int livesLeft = game.LivesLeft();
                int choice = ShowPostGameScreen(PostMode::Victory, level, score, name1,
                                                color1, newHigh, livesLeft, respawnsLeft,
                                                coop, name2, color2, 0);
                if (WindowShouldClose())
                    break;
                if (choice == 1)
                {
                    // Enter hidden mode: replay the same 5 levels faster and
                    // carry the pilots' remaining lives into loop 1.
                    hiddenLoop = 1;
                    level = 1;
                    preserveLives = true;
                    continue;
                }
                break;
            }

            int choice = ShowPostGameScreen(PostMode::LevelComplete, level, score, name1, color1,
                                            newHigh, 0, 0, coop, name2, color2, 0);
            if (WindowShouldClose())
                break;
            if (choice == 1)
            {
                level++;
                startingLives = 3;
                continue;
            }
            break;
        }

        exitToMenu = true;
    }

    UnloadRetroFont();

    if (IsMusicValid(bgm))
    {
        if (mutedBGm)
            PauseMusicStream(bgm);
        else
            ResumeMusicStream(bgm);
    }

#if defined(PLATFORM_WEB)
    // The web build keeps Escape from closing the browser tab/canvas.
    SetExitKey(KEY_NULL);
#else
    SetExitKey(KEY_ESCAPE);
#endif
}
