#include "pong/menu_pong.h"
#include "mobile_context.h"
#include "ui/button_helpers.h"
#include <string>
extern bool mutedBGm;
extern Music bgm;
extern Rectangle mute_btn;
extern int STAR_COUNT;
extern float starX[], starY[], starSpeed[], starSize[];
extern float rocketX, rocketY, rocketSpeed;

int showmenu_pong()
{
    BeginDrawing();
    EndDrawing();
    Rectangle pvp = {490, 250, 300, 60};
    Rectangle ai = {490, 340, 300, 60};
    Rectangle back = {490, 430, 300, 60};
    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mousePos = GetMousePosition();
            if (CheckCollisionPointRec(mousePos, mute_btn))
                ToggleMute();
            if (CheckCollisionPointRec(mousePos, pvp))
                return 1;
            if (CheckCollisionPointRec(mousePos, ai))
                return 2;
            if (CheckCollisionPointRec(mousePos, back))
                return 0;
        }

        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Pong", 48, 110);
        menu_ui::DrawCenteredText("Choose a game mode", 182, 22, LIGHTGRAY);
        menu_ui::DrawMenuButton(pvp, "Player vs Player", 25);
        menu_ui::DrawMenuButton(ai, "Player vs AI", 25);
        menu_ui::DrawMenuButton(back, "Back", 25);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        menu_ui::DrawMenuHint("First to the score limit wins the match", 530);
        EndDrawing();
    }
    return 0;
}

int showAiMenu_pong()
{
    Rectangle easy_btn = {490, 250, 300, 60};
    Rectangle hard_btn = {490, 340, 300, 60};
    Rectangle back_btn = {490, 430, 300, 60};
    // wait one frame to clear mouse state from previous menu to avoid skipping the menu
    BeginDrawing();
    EndDrawing();
    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mousePos = GetMousePosition();
            if (CheckCollisionPointRec(mousePos, mute_btn))
                ToggleMute();
            if (CheckCollisionPointRec(mousePos, easy_btn))
                return 1;
            if (CheckCollisionPointRec(mousePos, hard_btn))
                return 2;
            if (CheckCollisionPointRec(mousePos, back_btn))
                return 0;
        }
        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Pong", 48, 110);
        menu_ui::DrawCenteredText("Choose AI difficulty", 182, 22, LIGHTGRAY);
        menu_ui::DrawMenuButton(easy_btn, "Easy", 25);
        menu_ui::DrawMenuButton(hard_btn, "Hard", 25);
        menu_ui::DrawMenuButton(back_btn, "Back", 25);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        menu_ui::DrawMenuHint("Easy tracks the ball - Hard predicts the bounce", 530);
        EndDrawing();
    }
    return 0;
}

bool getPlayerName_pong(Player &p, const std::string prompt)
{
    p.setName(menu_ui::PlayerNameForPrompt(prompt));
    return true;
}

int showPostGame_menu_pong(Player p1, Player p2, int g1, int g2)
{
    Rectangle again_btn = {490, 486, 300, 56};
    Rectangle back_btn = {490, 558, 300, 56};
    BeginDrawing();
    EndDrawing();
    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();
        if (IsKeyPressed(KEY_ESCAPE))
            return 1;
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mousePos = GetMousePosition();
            if (CheckCollisionPointRec(mousePos, mute_btn))
                ToggleMute();
            if (CheckCollisionPointRec(mousePos, again_btn))
                return 2;
            if (CheckCollisionPointRec(mousePos, back_btn))
                return 1;
        }
        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Pong", 32, 40);
        menu_ui::DrawCenteredText("GAME OVER", 104, 46, RED);

        std::string winner = (p1.getScore() > p2.getScore() ? p1.getName() : p2.getName()) + " wins!";
        menu_ui::DrawCenteredText(winner.c_str(), 164, 28, YELLOW);

        // Centred score panel.
        DrawRectangle(410, 214, 460, 220, {0, 0, 139, 255});
        DrawRectangleLinesEx({410.0f, 214.0f, 460.0f, 220.0f}, 2.0f, {50, 150, 200, 255});
        menu_ui::DrawCenteredText("MATCH SCORES", 230, 22, {50, 150, 200, 255});
        std::string p1Line = p1.getName() + ": " + std::to_string(p1.getScore());
        std::string p2Line = p2.getName() + ": " + std::to_string(p2.getScore());
        menu_ui::DrawCenteredText(p1Line.c_str(), 274, 25, YELLOW);
        menu_ui::DrawCenteredText(p2Line.c_str(), 312, 25, YELLOW);

        menu_ui::DrawCenteredText("SERIES", 358, 20, {50, 150, 200, 255});
        std::string seriesLine = p1.getName() + " " + std::to_string(g1) + "  -  " +
                                 std::to_string(g2) + " " + p2.getName();
        menu_ui::DrawCenteredText(seriesLine.c_str(), 390, 22, WHITE);

        menu_ui::DrawMenuButton(again_btn, "Play Again", 25);
        menu_ui::DrawMenuButton(back_btn, "Main Menu", 25);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        EndDrawing();
    }
    return 1;
}

