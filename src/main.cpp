#include "xo/xo.h"
#include "xo/menuXo.h"
#include "connect4/connect4.h"
#include "connect4/menuC4.h"
#include "player/player.h"
#include "player/valid_input.h"
#include "raylib.h"
#include "snake/snake.h"
#include "snake/snake_game.h"
#include "snake/constants.h"
#include "pong/pong.h"
#include "pong/ball.h"
#include "pong/menu_pong.h"
#include <snake/menu_snake.h>
#include "tetris/tetris_game.h"
#include "space_invaders/space_invaders.h"
#include "ui/button_helpers.h"
#include "mobile_context.h"
#include <cstdlib>
#include <ctime>
#ifdef PLATFORM_WEB
#include <emscripten.h>
#endif

Font font;
bool mutedBGm = false;
Rectangle mute_btn = {20, 660, 100, 40};
Rectangle sfx_btn = {140, 660, 120, 40};
Music bgm;

void SyncMuteState()
{
    // Mute controls MUSIC only (SFX has separate mute controls in-game).
    // Do not touch master volume or SFX sounds here.
    // Do not resume bgm here because some screens (Tetris) intentionally keep
    // bgm paused while their own music plays; those screens resume/pause bgm in
    // their own loops when appropriate.
    if (mutedBGm && IsAudioDeviceReady() && IsMusicValid(bgm))
        PauseMusicStream(bgm);
}

void ToggleMute()
{
    mutedBGm = !mutedBGm;
    SyncMuteState();
}
int STAR_COUNT = 80;
float starX[80], starY[80], starSpeed[80], starSize[80];
float rocketX = -60.0f;
float rocketY = 600.0f;
float rocketSpeed = 3.0f;

#ifdef PLATFORM_WEB
// The DOM login overlay's MUTE button calls these so it toggles the same
// mutedBGm flag as the desktop GUI login screen's MUTE button.
extern "C" EMSCRIPTEN_KEEPALIVE void ArcadeToggleMute()
{
    ToggleMute();
}

extern "C" EMSCRIPTEN_KEEPALIVE int ArcadeIsMuted()
{
    return mutedBGm ? 1 : 0;
}

// Tell public/web/mobile.js which touch-control layout fits the current game.
void setMobileContext(int context)
{
    EM_ASM({ if (window.arcadeMobile) window.arcadeMobile.setContext($0); }, context);
}
#else
void setMobileContext(int) {}
#endif

int showmenu_main()
{
    BeginDrawing();
    EndDrawing();
    Rectangle xo_btn = {490, 250, 300, 60};
    Rectangle c4_btn = {490, 320, 300, 60};
    Rectangle snake_btn = {490, 390, 300, 60};
    Rectangle pong_btn = {490, 460, 300, 60};
    Rectangle tetris_btn = {490, 530, 300, 60};
    Rectangle space_btn = {490, 600, 300, 48};

    while (!WindowShouldClose())
    {
        UpdateMusicStream(bgm);
        if (mutedBGm)
            PauseMusicStream(bgm);
        else
            ResumeMusicStream(bgm);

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

        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, mute_btn))
                ToggleMute();
            if (CheckCollisionPointRec(m, xo_btn))
                return 1;
            if (CheckCollisionPointRec(m, c4_btn))
                return 2;
            if (CheckCollisionPointRec(m, snake_btn))
                return 3;
            if (CheckCollisionPointRec(m, pong_btn))
                return 4;
            if (CheckCollisionPointRec(m, tetris_btn))
                return 5;
            if (CheckCollisionPointRec(m, space_btn))
                return 6;
        }

        BeginDrawing();
        ClearBackground({20, 20, 40, 255});
        for (int i = 0; i < STAR_COUNT; i++)
            DrawCircle(starX[i], starY[i], starSize[i], {255, 255, 255, 180});
        DrawRectanglePro({rocketX, rocketY, 40, 20}, {20, 10}, -25.0f, DARKGRAY);
        DrawTriangle({rocketX + 28, rocketY - 8}, {rocketX + 28, rocketY + 8}, {rocketX + 48, rocketY}, RED);
        DrawTriangle({rocketX - 10, rocketY - 5}, {rocketX - 10, rocketY + 5}, {rocketX - 25, rocketY}, ORANGE);
        DrawCircle(rocketX + 10, rocketY, 5, SKYBLUE);

        int titleW = MeasureText("Arcade Games", 40);
        DrawText("Arcade Games", 1280 / 2 - titleW / 2, 130, 40, WHITE);

        menu_ui::DrawMenuButton(xo_btn, "Tic-Tac-Toe", 25);
        menu_ui::DrawMenuButton(c4_btn, "Connect 4", 25);
        menu_ui::DrawMenuButton(snake_btn, "Snake", 25);
        menu_ui::DrawMenuButton(pong_btn, "Pong", 25);
        menu_ui::DrawMenuButton(tetris_btn, "Tetris", 25);
        menu_ui::DrawMenuButton(space_btn, "Space Invaders", 24);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);

        EndDrawing();
    }
    return 0;
}

