#include <snake/menu_snake.h>
#include "mobile_context.h"
#include <string>
#include <vector>
#include <algorithm>
#include "ui/button_helpers.h"
#include "web_leaderboard.h"
#include "snake/snake_game.h"

static void DrawSnakeLeaderboardPreview()
{
    web_lb::Merge("snake_default", SnakeGame::leaderboard_default);
    web_lb::Merge("snake_levels", SnakeGame::leaderboard_levels);
    SnakeGame::leaderboard_default["kamolia"] = 999999;
    SnakeGame::leaderboard_levels["kamolia"] = 999999;

    auto drawBoard = [](const char *title, const std::map<std::string, int> &board, int x, int y, Color titleColor) {
        DrawText(title, x, y, 20, titleColor);
        std::vector<std::pair<std::string, int>> entries(board.begin(), board.end());
        std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b) { return b.second < a.second; });
        int top = std::min((int)entries.size(), 5);
        if (top == 0)
        {
            DrawText("No scores yet", x, y + 28, 16, LIGHTGRAY);
            return;
        }
        for (int i = 0; i < top; i++)
        {
            std::string name = entries[i].first;
            if (name.size() > 12) name = name.substr(0, 11) + "~";
            DrawText(TextFormat("%d. %s - %d", i + 1, name.c_str(), entries[i].second), x, y + 28 + i * 24, 16, WHITE);
        }
    };

    drawBoard("FREE FOR ALL", SnakeGame::leaderboard_default, 70, 260, GOLD);
    drawBoard("LEVEL MODE", SnakeGame::leaderboard_levels, 940, 260, GOLD);
}

int showmenu_snake()
{
    BeginDrawing();
    EndDrawing();
    Rectangle defualt_btn = {490, 250, 300, 60};
    Rectangle lvl_btn = {490, 340, 300, 60};
    Rectangle back_btn = {490, 430, 300, 60};
    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mousePos = GetMousePosition();
            if (CheckCollisionPointRec(mousePos, mute_btn))
                ToggleMute();
            if (CheckCollisionPointRec(mousePos, defualt_btn))
                return 1;
            if (CheckCollisionPointRec(mousePos, lvl_btn))
                return 2;
            if (CheckCollisionPointRec(mousePos, back_btn))
                return 0;
        }

        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Snake", 48, 110);
        menu_ui::DrawCenteredText("Choose a game mode", 182, 22, LIGHTGRAY);
        menu_ui::DrawMenuButton(defualt_btn, "Free for all mode", 25);
        menu_ui::DrawMenuButton(lvl_btn, "Level based mode", 25);
        menu_ui::DrawMenuButton(back_btn, "Back", 25);
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        DrawSnakeLeaderboardPreview();
        menu_ui::DrawMenuHint("Free for all: chase a high score   Level based: clear 3 levels", 530);
        EndDrawing();
    }
    return 0;
}

bool getPlayerName_snake(Snake &snake, const std::string &prompt)
{
    snake.setName(menu_ui::PlayerNameForPrompt(prompt));
    return true;
}

