#include "tetris/tetris_game.h"
#include "tetris/colors.h"
#include "tetris/game.h"
#include "ui/button_helpers.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

extern bool mutedBGm;
extern Music bgm;
extern Rectangle mute_btn;
extern int STAR_COUNT;
extern float starX[], starY[], starSpeed[], starSize[];
extern float rocketX, rocketY, rocketSpeed;

namespace
{
    // Board and side-panel layout for the 1280x720 ArcadeGames window.
    const int BOARD_X = 360;
    const int BOARD_Y = 60;
    const int BOARD_W = 300;
    const int BOARD_H = 600;

    const int PANEL_X = 740;
    const int PANEL_W = 170;
    const int SCORE_BOX_Y = 95;
    const int SCORE_BOX_H = 70;
    const int NEXT_BOX_Y = 235;
    const int NEXT_BOX_H = 180;

    double lastUpdateTime = 0;

    // Snake keeps its leaderboard in memory for the current run; Tetris does
    // the same so the two games behave consistently.
    std::map<std::string, int> tetris_leaderboard;

    enum class TetrisRoundResult
    {
        GameOver,
        ExitToMenu
    };

    bool EventTriggered(double interval)
    {
        double currentTime = GetTime();
        if (currentTime - lastUpdateTime >= interval)
        {
            lastUpdateTime = currentTime;
            return true;
        }
        return false;
    }

    void UpdateMenuMusic()
    {
        if (!IsMusicValid(bgm))
            return;
        UpdateMusicStream(bgm);
        if (mutedBGm)
            PauseMusicStream(bgm);
        else
            ResumeMusicStream(bgm);
    }

    void DrawAnimatedBackground()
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