int main()
{
    for (int i = 0; i < STAR_COUNT; i++)
    {
        starX[i] = rand() % 1280;
        starY[i] = rand() % 720;
        starSpeed[i] = 0.5f + (rand() % 20) / 10.0f;
        starSize[i] = 1.0f + (rand() % 3);
    }
    InitWindow(1280, 720, "ArcadeGamesByKamolia");
    SetExitKey(KEY_NULL);
    InitAudioDevice();
    SetTargetFPS(60);
    bgm = LoadMusicStream("assets/sounds/main_menu.mp3");
    if (IsAudioDeviceReady() && IsMusicValid(bgm))
    {
        SetMusicVolume(bgm, 0.5f);
        PlayMusicStream(bgm);
    }
    else
    {
        TraceLog(LOG_ERROR, "Failed to initialize or load main menu music: assets/sounds/main_menu.mp3");
    }
    SyncMuteState();
    font = LoadFont("C:/Windows/Fonts/arial.ttf");

    while (!WindowShouldClose())
    {
        setMobileContext(MOBILE_CTX_MENU);
        if (mutedBGm)
            PauseMusicStream(bgm);
        else
            ResumeMusicStream(bgm);

        int game = showmenu_main();
        if (game == 0)
            break;

        Player p1, p2, ai;
        ai.setName("AI");
        // 1 xo ,c4,snake,pong
        switch (game)
        {
        case 1:
        {
            setMobileContext(MOBILE_CTX_XO);
            bool exitToMain = false;
            while (!exitToMain && !WindowShouldClose())
            {
                int mode = showmenu();
                if (mode != 1 && mode != 2)
                    break;

                if (mode == 1)
                {
                    // Setup: Player 1 name -> Player 1 symbol -> Player 2 name
                    bool cancel = false;
                    int step = 0;
                    while (!cancel && !WindowShouldClose())
                    {
                        if (step == 0)
                        {
                            if (getPlayerName(p1, "Player 1"))
                                step = 1;
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else if (step == 1)
                        {
                            if (getPlayerSymbol(p1, p1.getName()))
                                step = 2;
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else
                        {
                            if (getPlayerName(p2, "Player 2"))
                                break;
                            else
                                step = 1; // back -> symbol
                        }
                    }
                    if (cancel)
                        continue;
                    if (WindowShouldClose())
                        break;

                    p2.setSymbol(p1.getSymbol() == 'X' ? 'O' : 'X');
                    while (!WindowShouldClose())
                    {
                        XO xgame(p1, p2);
                        xgame.playGameGUI_pvp();
                        if (WindowShouldClose())
                            break;
                        if (showPostGameMenu(p1, p2, xgame.getResult()) == 0)
                        {
                            exitToMain = true;
                            break;
                        }
                    }
                }
                else
                {
                    // Setup: Player 1 name -> Player 1 symbol -> difficulty
                    bool cancel = false, ready = false;
                    int step = 0, diff = 0;
                    while (!cancel && !ready && !WindowShouldClose())
                    {
                        if (step == 0)
                        {
                            if (getPlayerName(p1, "Player 1"))
                                step = 1;
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else if (step == 1)
                        {
                            if (getPlayerSymbol(p1, p1.getName()))
                            {
                                ai.setSymbol(p1.getSymbol() == 'X' ? 'O' : 'X');
                                step = 2;
                            }
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else
                        {
                            int d = showAiMenu();
                            if (d == 1 || d == 2)
                            {
                                diff = d;
                                ready = true;
                            }
                            else
                                step = 1; // back -> symbol
                        }
                    }
                    if (cancel)
                        continue;
                    if (WindowShouldClose())
                        break;

                    while (!WindowShouldClose())
                    {
                        XO xgame(p1, ai);
                        switch (diff)
                        {
                        case 1:
                            xgame.playGameGUI_ai_easy();
                            break;
                        case 2:
                            xgame.playGameGUI_ai_hard();
                            break;
                        }
                        if (WindowShouldClose())
                            break;
                        if (showPostGameMenu(p1, ai, xgame.getResult()) == 0)
                        {
                            exitToMain = true;
                            break;
                        }
                    }
                }
            }
            break;
        }

        case 2:
        {
            setMobileContext(MOBILE_CTX_C4);
            bool exitToMain = false;
            while (!exitToMain && !WindowShouldClose())
            {
                int mode = showmenu_c4();
                if (mode != 1 && mode != 2)
                    break;

                if (mode == 1)
                {
                    // Setup: Player 1 name -> Player 1 symbol -> Player 2 name
                    bool cancel = false;
                    int step = 0;
                    while (!cancel && !WindowShouldClose())
                    {
                        if (step == 0)
                        {
                            if (getPlayerName_c4(p1, "Player 1"))
                                step = 1;
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else if (step == 1)
                        {
                            if (getPlayerSymbol_c4(p1, p1.getName()))
                                step = 2;
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else
                        {
                            if (getPlayerName_c4(p2, "Player 2"))
                                break;
                            else
                                step = 1; // back -> symbol
                        }
                    }
                    if (cancel)
                        continue;
                    if (WindowShouldClose())
                        break;

                    p2.setSymbol(p1.getSymbol() == 'X' ? 'O' : 'X');
                    while (!WindowShouldClose())
                    {
                        connect4 cgame(p1, p2);
                        cgame.pvp_gui();
                        if (WindowShouldClose())
                            break;
                        if (showPostGameMenu_c4(p1, p2, cgame.getResult()) == 0)
                        {
                            exitToMain = true;
                            break;
                        }
                    }
                }
                else
                {
                    // Setup: Player 1 name -> Player 1 symbol -> difficulty
                    bool cancel = false, ready = false;
                    int step = 0, diff = 0;
                    while (!cancel && !ready && !WindowShouldClose())
                    {
                        if (step == 0)
                        {
                            if (getPlayerName_c4(p1, "Player 1"))
                                step = 1;
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else if (step == 1)
                        {
                            if (getPlayerSymbol_c4(p1, p1.getName()))
                            {
                                ai.setSymbol(p1.getSymbol() == 'X' ? 'O' : 'X');
                                step = 2;
                            }
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else
                        {
                            int d = showAiMenu_c4();
                            if (d == 1 || d == 2)
                            {
                                diff = d;
                                ready = true;
                            }
                            else
                                step = 1; // back -> symbol
                        }
                    }
                    if (cancel)
                        continue;
                    if (WindowShouldClose())
                        break;

                    while (!WindowShouldClose())
                    {
                        connect4 cgame(p1, ai);
                        switch (diff)
                        {
                        case 1:
                            cgame.ai_ez_gui();
                            break;
                        case 2:
                            cgame.ai_hard_gui();
                            break;
                        }
                        if (WindowShouldClose())
                            break;
                        if (showPostGameMenu_c4(p1, ai, cgame.getResult()) == 0)
                        {
                            exitToMain = true;
                            break;
                        }
                    }
                }
            }
            break;
        }

        case 3:
        {
            setMobileContext(MOBILE_CTX_SNAKE);
            while (!WindowShouldClose())
            {
                int mode = showmenu_snake();
                if (mode != 1 && mode != 2)
                    break;

                // Setup: name -> color
                Snake s1;
                bool cancel = false;
                int step = 0;
                while (!cancel && step < 2 && !WindowShouldClose())
                {
                    if (step == 0)
                    {
                        if (getPlayerName_snake(s1, ""))
                            step = 1;
                        else
                            cancel = true; // back -> game mode menu
                    }
                    else
                    {
                        if (getPlayerColor_snake(s1, ""))
                            step = 2;
                        else
                            cancel = true; // back -> game mode menu
                    }
                }
                if (cancel)
                    continue;
                if (WindowShouldClose())
                    break;

                SnakeGame s_game(s1);
                switch (mode)
                {
                case 1:
                {
                    while (!WindowShouldClose())
                    {
                        setMobileContext(MOBILE_CTX_SNAKE_GAME);
                        int r = s_game.Default_mode();
                        setMobileContext(MOBILE_CTX_SNAKE);
                        if (r == 0)
                            break;
                    }
                    break;
                }
                case 2:
                {
                    while (!WindowShouldClose())
                    {
                        setMobileContext(MOBILE_CTX_SNAKE_GAME);
                        int r1 = s_game.play_gui(1);
                        setMobileContext(MOBILE_CTX_SNAKE);
                        if (r1 == 0)
                            break;
                        if (r1 == -1)
                            continue;
                        setMobileContext(MOBILE_CTX_SNAKE_GAME);
                        int r2 = s_game.play_gui(2);
                        setMobileContext(MOBILE_CTX_SNAKE);
                        if (r2 == 0)
                            break;
                        if (r2 == -1)
                            continue;
                        setMobileContext(MOBILE_CTX_SNAKE_GAME);
                        int r3 = s_game.play_gui(3);
                        setMobileContext(MOBILE_CTX_SNAKE);
                        if (r3 == 0)
                            break;
                        break;
                    }
                    break;
                }
                }
                BeginDrawing();
                EndDrawing();
                break; // game finished -> back to main menu
            }
            break;
        }

        case 4:
        {
            setMobileContext(MOBILE_CTX_PONG_AI);
            bool exitToMain = false;
            while (!exitToMain && !WindowShouldClose())
            {
                setMobileContext(MOBILE_CTX_MENU);
                int mode = showmenu_pong();
                if (mode != 1 && mode != 2)
                    break;
                setMobileContext(mode == 1 ? MOBILE_CTX_PONG_PVP : MOBILE_CTX_PONG_AI);

                Ball b(0, 0, 0, 0, 0);
                if (mode == 1)
                {
                    // Setup: P1 name -> P1 color -> P2 name -> P2 color -> score limit
                    bool cancel = false;
                    int step = 0, t = 0;
                    while (!cancel && step < 5 && !WindowShouldClose())
                    {
                        if (step == 0)
                        {
                            if (getPlayerName_pong(p1, "Player 1 - Controls: W / S"))
                                step = 1;
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else if (step == 1)
                        {
                            if (getPlayerColor_pong(p1))
                                step = 2;
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else if (step == 2)
                        {
                            if (getPlayerName_pong(p2, "Player 2 - Controls: UP / DOWN"))
                                step = 3;
                            else
                                step = 1; // back -> P1 color
                        }
                        else if (step == 3)
                        {
                            if (getPlayerColor_pong(p2))
                                step = 4;
                            else
                                step = 1; // back -> P1 color (P2 name is automatic)
                        }
                        else
                        {
                            int r = setThreshold_pong();
                            setMobileContext(MOBILE_CTX_PONG_PVP);
                            if (r != -1)
                            {
                                t = r;
                                step = 5;
                            }
                            else
                                step = 3; // back -> P2 color
                        }
                    }
                    if (cancel)
                        continue;
                    if (WindowShouldClose())
                        break;

                    Pong pgame(p1, p2, b, t);
                    while (!WindowShouldClose())
                    {
                        setMobileContext(MOBILE_CTX_PONG_GAME_PVP);
                        pgame.playGame_pvp();
                        setMobileContext(MOBILE_CTX_PONG_PVP);
                        int r = showPostGame_menu_pong(p1, p2, pgame.getGamesP1(), pgame.getGamesP2());
                        if (r == 1)
                        {
                            exitToMain = true;
                            break;
                        }
                    }
                }
                else
                {
                    // Setup: P1 name -> P1 color -> AI difficulty -> score limit
                    bool cancel = false;
                    int step = 0, t = 0, diff = 1;
                    while (!cancel && step < 4 && !WindowShouldClose())
                    {
                        if (step == 0)
                        {
                            if (getPlayerName_pong(p1, "Player - Controls: W / S"))
                                step = 1;
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else if (step == 1)
                        {
                            if (getPlayerColor_pong(p1))
                                step = 2;
                            else
                                cancel = true; // back -> game mode menu
                        }
                        else if (step == 2)
                        {
                            int d = showAiMenu_pong();
                            if (d == 1 || d == 2)
                            {
                                diff = d;
                                step = 3;
                            }
                            else
                                step = 1; // back -> P1 color
                        }
                        else
                        {
                            int r = setThreshold_pong();
                            setMobileContext(MOBILE_CTX_PONG_AI);
                            if (r != -1)
                            {
                                t = r;
                                step = 4;
                            }
                            else
                                step = 2; // back -> AI difficulty
                        }
                    }
                    if (cancel)
                        continue;
                    if (WindowShouldClose())
                        break;

                    p2.setName("AI");
                    Pong pgame(p1, p2, b, t, diff);
                    while (!WindowShouldClose())
                    {
                        setMobileContext(MOBILE_CTX_PONG_GAME_AI);
                        pgame.playGame_ai();
                        setMobileContext(MOBILE_CTX_PONG_AI);
                        int r = showPostGame_menu_pong(p1, p2, pgame.getGamesP1(), pgame.getGamesP2());
                        if (r == 1)
                        {
                            exitToMain = true;
                            break;
                        }
                    }
                }
            }
            BeginDrawing();
            EndDrawing();
            break;
        }

        case 5:
        {
            setMobileContext(MOBILE_CTX_TETRIS);
            // Tetris has its own start screen and post-game high-score screen.
            playTetris();
            break;
        }

        case 6:
        {
            setMobileContext(MOBILE_CTX_SPACE_MENU);
            // Space Invaders: name/color setup, 5-level campaign and in-memory
            // leaderboard, then back to the main menu.
            playSpaceInvaders();
            break;
        }
        }
    }

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
