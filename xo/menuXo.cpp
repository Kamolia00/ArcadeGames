#include "xo/xo.h"
#include "xo/menuXo.h"
#include "connect 4/connect4.h"
#include "connect 4/menuC4.h"
#include "player stuff/player.h"
#include "player stuff/valid_input.h"
#include "ui/button_helpers.h"
#include <string>

// menu
int showmenu()
{
    BeginDrawing();
    EndDrawing();
    // buttons
    Rectangle pvp_btn = {490, 250, 300, 60};
    Rectangle ai_btn = {490, 340, 300, 60};
    Rectangle back_btn = {490, 430, 300, 60};

    for (int i = 0; i < STAR_COUNT; i++)
    {
        starX[i] = rand() % 1280;
        starY[i] = rand() % 720;
        starSpeed[i] = 0.5f + (rand() % 20) / 10.0f;
        starSize[i] = 1.0f + (rand() % 3);
    }
    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            if (CheckCollisionPointRec(mouse_pos, mute_btn))
                mutedBGm = !mutedBGm;
            if (CheckCollisionPointRec(mouse_pos, pvp_btn))
                return 1;
            if (CheckCollisionPointRec(mouse_pos, ai_btn))
                return 2;
            if (CheckCollisionPointRec(mouse_pos, back_btn))
                return -1;
        }
        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Tic-Tac-Toe", 48, 110);
        menu_ui::DrawCenteredText("Choose a game mode", 182, 22, LIGHTGRAY);
        menu_ui::DrawMenuButton(pvp_btn, "Play PvP", 25);
        menu_ui::DrawMenuButton(ai_btn, "Play AI", 25);
        menu_ui::DrawMenuButton(back_btn, "Back", 25);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        menu_ui::DrawMenuHint("Play against a friend or the computer", 530);
        EndDrawing();
    }
    return 0;
}

int showAiMenu()
{
    Rectangle easy_btn = {490, 250, 300, 60};
    Rectangle hard_btn = {490, 340, 300, 60};
    Rectangle back_btn = {490, 430, 300, 60};
    for (int i = 0; i < STAR_COUNT; i++)
    {
        starX[i] = rand() % 1280;
        starY[i] = rand() % 720;
        starSpeed[i] = 0.5f + (rand() % 20) / 10.0f;
        starSize[i] = 1.0f + (rand() % 3);
    }
    // wait one frame to clear mouse state from previous menu to avoid skipping the menu
    BeginDrawing();
    EndDrawing();
    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            if (CheckCollisionPointRec(mouse_pos, mute_btn))
                mutedBGm = !mutedBGm;
            if (CheckCollisionPointRec(mouse_pos, easy_btn))
                return 1;
            if (CheckCollisionPointRec(mouse_pos, hard_btn))
                return 2;
            if (CheckCollisionPointRec(mouse_pos, back_btn))
                return 0;
        }

        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Tic-Tac-Toe", 48, 110);
        menu_ui::DrawCenteredText("Choose AI difficulty", 182, 22, LIGHTGRAY);
        menu_ui::DrawMenuButton(easy_btn, "Easy", 25);
        menu_ui::DrawMenuButton(hard_btn, "Hard", 25);
        menu_ui::DrawMenuButton(back_btn, "Back", 25);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        menu_ui::DrawMenuHint("Easy plays randomly - Hard plays to win", 530);
        EndDrawing();
    }
    return 0;
}

