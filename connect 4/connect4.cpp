#include "xo/xo.h"
#include "xo/menuXo.h"
#include "connect 4/connect4.h"
#include "connect 4/menuC4.h"
#include "player stuff/player.h"
#include "player stuff/valid_input.h"
#include "ui/button_helpers.h"

extern bool mutedBGm;
extern Music bgm;
extern Rectangle mute_btn;
extern bool mutedSFX;
extern Rectangle sfx_btn;
// const
connect4::connect4(Player &p1, Player &p2) : p1(p1), p2(p2)
{
    for (int i = 0; i < 7; i++)
    {
        for (int j = 0; j < 7; j++)
        {
            this->board[i][j] = ' ';
        }
    }
    ClickSfx = LoadSound("assets/sounds/c4.ogg");
}
connect4::~connect4()
{
    UnloadSound(ClickSfx);
}
void connect4::display_board()
{
    cout << "  1   2   3   4   5   6   7" << endl;
    for (int i = 0; i < 7; i++)
    {
        cout << "+---+---+---+---+---+---+---+" << endl;
        for (int j = 0; j < 7; j++)
        {
            cout << "| " << board[i][j] << " ";
        }
        cout << "|" << endl;
    }
    cout << "+---+---+---+---+---+---+---+" << endl;
}
bool connect4::check_win(char symbol)
{ // start with rows
    for (int i = 0; i < 7; i++)
    {
        for (int j = 0; j <= 3; j++)
        {
            if (board[i][j] == symbol && board[i][j + 1] == symbol && board[i][j + 2] == symbol && board[i][j + 3] == symbol and symbol != ' ')
            {
                return true;
            }
        }
    }
    // check columns
    for (int j = 0; j < 7; j++)
    {
        for (int i = 0; i <= 3; i++)
        {
            if (board[i][j] == symbol && board[i + 1][j] == symbol && board[i + 2][j] == symbol && board[i + 3][j] == symbol and symbol != ' ')
            {
                return true;
            }
        }
    }
    // check diagonals
    // check top-left to bottom-right
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (board[i][j] == symbol && board[i + 1][j + 1] == symbol && board[i + 2][j + 2] == symbol && board[i + 3][j + 3] == symbol and symbol != ' ')
            {
                return true;
            }
        }
    }
    // check top-right to bottom-left
    for (int i = 0; i < 4; i++)
    {
        for (int j = 3; j < 7; j++)
        {
            if (board[i][j] == symbol && board[i + 1][j - 1] == symbol && board[i + 2][j - 2] == symbol && board[i + 3][j - 3] == symbol and symbol != ' ')
            {
                return true;
            }
        }
    }
    return false;
}
bool connect4::check_draw()
{
    for (int i = 0; i < 7; i++)
    {
        if (board[0][i] == ' ')
        {
            return false;
        }
    }
    return true;
}
void connect4::player_move(Player &player)
{
    int col, row = -1;
    cout << player.getName() << " (" << player.getSymbol() << ") - Enter column (1-7): ";
    cin >> col;
    if (cin.fail())
    {
        input(col);
    }
    while (col < 1 or col > 7 or board[0][col - 1] != ' ')
    {
        cout << "Invalid column. Please try again." << endl;
        input(col);
    }
    for (int i = 6; i >= 0; i--)
    {
        if (board[i][col - 1] == ' ')
        {
            board[i][col - 1] = player.getSymbol();
            row = i;
            break;
        }
    }
}
void connect4::play_game()
{
    while (true)
    {
        display_board();
        player_move(p1);
        if (check_win(p1.getSymbol()))
        {
            display_board();
            cout << p1.getName() << " wins!" << endl;
            p1.incrementScore();
            break;
        }
        if (check_draw())
        {
            display_board();
            cout << "It's a draw!" << endl;
            break;
        }
        display_board();
        player_move(p2);
        if (check_win(p2.getSymbol()))
        {
            display_board();
            cout << p2.getName() << " wins!" << endl;
            p2.incrementScore();
            break;
        }
        if (check_draw())
        {
            display_board();
            cout << "It's a draw!" << endl;
            break;
        }
    }
}
void connect4::vs_ai_easy()
{
    while (true)
    {
        display_board();
        player_move(p1);
        if (check_win(p1.getSymbol()))
        {
            display_board();
            cout << p1.getName() << " wins!" << endl;
            p1.incrementScore();
            break;
        }
        if (check_draw())
        {
            display_board();
            cout << "It's a draw!" << endl;
            break;
        }
        int col;
        do
        {
            col = rand() % 7;
        } while (board[0][col] != ' ');
        for (int i = 6; i >= 0; i--)
        {
            if (board[i][col] == ' ')
            {
                board[i][col] = p2.getSymbol();
                break;
            }
        }
        if (check_win(p2.getSymbol()))
        {
            display_board();
            cout << p2.getName() << " wins!" << endl;
            p2.incrementScore();
            break;
        }
        if (check_draw())
        {
            display_board();
            cout << "It's a draw!" << endl;
            break;
        }
    }
}
int connect4::minimax(int depth, bool isMax, int alpha, int beta)
{
    if (depth == 0 || check_win(p1.getSymbol()) || check_win(p2.getSymbol()) || check_draw())
    {
        if (check_win(p2.getSymbol()))
            return depth + 10;
        else if (check_win(p1.getSymbol()))
            return -1 * (depth + 10);
        else
            return 0;
    }
    if (isMax)
    {
        int best = -1000;
        for (int i = 0; i < 7; i++)
        {
            if (board[0][i] == ' ')
            {
                int row;
                for (row = 6; row >= 0; row--)
                {
                    if (board[row][i] == ' ')
                    {
                        board[row][i] = p2.getSymbol();
                        break;
                    }
                }
                best = max(best, minimax(depth - 1, false, alpha, beta));
                board[row][i] = ' ';
                alpha = max(alpha, best);
                if (beta <= alpha)
                    break;
            }
        }
        return best;
    }
    else
    {
        int worst = 1000;
        for (int i = 0; i < 7; i++)
        {
            if (board[0][i] == ' ')
            {
                int row;
                for (row = 6; row >= 0; row--)
                {
                    if (board[row][i] == ' ')
                    {
                        board[row][i] = p1.getSymbol();
                        break;
                    }
                }
                worst = min(worst, minimax(depth - 1, true, alpha, beta));
                board[row][i] = ' ';
                beta = min(beta, worst);
                if (beta <= alpha)
                    break;
            }
        }
        return worst;
    }
}
int connect4::getBestMove(int depth)
{
    int order[] = {3, 2, 4, 1, 5, 0, 6};
    int bestVal = -1000;
    int bestCol = -1;
    for (int k = 0; k < 7; k++)
    {
        int i = order[k];
        if (board[0][i] == ' ')
        {
            int row;
            for (row = 6; row >= 0; row--)
            {
                if (board[row][i] == ' ')
                {
                    board[row][i] = p2.getSymbol();
                    break;
                }
            }
            int moveVal = minimax(depth - 1, false, -1000, 1000);
            board[row][i] = ' ';
            if (moveVal > bestVal)
            {
                bestCol = i;
                bestVal = moveVal;
            }
        }
    }
    return bestCol;
}
void connect4::vs_ai_hard()
{
    while (true)
    {
        if (p1.getSymbol() == 'X')
        {
            display_board();
            player_move(p1);
            if (check_win(p1.getSymbol()))
            {
                display_board();
                cout << p1.getName() << " wins!" << endl;
                p1.incrementScore();
                break;
            }
            if (check_draw())
            {
                display_board();
                cout << "It's a draw!" << endl;
                break;
            }
            int bestCol = getBestMove(12); // depth can be adjusted
            for (int i = 6; i >= 0; i--)
            {
                if (board[i][bestCol] == ' ')
                {
                    board[i][bestCol] = p2.getSymbol();
                    break;
                }
            }
            display_board();
            if (check_win(p2.getSymbol()))
            {
                display_board();
                cout << "ai wins!" << endl;
                p2.incrementScore();
                break;
            }
            if (check_draw())
            {
                display_board();
                cout << "It's a draw!" << endl;
                break;
            }
        }
        else
        {
            int bestCol = getBestMove(9); // depth can be adjusted
            for (int i = 6; i >= 0; i--)
            {
                if (board[i][bestCol] == ' ')
                {
                    board[i][bestCol] = p2.getSymbol();
                    break;
                }
            }
            display_board();
            if (check_win(p2.getSymbol()))
            {
                display_board();
                cout << "ai wins!" << endl;
                p2.incrementScore();
                break;
            }
            if (check_draw())
            {
                display_board();
                cout << "It's a draw!" << endl;
                break;
            }
            player_move(p1);
            if (check_win(p1.getSymbol()))
            {
                display_board();
                cout << p1.getName() << " wins!" << endl;
                p1.incrementScore();
                break;
            }
            if (check_draw())
            {
                display_board();
                cout << "It's a draw!" << endl;
                break;
            }
        }
    }
}
///////
void connect4::draw_board()
{
    // consts
    int startX = 374, startY = 92;
    int cellSize = 76;
    int cols = 7, rows = 7;
    int gridWidth = cellSize * cols;
    int gridHeight = cellSize * rows;
    Color lineColor = {100, 200, 255, 255};
    int thickness = 2;

    // border
    DrawLineEx({(float)startX, (float)startY}, {(float)(startX + gridWidth), (float)startY}, thickness, lineColor);
    DrawLineEx({(float)startX, (float)(startY + gridHeight)}, {(float)(startX + gridWidth), (float)(startY + gridHeight)}, thickness, lineColor);
    DrawLineEx({(float)startX, (float)startY}, {(float)startX, (float)(startY + gridHeight)}, thickness, lineColor);
    DrawLineEx({(float)(startX + gridWidth), (float)startY}, {(float)(startX + gridWidth), (float)(startY + gridHeight)}, thickness, lineColor);

    // vertical inner lines
    for (int j = 1; j < cols; j++)
        DrawLineEx({(float)(startX + j * cellSize), (float)startY}, {(float)(startX + j * cellSize), (float)(startY + gridHeight)}, thickness, lineColor);

    // horizontal inner lines
    for (int i = 1; i < rows; i++)
        DrawLineEx({(float)startX, (float)(startY + i * cellSize)}, {(float)(startX + gridWidth), (float)(startY + i * cellSize)}, thickness, lineColor);

    // circles and colors
    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            int cx = startX + j * cellSize + cellSize / 2;
            int cy = startY + i * cellSize + cellSize / 2;
            int radius = 27;

            if (board[i][j] == 'X')
                DrawCircle(cx, cy, radius, RED);
            else if (board[i][j] == 'O')
                DrawCircle(cx, cy, radius, YELLOW);
            else
                DrawCircle(cx, cy, radius, {20, 20, 40, 255});
        }
    }
}
void connect4::pvp_gui()
{
    Rectangle continue_btn = {490, 634, 300, 54};
    double gameOverTime = 0;
    char win = ' ';
    bool game_over = false;
    bool p1_turn = (p1.getSymbol() == 'X');
    const int startX = 374, startY = 92, cell_size = 76;
    const int gridHeight = cell_size * 7;
    string msg = " ";

    // animation
    bool animating = false;
    float animY = 0.0f;
    float animTargetY = 0.0f;
    int animCol = 0;
    int animTargetRow = 0;
    char animSymbol = ' ';
    const float animSpeed = 900.0f;

    // wasta cases
    int kamoliaMovesP1 = 0;
    int kamoliaMovesP2 = 0;

    while (!WindowShouldClose())
    {
        UpdateMusicStream(bgm);
        if (mutedBGm)
            PauseMusicStream(bgm);
        else
            ResumeMusicStream(bgm);
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            if (CheckCollisionPointRec(mouse_pos, sfx_btn))
                mutedSFX = !mutedSFX;
            if (CheckCollisionPointRec(mouse_pos, mute_btn))
                mutedBGm = !mutedBGm;
            // continue button — only after 0.3s delay
            if (game_over && (GetTime() - gameOverTime > 0.3))
            {
                if (CheckCollisionPointRec(mouse_pos, continue_btn))
                    break;
            }
        }
        //  input
        if (!game_over && !animating && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            const int col = (mouse_pos.x - startX) / cell_size;
            if (col >= 0 && col < 7 && board[0][col] == ' ')
            {
                for (int i = 6; i >= 0; i--)
                {
                    if (board[i][col] == ' ')
                    {
                        animTargetRow = i;
                        break;
                    }
                }
                // animation of each move
                animCol = col;
                animSymbol = p1_turn ? p1.getSymbol() : p2.getSymbol();
                animY = startY + cell_size / 2.0f;
                animTargetY = startY + animTargetRow * cell_size + cell_size / 2.0f;
                animating = true;

                // track kamolia moves before animation commits
                if (p1_turn && p1.getName() == "kamolia")
                    kamoliaMovesP1++;
                if (!p1_turn && p2.getName() == "kamolia")
                    kamoliaMovesP2++;
            }
        }

        //  animation update
        if (animating)
        {
            animY += animSpeed * GetFrameTime();
            if (animY >= animTargetY)
            {
                animY = animTargetY;
                animating = false;
                board[animTargetRow][animCol] = animSymbol;
                if (!mutedSFX)
                    PlaySound(ClickSfx);

                bool wasP1 = (animSymbol == p1.getSymbol());
                Player &cur = wasP1 ? p1 : p2;
                int &kamoliaCount = wasP1 ? kamoliaMovesP1 : kamoliaMovesP2;

                // wasta case
                if (cur.getName() == "kamolia" && kamoliaCount >= 4)
                {
                    game_over = true;
                    msg = "kamolia wins! (obviously)";
                    cur.incrementScore();
                    win = cur.getSymbol();
                }
                else if (check_win(cur.getSymbol()))
                {
                    game_over = true;
                    msg = cur.getName() + " wins!";
                    cur.incrementScore();
                    win = cur.getSymbol();
                }
                else if (check_draw())
                {
                    game_over = true;
                    msg = "It's a draw!";
                    win = ' ';
                }
                else
                {
                    p1_turn = !p1_turn;
                }
            }
        }

        //  drawing
        BeginDrawing();
        ClearBackground({20, 20, 40, 255});
        Vector2 mouse_pos = GetMousePosition();
        const int hover_col = (mouse_pos.x - startX) / cell_size;
        if (!game_over && !animating && hover_col >= 0 && hover_col < 7)
            DrawRectangle(startX + hover_col * cell_size, startY, cell_size, gridHeight, {100, 200, 255, 50});
        draw_board();

        // falling piece
        if (animating)
        {
            Color c = (animSymbol == 'X') ? RED : (Color){255, 200, 0, 255};
            DrawCircle(startX + animCol * cell_size + cell_size / 2, (int)animY, 27, c);
        }

        if (game_over)
        {
            menu_ui::DrawCenteredText(msg.c_str(), 24, 25, YELLOW);
            menu_ui::DrawMenuButton(continue_btn, "Continue", 25);
            int cells[4][2];
            if (getWinCells(win, cells))
            {
                for (int k = 0; k < 4; k++)
                {
                    int x = startX + cells[k][1] * cell_size;
                    int y = startY + cells[k][0] * cell_size;
                    DrawRectangle(x, y, cell_size, cell_size, {255, 215, 0, 80});
                }
            }
        }
        else
        {
            string turn = p1_turn ? p1.getName() + "'s turn" : p2.getName() + "'s turn";
            menu_ui::DrawCenteredText(turn.c_str(), 52, 25, WHITE);
        }
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        menu_ui::DrawMenuButton(sfx_btn, mutedSFX ? "SFX ON" : "SFX OFF", 20, mutedSFX ? GREEN : RED);
        EndDrawing();
    }
    lastResult = msg;
}
void connect4::ai_ez_gui()
{
    Rectangle continue_btn = {490, 634, 300, 54};
    double gameOverTime = 0;
    char win = ' ';
    bool game_over = false;
    bool p1_turn = p1.getSymbol() == 'X';
    const int startX = 374, startY = 92, cell_size = 76;
    const int gridHeight = cell_size * 7;
    string msg = " ";

    // animation
    bool animating = false;
    float animY = 0.0f;
    float animTargetY = 0.0f;
    int animCol = 0;
    int animTargetRow = 0;
    char animSymbol = ' ';
    const float animSpeed = 800.0f;

    // AI delay
    bool aiWaiting = false;
    double aiMoveTime = 0.0;

    while (!WindowShouldClose())
    {
        UpdateMusicStream(bgm);
        if (mutedBGm)
            PauseMusicStream(bgm);
        else
            ResumeMusicStream(bgm);
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            if (CheckCollisionPointRec(mouse_pos, sfx_btn))
                mutedSFX = !mutedSFX;
            if (CheckCollisionPointRec(mouse_pos, mute_btn))
                mutedBGm = !mutedBGm;
            if (game_over && (GetTime() - gameOverTime > 0.3))
            {
                if (CheckCollisionPointRec(mouse_pos, continue_btn))
                    break;
            }
        }
        // player input move
        if (!game_over && p1_turn && !animating && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            const int col = (mouse_pos.x - startX) / cell_size;
            if (col >= 0 && col < 7 && board[0][col] == ' ')
            {
                for (int i = 6; i >= 0; i--)
                {
                    if (board[i][col] == ' ')
                    {
                        animTargetRow = i;
                        break;
                    }
                }
                animCol = col;
                animSymbol = p1.getSymbol();
                animY = startY + cell_size / 2.0f;
                animTargetY = startY + animTargetRow * cell_size + cell_size / 2.0f;
                animating = true;
            }
        }

        // AI delay
        if (!game_over && !p1_turn && !animating)
        {
            if (!aiWaiting)
            {
                aiMoveTime = GetTime() + 1.5;
                aiWaiting = true;
            }
            if (aiWaiting && GetTime() >= aiMoveTime)
            {
                aiWaiting = false;
                int col;
                do
                {
                    col = rand() % 7;
                } while (board[0][col] != ' ');
                for (int i = 6; i >= 0; i--)
                {
                    if (board[i][col] == ' ')
                    {
                        animTargetRow = i;
                        break;
                    }
                }
                animCol = col;
                animSymbol = p2.getSymbol();
                animY = startY + cell_size / 2.0f;
                animTargetY = startY + animTargetRow * cell_size + cell_size / 2.0f;
                animating = true;
            }
        }

        // animation update
        if (animating)
        {
            animY += animSpeed * GetFrameTime();
            if (animY >= animTargetY)
            {
                animY = animTargetY;
                animating = false;
                board[animTargetRow][animCol] = animSymbol;
                if (!mutedSFX)
                    PlaySound(ClickSfx);

                bool wasP1 = (animSymbol == p1.getSymbol());
                if (wasP1)
                {
                    if (check_win(p1.getSymbol()))
                    {
                        game_over = true;
                        gameOverTime = GetTime();
                        msg = p1.getName() + " wins!";
                        win = p1.getSymbol();
                    }
                    else if (check_draw())
                    {
                        game_over = true;
                        msg = "It's a draw!";
                        gameOverTime = GetTime();
                    }
                    else
                    {
                        p1_turn = false;
                    }
                }
                else
                {
                    if (check_win(p2.getSymbol()))
                    {
                        game_over = true;
                        gameOverTime = GetTime();
                        msg = p2.getName() + " wins!";
                        p2.incrementScore();
                        win = p2.getSymbol();
                    }
                    else if (check_draw())
                    {
                        game_over = true;
                        msg = "It's a draw!";
                        gameOverTime = GetTime();
                    }
                    else
                    {
                        p1_turn = true;
                    }
                }
            }
        }

        // drawing
        BeginDrawing();
        ClearBackground({20, 20, 40, 255});
        Vector2 mouse_pos = GetMousePosition();
        const int hover_col = (mouse_pos.x - startX) / cell_size;
        if (!game_over && p1_turn && !animating && hover_col >= 0 && hover_col < 7)
            DrawRectangle(startX + hover_col * cell_size, startY, cell_size, gridHeight, {100, 200, 255, 50});
        draw_board();

        // falling piece
        if (animating)
        {
            Color c = (animSymbol == 'X') ? RED : (Color){255, 200, 0, 255};
            DrawCircle(startX + animCol * cell_size + cell_size / 2, (int)animY, 27, c);
        }

        if (game_over)
        {
            menu_ui::DrawCenteredText(msg.c_str(), 24, 25, YELLOW);
            menu_ui::DrawMenuButton(continue_btn, "Continue", 25);
            int cells[4][2];
            if (getWinCells(win, cells))
            {
                for (int k = 0; k < 4; k++)
                {
                    int x = startX + cells[k][1] * cell_size;
                    int y = startY + cells[k][0] * cell_size;
                    DrawRectangle(x, y, cell_size, cell_size, {255, 215, 0, 80});
                }
            }
        }
        else
        {
            string turn = p1_turn ? p1.getName() + "'s turn" : "AI thinking...";
            menu_ui::DrawCenteredText(turn.c_str(), 52, 25, WHITE);
        }
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        menu_ui::DrawMenuButton(sfx_btn, mutedSFX ? "SFX ON" : "SFX OFF", 20, mutedSFX ? GREEN : RED);
        EndDrawing();
    }
    lastResult = msg;
}
void connect4::ai_hard_gui()
{
    Rectangle continue_btn = {490, 634, 300, 54};
    double gameOverTime = 0;
    char win = ' ';
    bool game_over = false;
    bool p1_turn = p1.getSymbol() == 'X';
    const int startX = 374, startY = 92, cell_size = 76;
    const int gridHeight = cell_size * 7;
    string msg = " ";

    // animation
    bool animating = false;
    float animY = 0.0f;
    float animTargetY = 0.0f;
    int animCol = 0;
    int animTargetRow = 0;
    char animSymbol = ' ';
    const float animSpeed = 800.0f;

    // AI delay
    bool aiWaiting = false;
    double aiMoveTime = 0.0;

    while (!WindowShouldClose())
    {
        UpdateMusicStream(bgm);
        if (mutedBGm)
            PauseMusicStream(bgm);
        else
            ResumeMusicStream(bgm);
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            if (CheckCollisionPointRec(mouse_pos, sfx_btn))
                mutedSFX = !mutedSFX;
            if (CheckCollisionPointRec(mouse_pos, mute_btn))
                mutedBGm = !mutedBGm;
            if (game_over && (GetTime() - gameOverTime > 0.3))
            {
                if (CheckCollisionPointRec(mouse_pos, continue_btn))
                    break;
            }
        }
        // --- player input ---
        if (!game_over && p1_turn && !animating && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse_pos = GetMousePosition();
            const int col = (mouse_pos.x - startX) / cell_size;
            if (col >= 0 && col < 7 && board[0][col] == ' ')
            {
                for (int i = 6; i >= 0; i--)
                {
                    if (board[i][col] == ' ')
                    {
                        animTargetRow = i;
                        break;
                    }
                }
                animCol = col;
                animSymbol = p1.getSymbol();
                animY = startY + cell_size / 2.0f;
                animTargetY = startY + animTargetRow * cell_size + cell_size / 2.0f;
                animating = true;
            }
        }

        // AI delay
        if (!game_over && !p1_turn && !animating)
        {
            if (!aiWaiting)
            {
                aiMoveTime = GetTime() + 1.5;
                aiWaiting = true;
            }
            if (aiWaiting && GetTime() >= aiMoveTime)
            {
                aiWaiting = false;
                int col = getBestMove(9);
                for (int i = 6; i >= 0; i--)
                {
                    if (board[i][col] == ' ')
                    {
                        animTargetRow = i;
                        break;
                    }
                }
                animCol = col;
                animSymbol = p2.getSymbol();
                animY = startY + cell_size / 2.0f;
                animTargetY = startY + animTargetRow * cell_size + cell_size / 2.0f;
                animating = true;
            }
        }

        // --- animation update ---
        if (animating)
        {
            animY += animSpeed * GetFrameTime();
            if (animY >= animTargetY)
            {
                animY = animTargetY;
                animating = false;
                board[animTargetRow][animCol] = animSymbol;
                if (!mutedSFX)
                    PlaySound(ClickSfx);
                bool wasP1 = (animSymbol == p1.getSymbol());
                if (wasP1)
                {
                    if (check_win(p1.getSymbol()))
                    {
                        game_over = true;
                        gameOverTime = GetTime();
                        msg = p1.getName() + " wins!";
                        win = p1.getSymbol();
                    }
                    else if (check_draw())
                    {
                        game_over = true;
                        msg = "It's a draw!";
                        gameOverTime = GetTime();
                    }
                    else
                    {
                        p1_turn = false;
                    }
                }
                else
                {
                    if (check_win(p2.getSymbol()))
                    {
                        game_over = true;
                        gameOverTime = GetTime();
                        msg = p2.getName() + " wins!";
                        p2.incrementScore();
                        win = p2.getSymbol();
                    }
                    else if (check_draw())
                    {
                        game_over = true;
                        msg = "It's a draw!";
                        gameOverTime = GetTime();
                    }
                    else
                    {
                        p1_turn = true;
                    }
                }
            }
        }

        // --- drawing ---
        BeginDrawing();
        ClearBackground({20, 20, 40, 255});
        Vector2 mouse_pos = GetMousePosition();
        const int hover_col = (mouse_pos.x - startX) / cell_size;
        if (!game_over && p1_turn && !animating && hover_col >= 0 && hover_col < 7)
            DrawRectangle(startX + hover_col * cell_size, startY, cell_size, gridHeight, {100, 200, 255, 50});
        draw_board();

        // falling piece
        if (animating)
        {
            Color c = (animSymbol == 'X') ? RED : (Color){255, 200, 0, 255};
            DrawCircle(startX + animCol * cell_size + cell_size / 2, (int)animY, 27, c);
        }

        if (game_over)
        {
            menu_ui::DrawCenteredText(msg.c_str(), 24, 25, YELLOW);
            menu_ui::DrawMenuButton(continue_btn, "Continue", 25);
            int cells[4][2];
            if (getWinCells(win, cells))
            {
                for (int k = 0; k < 4; k++)
                {
                    int x = startX + cells[k][1] * cell_size;
                    int y = startY + cells[k][0] * cell_size;
                    DrawRectangle(x, y, cell_size, cell_size, {255, 215, 0, 80});
                }
            }
        }
        else
        {
            string turn = p1_turn ? p1.getName() + "'s turn" : "AI thinking...";
            menu_ui::DrawCenteredText(turn.c_str(), 52, 25, WHITE);
        }
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        menu_ui::DrawMenuButton(sfx_btn, mutedSFX ? "SFX ON" : "SFX OFF", 20, mutedSFX ? GREEN : RED);
        EndDrawing();
    }
    lastResult = msg;
}
bool connect4::getWinCells(char symbol, int cells[4][2])
{
    // row
    for (int i = 0; i < 7; i++)
    {
        for (int j = 0; j <= 3; j++)
        {
            if (board[i][j] == symbol && board[i][j + 1] == symbol && board[i][j + 2] == symbol && board[i][j + 3] == symbol)
            {
                cells[0][0] = i;
                cells[0][1] = j;
                cells[1][0] = i;
                cells[1][1] = j + 1;
                cells[2][0] = i;
                cells[2][1] = j + 2;
                cells[3][0] = i;
                cells[3][1] = j + 3;
                return true;
            }
        }
    }
    // col
    for (int j = 0; j < 7; j++)
    {
        for (int i = 0; i <= 3; i++)
        {
            if (board[i][j] == symbol && board[i + 1][j] == symbol && board[i + 2][j] == symbol && board[i + 3][j] == symbol)
            {
                cells[0][0] = i;
                cells[0][1] = j;
                cells[1][0] = i + 1;
                cells[1][1] = j;
                cells[2][0] = i + 2;
                cells[2][1] = j;
                cells[3][0] = i + 3;
                cells[3][1] = j;
                return true;
            }
        }
    }
    // diagonal top-left to bottom-right
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (board[i][j] == symbol && board[i + 1][j + 1] == symbol && board[i + 2][j + 2] == symbol && board[i + 3][j + 3] == symbol)
            {
                cells[0][0] = i;
                cells[0][1] = j;
                cells[1][0] = i + 1;
                cells[1][1] = j + 1;
                cells[2][0] = i + 2;
                cells[2][1] = j + 2;
                cells[3][0] = i + 3;
                cells[3][1] = j + 3;
                return true;
            }
        }
    }
    // diagonal top-right to bottom-left
    for (int i = 0; i < 4; i++)
    {
        for (int j = 3; j < 7; j++)
        {
            if (board[i][j] == symbol && board[i + 1][j - 1] == symbol && board[i + 2][j - 2] == symbol && board[i + 3][j - 3] == symbol)
            {
                cells[0][0] = i;
                cells[0][1] = j;
                cells[1][0] = i + 1;
                cells[1][1] = j - 1;
                cells[2][0] = i + 2;
                cells[2][1] = j - 2;
                cells[3][0] = i + 3;
                cells[3][1] = j - 3;
                return true;
            }
        }
    }
    return false;
}
