#ifndef BUTTON_HELPERS_H
#define BUTTON_HELPERS_H

#include "raylib.h"
#include <cmath>
#include <string>

#ifndef PLATFORM_WEB
extern std::string currentArcadeUser;
#else
#include <emscripten.h>
#endif

extern bool mutedBGm;
extern Music bgm;
extern Rectangle mute_btn;
extern int STAR_COUNT;
extern float starX[], starY[], starSpeed[], starSize[];
extern float rocketX, rocketY, rocketSpeed;

namespace menu_ui
{
    // The account used for this session. On desktop it comes from users.txt;
    // on the web build it is read from the Firebase login overlay.
    inline std::string GetLoggedInPlayerName()
    {
#ifdef PLATFORM_WEB
        char buffer[32] = {0};
        EM_ASM({
            var username = "";
            try {
                if (window.arcadeAuth && window.arcadeAuth.currentUser)
                    username = String(window.arcadeAuth.currentUser.username || "");
            } catch (e) {}
            var ptr = $0;
            for (var i = 0; i < username.length && i < 31; i++)
                HEAPU8[ptr + i] = username.charCodeAt(i) & 0xff;
            HEAPU8[ptr + Math.min(username.length, 31)] = 0;
        }, buffer);
        std::string name(buffer);
        return name.empty() ? std::string("kamolia") : name;
#else
        return currentArcadeUser.empty() ? std::string("kamolia") : currentArcadeUser;
#endif
    }

    // Games no longer ask for a username: player 1 uses the logged-in name,
    // and a local player 2 is simply called "Player 2".
    inline std::string PlayerNameForPrompt(const std::string &prompt)
    {
        if (prompt.find("Player 2") != std::string::npos)
            return "Player 2";
        return GetLoggedInPlayerName();
    }

    inline Color ButtonFill(bool hovered)
    {
        return hovered ? Color{50, 150, 200, 255} : DARKBLUE;
    }

    inline void DrawMenuButton(const Rectangle &button, const char *label, int font_size, Color text_color = WHITE)
    {
        const Vector2 mouse = GetMousePosition();
        const bool hovered = CheckCollisionPointRec(mouse, button);
        const Rectangle fill = hovered
                                   ? Rectangle{button.x - 2, button.y - 2, button.width + 4, button.height + 4}
                                   : button;

        DrawRectangleRec(fill, ButtonFill(hovered));

        const int label_width = MeasureText(label, font_size);
        DrawText(label,
                 fill.x + (fill.width - label_width) / 2,
                 fill.y + (fill.height - font_size) / 2,
                 font_size,
                 text_color);
    }

    // Shared menu helpers so every game has the same centred look.
    inline void UpdateMenuMusic()
    {
        UpdateMusicStream(bgm);
        if (mutedBGm)
            PauseMusicStream(bgm);
        else
            ResumeMusicStream(bgm);
    }

    inline void UpdateAnimatedMenuBackground()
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
    }

    inline void DrawAnimatedMenuBackground()
    {
        ClearBackground({20, 20, 40, 255});
        for (int i = 0; i < STAR_COUNT; i++)
            DrawCircle(starX[i], starY[i], starSize[i], {255, 255, 255, 180});
        DrawRectanglePro({rocketX, rocketY, 40, 20}, {20, 10}, -25.0f, DARKGRAY);
        DrawTriangle({rocketX + 28, rocketY - 8}, {rocketX + 28, rocketY + 8}, {rocketX + 48, rocketY}, RED);
        DrawTriangle({rocketX - 10, rocketY - 5}, {rocketX - 10, rocketY + 5}, {rocketX - 25, rocketY}, ORANGE);
        DrawCircle(rocketX + 10, rocketY, 5, SKYBLUE);
    }

    inline void DrawCenteredText(const char *text, int y, int font_size, Color color)
    {
        int width = MeasureText(text, font_size);
        DrawText(text, (GetScreenWidth() - width) / 2, y, font_size, color);
    }

    inline void DrawMenuTitle(const char *title, int font_size = 40, int y = 140)
    {
        DrawCenteredText(title, y, font_size, WHITE);
    }

    inline void DrawMenuHint(const char *hint, int y = 610)
    {
        DrawCenteredText(hint, y, 18, GRAY);
    }

    // Shared pause button label used by every game.
    inline const char *PauseButtonLabel()
    {
        return "PAUSE (P)";
    }

    // Shared pause overlay: a centered panel covering 75% of the window,
    // combining the centered PAUSED screen from Pong with the dimmed overlay
    // used by Tetris and Space Invaders.
    inline void DrawPauseOverlay()
    {
        const float screen_w = (float)GetScreenWidth();
        const float screen_h = (float)GetScreenHeight();
        const Rectangle panel = {
            screen_w * 0.125f,
            screen_h * 0.125f,
            screen_w * 0.75f,
            screen_h * 0.75f};

        DrawRectangleRec(panel, Fade(Color{20, 20, 40, 255}, 0.94f));
        DrawRectangleLinesEx(panel, 4.0f, DARKBLUE);
        DrawRectangleLinesEx(
            {panel.x + 10.0f, panel.y + 10.0f, panel.width - 20.0f, panel.height - 20.0f},
            1.0f, Fade(WHITE, 0.25f));

        const char *title = "PAUSED";
        const int title_size = 56;
        const int title_w = MeasureText(title, title_size);
        DrawText(title,
                 (int)(panel.x + (panel.width - title_w) / 2.0f),
                 (int)(panel.y + panel.height * 0.30f),
                 title_size,
                 WHITE);

        const char *hint = "Press P or click PAUSE (P) to resume";
        const int hint_size = 24;
        const int hint_w = MeasureText(hint, hint_size);
        DrawText(hint,
                 (int)(panel.x + (panel.width - hint_w) / 2.0f),
                 (int)(panel.y + panel.height * 0.50f),
                 hint_size,
                 LIGHTGRAY);
    }

}

#endif
