#ifndef BUTTON_HELPERS_H
#define BUTTON_HELPERS_H

#include "raylib.h"

namespace menu_ui
{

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