        for (int i = 0; i < STAR_COUNT; i++)
            DrawCircle(starX[i], starY[i], starSize[i], {255, 255, 255, 180});
        DrawRectanglePro({rocketX, rocketY, 40, 20}, {20, 10}, -25.0f, DARKGRAY);
        DrawTriangle({rocketX + 28, rocketY - 8}, {rocketX + 28, rocketY + 8}, {rocketX + 48, rocketY}, RED);
        DrawTriangle({rocketX - 10, rocketY - 5}, {rocketX - 10, rocketY + 5}, {rocketX - 25, rocketY}, ORANGE);
        DrawCircle(rocketX + 10, rocketY, 5, SKYBLUE);
    }

    void DrawPanelBox(int x, int y, int w, int h)
    {
        DrawRectangle(x, y, w, h, tetris::uiPanel);
        DrawRectangleLinesEx({(float)x, (float)y, (float)w, (float)h}, 2, tetris::uiAccent);
    }

    void DrawLeaderboard(const std::map<std::string, int> &board, int x, int y, int titleSize, int lineSize)
    {
        std::vector<std::pair<std::string, int>> entries(board.begin(), board.end());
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
            const char *line = TextFormat("%d. %s - %d",
                                          i + 1, entries[i].first.c_str(), entries[i].second);
            DrawText(line, x, y + titleSize + 14 + i * (lineSize + 8), lineSize, WHITE);
        }
    }

    bool UpdateLeaderboard(const std::string &name, int score)
    {
        auto it = tetris_leaderboard.find(name);
        if (it == tetris_leaderboard.end() || score > it->second)
        {
            bool newHigh = (it == tetris_leaderboard.end()) ? (score > 0) : (score > it->second);
            tetris_leaderboard[name] = score;
            return newHigh;
        }
        return false;
    }

    void DrawNameBox(const std::string &name)
    {
        const int x = 490;
        const int y = 540;
        const int w = 300;
        const int h = 50;

        DrawRectangle(x, y, w, h, tetris::uiPanel);
        DrawRectangleLinesEx({(float)x, (float)y, (float)w, (float)h}, 2, tetris::uiAccent);

        if (name.empty())
        {
            DrawText("Type your name...", x + 12, y + 14, 22, GRAY);
            return;
        }

        DrawText(name.c_str(), x + 12, y + 14, 22, WHITE);
        if (fmod(GetTime(), 1.0) < 0.5)
        {
            int textWidth = MeasureText(name.c_str(), 22);
            DrawRectangle(x + 12 + textWidth + 2, y + 14, 2, 22, WHITE);
        }
    }

    bool ShowTetrisStartScreen(std::string &name)
    {
        Rectangle start_btn = {490, 610, 140, 50};
        Rectangle back_btn = {670, 610, 140, 50};
        const int leftX = 100;
        const int rightX = 780;
        const int boxY = 150;
        const int boxW = 400;
        const int boxH = 330;

        // Consume the click that opened Tetris.
        BeginDrawing();
        EndDrawing();

        while (!WindowShouldClose())
        {
            UpdateMenuMusic();

            int key = GetCharPressed();
            while (key > 0)
            {
                if (key >= 32 && key <= 125 && name.size() < 16)
                    name += (char)key;
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && !name.empty())
                name.pop_back();

            if (IsKeyPressed(KEY_ESCAPE))
                return false;
            if (IsKeyPressed(KEY_ENTER) && !name.empty())
                return true;

            if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
            {
                Vector2 mouse = GetMousePosition();
                if (CheckCollisionPointRec(mouse, mute_btn))
                    mutedBGm = !mutedBGm;
                if (CheckCollisionPointRec(mouse, back_btn))
                    return false;
                if (CheckCollisionPointRec(mouse, start_btn) && !name.empty())
                    return true;
            }

            BeginDrawing();
            ClearBackground(tetris::uiBackground);
            DrawAnimatedBackground();

            int titleWidth = MeasureText("TETRIS", 54);
            DrawText("TETRIS", 1280 / 2 - titleWidth / 2, 50, 54, WHITE);

            DrawPanelBox(leftX, boxY, boxW, boxH);
            DrawText("HOW TO PLAY", leftX + 24, boxY + 20, 28, tetris::uiAccent);
            DrawText("Left/Right (A/D):  Move", leftX + 24, boxY + 72, 20, WHITE);
            DrawText("Up (W):  Rotate", leftX + 24, boxY + 104, 20, WHITE);
            DrawText("Down (S):  Soft drop", leftX + 24, boxY + 136, 20, WHITE);
            DrawText("P:  Pause / Resume", leftX + 24, boxY + 168, 20, WHITE);
            DrawText("Esc:  Back to menu", leftX + 24, boxY + 200, 20, WHITE);
            DrawLine(leftX + 24, boxY + 236, leftX + boxW - 24, boxY + 236, tetris::uiAccent);
            DrawText("Clear full rows to score:", leftX + 24, boxY + 252, 19, LIGHTGRAY);
            DrawText("1 row = 100    2 rows = 300    3 rows = 500", leftX + 24, boxY + 280, 18, LIGHTGRAY);

            DrawPanelBox(rightX, boxY, boxW, boxH);
            DrawLeaderboard(tetris_leaderboard, rightX + 24, boxY + 20, 28, 20);

            const char *label = "Enter your name to start:";
            int labelWidth = MeasureText(label, 24);
            DrawText(label, 1280 / 2 - labelWidth / 2, 505, 24, WHITE);
            DrawNameBox(name);

            menu_ui::DrawMenuButton(start_btn, "Start", 24, name.empty() ? GRAY : WHITE);
            menu_ui::DrawMenuButton(back_btn, "Back", 24);
            menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);

            EndDrawing();
        }
        return false;
    }

    void DrawPauseOverlay()
    {
        DrawRectangle(BOARD_X, BOARD_Y, BOARD_W, BOARD_H, Fade(BLACK, 0.65f));
        int titleWidth = MeasureText("PAUSED", 36);
        DrawText("PAUSED", BOARD_X + (BOARD_W - titleWidth) / 2, BOARD_Y + 250, 36, WHITE);
        int hintWidth = MeasureText("Press P or Resume", 20);
        DrawText("Press P or Resume", BOARD_X + (BOARD_W - hintWidth) / 2, BOARD_Y + 300, 20, LIGHTGRAY);
        int menuWidth = MeasureText("Esc / Back for menu", 18);
        DrawText("Esc / Back for menu", BOARD_X + (BOARD_W - menuWidth) / 2, BOARD_Y + 330, 18, GRAY);
    }

    TetrisRoundResult RunTetrisRound(int &finalScore)
    {
        // Tetris has its own soundtrack, so pause the main menu music while
        // the round is running.
        if (IsMusicValid(bgm))
            PauseMusicStream(bgm);
        lastUpdateTime = GetTime();

        tetris::Game game;
        game.SetMuted(mutedBGm);
        bool wasMuted = mutedBGm;
        bool paused = false;
        bool exitToMenu = false;

        Rectangle back_btn = {20, 20, 140, 50};
        Rectangle pause_btn = {180, 20, 140, 50};

        // Consume the click/key that started the round.
        BeginDrawing();
        EndDrawing();

        while (!WindowShouldClose())
        {
            if (IsMusicValid(game.music))
                UpdateMusicStream(game.music);

            if (mutedBGm != wasMuted)
            {
                game.SetMuted(mutedBGm);
                wasMuted = mutedBGm;
            }

            bool pausePressed = IsKeyPressed(KEY_P);
            if (IsKeyPressed(KEY_ESCAPE))
                exitToMenu = true;

            if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
            {
                Vector2 mouse = GetMousePosition();
                if (CheckCollisionPointRec(mouse, mute_btn))
                    mutedBGm = !mutedBGm;
                if (CheckCollisionPointRec(mouse, back_btn))
                    exitToMenu = true;
                if (CheckCollisionPointRec(mouse, pause_btn))
                    pausePressed = true;
            }

            if (pausePressed)
            {
                paused = !paused;
                lastUpdateTime = GetTime();
            }

            if (exitToMenu)
                break;

            if (!paused && !pausePressed)
            {
                game.HandleInput();
                if (EventTriggered(0.2))
                    game.MoveBlockDown();

                if (game.gameOver)
                {
                    finalScore = game.score;
                    break;
                }
            }

            BeginDrawing();
            ClearBackground(tetris::uiBackground);
            DrawAnimatedBackground();

            // Left column: game title and controls.
            DrawText("TETRIS", 60, 140, 54, WHITE);
            DrawText("Controls", 60, 250, 24, tetris::uiAccent);
            DrawText("Left/Right or A/D: Move", 60, 290, 20, LIGHTGRAY);
            DrawText("Up or W: Rotate", 60, 320, 20, LIGHTGRAY);
            DrawText("Down or S: Soft drop", 60, 350, 20, LIGHTGRAY);
            DrawText("P: Pause / Resume", 60, 380, 20, LIGHTGRAY);
            DrawText("Esc: Back to menu", 60, 410, 20, LIGHTGRAY);
            DrawText("Clear rows to score", 60, 450, 18, GRAY);

            // Board frame.
            DrawRectangle(BOARD_X - 6, BOARD_Y - 6, BOARD_W + 12, BOARD_H + 12, tetris::uiPanel);
            DrawRectangleLinesEx({(float)(BOARD_X - 6), (float)(BOARD_Y - 6), (float)(BOARD_W + 12), (float)(BOARD_H + 12)}, 3, tetris::uiAccent);

            // Score panel.
            DrawText("SCORE", PANEL_X, 55, 30, WHITE);
            DrawPanelBox(PANEL_X, SCORE_BOX_Y, PANEL_W, SCORE_BOX_H);
            const char *scoreText = TextFormat("%d", game.score);
            int scoreWidth = MeasureText(scoreText, 36);
            DrawText(scoreText,
                     PANEL_X + (PANEL_W - scoreWidth) / 2,
                     SCORE_BOX_Y + (SCORE_BOX_H - 36) / 2,
                     36, WHITE);

            // Next-block panel.
            DrawText("NEXT", PANEL_X, 195, 30, WHITE);
            DrawPanelBox(PANEL_X, NEXT_BOX_Y, PANEL_W, NEXT_BOX_H);

            // Grid, falling block and next-block preview (reference positioning).
            game.Draw(BOARD_X, BOARD_Y, PANEL_X, NEXT_BOX_Y);

            if (paused)
                DrawPauseOverlay();

            menu_ui::DrawMenuButton(back_btn, "Back", 24);
            menu_ui::DrawMenuButton(pause_btn, paused ? "Resume" : "Pause", 22);
            menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);

            EndDrawing();
        }

        if (WindowShouldClose())
            exitToMenu = true;

        if (IsMusicValid(game.music))
            StopMusicStream(game.music);

        if (IsMusicValid(bgm))
        {
            if (mutedBGm)
                PauseMusicStream(bgm);
            else
                ResumeMusicStream(bgm);
        }

        return exitToMenu ? TetrisRoundResult::ExitToMenu : TetrisRoundResult::GameOver;
    }

    int ShowTetrisPostGame(const std::string &name, int score, bool newHigh)
    {
        Rectangle play_btn = {470, 540, 160, 55};
        Rectangle menu_btn = {650, 540, 160, 55};

        BeginDrawing();
        EndDrawing();

        while (!WindowShouldClose())
        {
            UpdateMenuMusic();

            if (IsKeyPressed(KEY_ESCAPE))
                return 0;

            // Convenience: Enter starts another round, just like the button.
            if (IsKeyPressed(KEY_ENTER))
                return 1;

            if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
            {
                Vector2 mouse = GetMousePosition();
                if (CheckCollisionPointRec(mouse, mute_btn))
                    mutedBGm = !mutedBGm;
                if (CheckCollisionPointRec(mouse, play_btn))
                    return 1;
                if (CheckCollisionPointRec(mouse, menu_btn))
                    return 0;
            }

            BeginDrawing();
            ClearBackground(tetris::uiBackground);
            DrawAnimatedBackground();

            int titleWidth = MeasureText("TETRIS", 40);
            DrawText("TETRIS", 1280 / 2 - titleWidth / 2, 60, 40, WHITE);

            int overWidth = MeasureText("GAME OVER", 44);
            DrawText("GAME OVER", 1280 / 2 - overWidth / 2, 130, 44, RED);

            const char *scoreText = TextFormat("%s  -  %d points", name.c_str(), score);
            int scoreWidth = MeasureText(scoreText, 28);
            DrawText(scoreText, 1280 / 2 - scoreWidth / 2, 195, 28, WHITE);

            if (newHigh)
            {
                const char *highText = "NEW HIGH SCORE!";
                int highWidth = MeasureText(highText, 24);
                DrawText(highText, 1280 / 2 - highWidth / 2, 235, 24, GOLD);
            }

            DrawLeaderboard(tetris_leaderboard, 520, 290, 28, 20);

            menu_ui::DrawMenuButton(play_btn, "Play Again", 22);
            menu_ui::DrawMenuButton(menu_btn, "Main Menu", 22);
            menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);

            EndDrawing();
        }
        return 0;
    }
}

void playTetris()
{
    // Escape returns to the menu instead of closing the window while Tetris
    // screens are open.
    SetExitKey(KEY_NULL);

    // Consume the click that launched Tetris from the main menu.
    BeginDrawing();
    EndDrawing();

    std::string name;
    bool goToMenu = false;

    while (!WindowShouldClose() && !goToMenu)
    {
        if (!ShowTetrisStartScreen(name))
            break;

        bool playAgain = true;
        while (playAgain && !WindowShouldClose())
        {
            int score = 0;
            TetrisRoundResult result = RunTetrisRound(score);

            if (WindowShouldClose() || result == TetrisRoundResult::ExitToMenu)
                break;

            bool newHigh = UpdateLeaderboard(name, score);
            int choice = ShowTetrisPostGame(name, score, newHigh);
            if (WindowShouldClose())
                break;

            playAgain = (choice == 1);
        }

        goToMenu = true;
    }

    SetExitKey(KEY_NULL);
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