bool getPlayerColor_pong(Player &p)
{
    Rectangle green_btn = {260, 330, 150, 60};
    Rectangle red_btn = {440, 330, 150, 60};
    Rectangle blue_btn = {620, 330, 150, 60};
    Rectangle white = {800, 330, 150, 60};
    Rectangle back_btn = {490, 470, 300, 60};
    int selected = -1; // no color initially selected

    // wait one frame to clear previous input state
    BeginDrawing();
    EndDrawing();
    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();

        if (IsKeyPressed(KEY_ESCAPE))
            return false;
        if (IsKeyPressed(KEY_ONE))
        {
            p.setSymbol('g');
            return true;
        }
        if (IsKeyPressed(KEY_TWO))
        {
            p.setSymbol('r');
            return true;
        }
        if (IsKeyPressed(KEY_THREE))
        {
            p.setSymbol('b');
            return true;
        }
        if (IsKeyPressed(KEY_FOUR))
        {
            p.setSymbol('w');
            return true;
        }
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            if (CheckCollisionPointRec(mouse_pos, mute_btn))
                ToggleMute();
            if (CheckCollisionPointRec(mouse_pos, green_btn))
            {
                p.setSymbol('g');
                BeginDrawing();
                EndDrawing();
                return true;
            }
            if (CheckCollisionPointRec(mouse_pos, red_btn))
            {
                p.setSymbol('r');
                BeginDrawing();
                EndDrawing();
                return true;
            }
            if (CheckCollisionPointRec(mouse_pos, blue_btn))
            {
                p.setSymbol('b');
                BeginDrawing();
                EndDrawing();
                return true;
            }
            if (CheckCollisionPointRec(mouse_pos, white))
            {
                p.setSymbol('w');
                BeginDrawing();
                EndDrawing();
                return true;
            }
            if (CheckCollisionPointRec(mouse_pos, back_btn))
            {
                BeginDrawing();
                EndDrawing();
                return false;
            }
        }
        Vector2 mouse_pos = GetMousePosition();
        selected = -1;
        if (CheckCollisionPointRec(mouse_pos, green_btn))
            selected = 0;
        else if (CheckCollisionPointRec(mouse_pos, red_btn))
            selected = 1;
        else if (CheckCollisionPointRec(mouse_pos, blue_btn))
            selected = 2;
        else if (CheckCollisionPointRec(mouse_pos, white))
            selected = 3;

        const Color colors[4] = {GREEN, RED, BLUE, WHITE};
        const char *labels[4] = {"GREEN", "RED", "BLUE", "WHITE"};

        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Pong", 40, 64);
        menu_ui::DrawCenteredText((p.getName() + ", choose your paddle color:").c_str(), 164, 26, WHITE);

        // Hover preview of the paddle in the highlighted colour.
        Color preview = selected >= 0 ? colors[selected] : WHITE;
        DrawRectangleRec({627.0f, 204.0f, 26.0f, 72.0f}, preview);

        menu_ui::DrawCenteredText("(or press 1-4, or ESC to go back)", 288, 18, GRAY);

        const Rectangle buttons[4] = {green_btn, red_btn, blue_btn, white};
        for (int i = 0; i < 4; i++)
        {
            const Rectangle &btn = buttons[i];
            DrawRectangleRec(btn, selected == i ? Color{50, 150, 200, 255} : DARKBLUE);
            int fontSize = (i == 3) ? 24 : 30;
            int textW = MeasureText(labels[i], fontSize);
            DrawText(labels[i],
                     btn.x + (btn.width - textW) / 2,
                     btn.y + (btn.height - fontSize) / 2,
                     fontSize, colors[i]);
        }

        menu_ui::DrawMenuButton(back_btn, "Back", 25);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        EndDrawing();
    }
    return false;
}