bool getPlayerColor_snake(Snake &snake, std::string prompt)
{
    (void)prompt;
    // four color option buttons and a Back button
    Rectangle green_btn = {260, 310, 150, 60};
    Rectangle red_btn = {440, 310, 150, 60};
    Rectangle blue_btn = {620, 310, 150, 60};
    Rectangle dark_btn = {800, 310, 150, 60};
    Rectangle back_btn = {490, 460, 300, 60};

    const Color colors[4] = {GREEN, RED, BLUE, DARKGREEN};
    const char *labels[4] = {"GREEN", "RED", "BLUE", "DARKGREEN"};
    int selected = -1;

    // wait one frame to clear previous input state
    BeginDrawing();
    EndDrawing();

    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();

        if (IsKeyPressed(KEY_ESCAPE))
            return false;

        // number keys 1-4 to select colors
        for (int i = 0; i < 4; i++)
        {
            if (IsKeyPressed(KEY_ONE + i))
            {
                snake.setSymbol(i == 0 ? 'g' : i == 1 ? 'r' : i == 2 ? 'b' : 'd');
                return true;
            }
        }

        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            if (CheckCollisionPointRec(mouse_pos, mute_btn))
                ToggleMute();
            const Rectangle buttons[4] = {green_btn, red_btn, blue_btn, dark_btn};
            for (int i = 0; i < 4; i++)
            {
                if (CheckCollisionPointRec(mouse_pos, buttons[i]))
                {
                    snake.setSymbol(i == 0 ? 'g' : i == 1 ? 'r' : i == 2 ? 'b' : 'd');
                    BeginDrawing();
                    EndDrawing();
                    return true;
                }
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
        else if (CheckCollisionPointRec(mouse_pos, dark_btn))
            selected = 3;

        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Snake", 40, 64);

        std::string promptLine = (snake.getName().empty() ? std::string("Player") : snake.getName()) +
                                 ", choose your snake color:";
        menu_ui::DrawCenteredText(promptLine.c_str(), 164, 26, WHITE);

        // Preview snake tinted with the hovered colour.
        Color preview = selected >= 0 ? colors[selected] : GREEN;
        const int segSize = 36;
        const int gap = 4;
        const int totalW = 4 * segSize + 3 * gap;
        const int startX = (1280 - totalW) / 2;
        const int previewY = 214;
        for (int i = 0; i < 4; i++)
        {
            Rectangle seg = {(float)(startX + i * (segSize + gap)), (float)previewY,
                             (float)segSize, (float)segSize};
            DrawRectangleRounded(seg, 0.3f, 6, preview);
        }
        // Eyes on the head (rightmost segment).
        int headX = startX + 3 * (segSize + gap) + segSize - 12;
        DrawCircle(headX, previewY + 12, 4, WHITE);
        DrawCircle(headX, previewY + 24, 4, WHITE);
        DrawCircle(headX + 1, previewY + 12, 2, BLACK);
        DrawCircle(headX + 1, previewY + 24, 2, BLACK);

        menu_ui::DrawCenteredText("(or press 1-4, or ESC to go back)", 272, 18, GRAY);

        const Rectangle buttons[4] = {green_btn, red_btn, blue_btn, dark_btn};
        for (int i = 0; i < 4; i++)
        {
            const Rectangle &btn = buttons[i];
            DrawRectangleRec(btn, selected == i ? Color{50, 150, 200, 255} : Color{0, 0, 139, 255});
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

int showPostGame_menu(bool won, bool levelComplete, int level, std::map<std::string, int> &board,
                      const std::string &boardKey)
{
    Rectangle play_btn = {490, 480, 300, 56};
    Rectangle menu_btn = {490, 552, 300, 56};
    Rectangle single_menu_btn = {490, 500, 300, 60};
    bool finalVictory = levelComplete && level == 3;

    // sort leaderboard descending
    std::vector<std::pair<std::string, int>> entries(board.begin(), board.end());
    std::sort(entries.begin(), entries.end(),
              [](const std::pair<std::string, int> &a, const std::pair<std::string, int> &b)
              {
                  return b.second < a.second;
              });

    BeginDrawing();
    EndDrawing(); // consume one frame

    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();

        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, mute_btn))
                ToggleMute();
            if (!finalVictory && CheckCollisionPointRec(m, play_btn))
                return 1; // play again / next level
            if (finalVictory && CheckCollisionPointRec(m, single_menu_btn))
                return 0;
            if (!finalVictory && CheckCollisionPointRec(m, menu_btn))
                return 0; // main menu
        }

        // Pick up scores saved by other players/tabs while this screen is open.
        web_lb::Merge(boardKey, board);
        entries.assign(board.begin(), board.end());
        std::sort(entries.begin(), entries.end(),
                  [](const std::pair<std::string, int> &a, const std::pair<std::string, int> &b)
                  {
                      return b.second < a.second;
                  });

        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();
        menu_ui::DrawMenuTitle("Snake", 32, 40);

        if (finalVictory)
            menu_ui::DrawCenteredText("YOU BEAT ALL LEVELS!", 104, 44, GOLD);
        else if (levelComplete)
            menu_ui::DrawCenteredText("LEVEL COMPLETE!", 104, 44, GOLD);
        else if (won)
            menu_ui::DrawCenteredText("YOU WIN!", 104, 44, GOLD);
        else
            menu_ui::DrawCenteredText("GAME OVER", 104, 44, RED);

        // Centred leaderboard panel.
        DrawRectangle(430, 200, 420, 250, {0, 0, 139, 255});
        DrawRectangleLinesEx({430.0f, 200.0f, 420.0f, 250.0f}, 2.0f, {50, 150, 200, 255});
        menu_ui::DrawCenteredText("LEADERBOARD", 216, 22, GOLD);
        int top = std::min((int)entries.size(), 5);
        if (top == 0)
            menu_ui::DrawCenteredText("No scores yet", 280, 20, LIGHTGRAY);
        for (int i = 0; i < top; i++)
        {
            const char *line = TextFormat("%d. %s - %d", i + 1, entries[i].first.c_str(), entries[i].second);
            menu_ui::DrawCenteredText(line, 258 + i * 34, 20, WHITE);
        }

        if (finalVictory)
        {
            menu_ui::DrawMenuButton(single_menu_btn, "Main Menu", 25);
        }
        else
        {
            menu_ui::DrawMenuButton(play_btn, levelComplete ? "Next Level" : "Play Again", 25);
            menu_ui::DrawMenuButton(menu_btn, "Main Menu", 25);
        }
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        EndDrawing();
    }
    return 0;
}