int showPostGameMenu(Player &p1, Player &p2, const std::string &result)
{
    Rectangle same_btn = {490, 480, 300, 56};
    Rectangle main_btn = {490, 552, 300, 56};
    for (int i = 0; i < STAR_COUNT; i++)
    {
        starX[i] = rand() % 1280;
        starY[i] = rand() % 720;
        starSpeed[i] = 0.5f + (rand() % 20) / 10.0f;
        starSize[i] = 1.0f + (rand() % 3);
    }

    BeginDrawing();
    EndDrawing();
    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();
        if (IsKeyPressed(KEY_ESCAPE))
            return 0;
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            if (CheckCollisionPointRec(mouse_pos, mute_btn))
                mutedBGm = !mutedBGm;
            if (CheckCollisionPointRec(mouse_pos, same_btn))
                return 1;
            if (CheckCollisionPointRec(mouse_pos, main_btn))
                return 0;
        }
        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Tic-Tac-Toe", 32, 40);
        menu_ui::DrawCenteredText("GAME OVER", 104, 46, RED);
        if (!result.empty())
            menu_ui::DrawCenteredText(result.c_str(), 168, 28, YELLOW);

        // Centred score panel.
        DrawRectangle(430, 222, 420, 190, {0, 0, 139, 255});
        DrawRectangleLinesEx({430.0f, 222.0f, 420.0f, 190.0f}, 2.0f, {50, 150, 200, 255});
        menu_ui::DrawCenteredText("SCORES", 238, 22, {50, 150, 200, 255});
        std::string p1Line = p1.getName() + " (" + std::string(1, p1.getSymbol()) + "): " +
                             std::to_string(p1.getScore());
        std::string p2Line = p2.getName() + " (" + std::string(1, p2.getSymbol()) + "): " +
                             std::to_string(p2.getScore());
        menu_ui::DrawCenteredText(p1Line.c_str(), 286, 25, YELLOW);
        menu_ui::DrawCenteredText(p2Line.c_str(), 332, 25, YELLOW);

        menu_ui::DrawMenuButton(same_btn, "Play Again", 25);
        menu_ui::DrawMenuButton(main_btn, "Main Menu", 25);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        EndDrawing();
    }
    return 0;
}

// user input
bool getPlayerName(Player &p, const std::string &prompt)
{
    std::string name;
    if (menu_ui::RunNameEntryScreen("Tic-Tac-Toe", prompt, name))
    {
        p.setName(name);
        return true;
    }
    return false;
}

// now returns bool: true = symbol chosen, false = user pressed Back/ESC
bool getPlayerSymbol(Player &p, std::string prompt)
{
    Rectangle x_btn = {470, 300, 150, 70};
    Rectangle o_btn = {660, 300, 150, 70};
    Rectangle back_btn = {490, 430, 300, 60};
    for (int i = 0; i < STAR_COUNT; i++)
    {
        starX[i] = rand() % 1280;
        starY[i] = rand() % 720;
        starSpeed[i] = 0.5f + (rand() % 20) / 10.0f;
        starSize[i] = 1.0f + (rand() % 3);
    }
    BeginDrawing();
    EndDrawing();
    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();

        if (IsKeyPressed(KEY_ESCAPE))
            return false;
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            if (CheckCollisionPointRec(mouse_pos, mute_btn))
                mutedBGm = !mutedBGm;
            if (CheckCollisionPointRec(mouse_pos, x_btn))
            {
                p.setSymbol('X');
                return true;
            }
            if (CheckCollisionPointRec(mouse_pos, o_btn))
            {
                p.setSymbol('O');
                return true;
            }
            if (CheckCollisionPointRec(mouse_pos, back_btn))
            {
                BeginDrawing();
                EndDrawing();
                return false;
            }
        }
        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Tic-Tac-Toe", 48, 84);
        std::string promptLine = prompt + " choose your symbol";
        menu_ui::DrawCenteredText(promptLine.c_str(), 204, 26, WHITE);
        menu_ui::DrawCenteredText("Pick X or O to play this match", 246, 18, GRAY);
        menu_ui::DrawMenuButton(x_btn, "X", 32, RED);
        menu_ui::DrawMenuButton(o_btn, "O", 32, GREEN);
        menu_ui::DrawMenuButton(back_btn, "Back", 25);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        menu_ui::DrawMenuHint("Esc = Back", 590);
        EndDrawing();
    }
    return false;
}