int setThreshold_pong()
{
    setMobileContext(MOBILE_CTX_PONG_SCORE);
    std::string input = "";
    std::string error = "";
    Rectangle back_btn = {490, 470, 300, 60};
    Rectangle cont_btn = {490, 382, 300, 60};
    const int boxX = 440;
    const int boxY = 276;
    const int boxW = 400;
    const int boxH = 62;
    BeginDrawing();
    EndDrawing();

    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();
        if (IsKeyPressed(KEY_ESCAPE))
            return -1;

        int key = GetCharPressed();

        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON) and CheckCollisionPointRec(GetMousePosition(), cont_btn))
        {
            if (input.empty())
            {
                error = "Please enter a number!";
            }
            else
            {
                int val = std::stoi(input);
                if (val < 1 || val > 8)
                {
                    error = "Enter a number between 1 and 8!";
                    input = "";
                }
                else
                {
                    return val;
                }
            }
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !input.empty())
        {
            input.pop_back();
            error = "";
        }
        if (IsKeyPressed(KEY_ENTER) && !input.empty())
        {
            int val = std::stoi(input);
            if (val < 1 || val > 8)
            {
                error = "Enter a number between 1 and 8!";
                input = "";
            }
            else
            {
                return val;
            }
        }
        if (key >= '1' && key <= '9' && input.size() < 1)
        {
            input += (char)key;
            error = "";
        }
        // Also accept key presses (not only char events) so mobile on-screen
        // keypads / synthetic key events work on web builds.
        for (int d = 1; d <= 8; d++)
        {
            if (IsKeyPressed((KeyboardKey)(KEY_ZERO + d)) && input.size() < 1)
            {
                input += (char)('0' + d);
                error = "";
            }
        }
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, mute_btn))
                ToggleMute();
            if (CheckCollisionPointRec(m, back_btn))
            {
                BeginDrawing();
                EndDrawing();
                return -1;
            }
        }

        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Pong", 48, 84);
        menu_ui::DrawCenteredText("Set Score Limit", 176, 28, SKYBLUE);
        menu_ui::DrawCenteredText("Enter max score (1-8):", 236, 24, WHITE);

        DrawRectangleRec({(float)boxX, (float)boxY, (float)boxW, (float)boxH}, {0, 0, 139, 255});
        DrawRectangleLinesEx({(float)boxX, (float)boxY, (float)boxW, (float)boxH},
                             2.0f, {50, 150, 200, 255});
        if (input.empty())
        {
            menu_ui::DrawCenteredText("1 - 8", boxY + 19, 24, GRAY);
        }
        else
        {
            int inputW = MeasureText(input.c_str(), 36);
            DrawText(input.c_str(), boxX + (boxW - inputW) / 2, boxY + 13, 36, YELLOW);
        }
        if (!error.empty())
            menu_ui::DrawCenteredText(error.c_str(), 346, 20, RED);
        menu_ui::DrawMenuButton(cont_btn, "Continue", 25);
        menu_ui::DrawMenuButton(back_btn, "Back", 25);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        menu_ui::DrawMenuHint("Enter = Continue   Esc = Back", 590);
        EndDrawing();
    }
    return -1;
}
