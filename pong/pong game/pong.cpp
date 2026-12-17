#include "pong/pong game/pong.h"
#include "pong/pong game/ball.h"
#include <cmath>
#include <algorithm>
#include "ui/button_helpers.h"

extern bool mutedBGm;
extern Music bgm;
extern Rectangle mute_btn;
extern int STAR_COUNT;
extern float starX[], starY[], starSpeed[], starSize[];
extern float rocketX, rocketY, rocketSpeed;

namespace
{
    constexpr float kCenterX = 640.0f;
    constexpr float kCenterY = 360.0f;
    constexpr int kServeSpeedX = 12;
    constexpr int kServeSpeedY = 12;
    constexpr double kRoundCountdownSeconds = 3.0;

    int GetCountdownSecondsLeft(double countdownEnd)
    {
        double remaining = countdownEnd - GetTime();
        if (remaining <= 0.0)
        {
            return 0;
        }
        return static_cast<int>(std::ceil(remaining));
    }

    void StartRoundCountdown(Ball &ball, bool &countdownActive, double &countdownEnd)
    {
        ball.setPosition(kCenterX, kCenterY);
        ball.setSpeed(0, 0);
        countdownActive = true;
        countdownEnd = GetTime() + kRoundCountdownSeconds;
    }

    // Draws Pong's court as a centered 960x540 grid inside the window, like
    // Snake's grid, instead of using the whole window as the playing field.
    void DrawField()
    {
        ClearBackground({20, 20, 40, 255});
        const Color cellA = {26, 26, 52, 255};
        const Color cellB = {18, 18, 38, 255};
        const Color line = {60, 60, 90, 255};
        const int cell = pong_field::kCell;
        const int cols = (int)pong_field::kW / cell;
        const int rows = (int)pong_field::kH / cell;

        for (int gy = 0; gy < rows; gy++)
            for (int gx = 0; gx < cols; gx++)
                DrawRectangle((int)pong_field::kX + gx * cell, (int)pong_field::kY + gy * cell,
                              cell, cell, ((gx + gy) % 2 == 0) ? cellA : cellB);

        for (int gx = 0; gx <= cols; gx++)
            DrawLine((int)pong_field::kX + gx * cell, (int)pong_field::kY,
                     (int)pong_field::kX + gx * cell, (int)pong_field::kBottom, line);
        for (int gy = 0; gy <= rows; gy++)
            DrawLine((int)pong_field::kX, (int)pong_field::kY + gy * cell,
                     (int)pong_field::kRight, (int)pong_field::kY + gy * cell, line);
        DrawRectangleLinesEx({pong_field::kX, pong_field::kY, pong_field::kW, pong_field::kH},
                             3.0f, line);
        DrawLine((int)kCenterX, (int)pong_field::kY, (int)kCenterX, (int)pong_field::kBottom, WHITE);
    }
}

Pong::Pong(Player &p1, Player &p2, const Ball &ball, int threshold, int aiLevel) : p1(p1), p2(p2), ball(ball)
{
    setThreshold(threshold);
    aiDifficulty = aiLevel;
    ai.setName("AI");
    gamesP1 = 0;
    gamesP2 = 0;
    aiWins = 0;
    this->ball.setPosition(0.0, 0.0);
    this->ball.setSpeed(0, 0);
    this->ball.setRadius(0);
    paddle1Rect = {pong_field::kX + 15, 300, 25, 120};
    paddle2Rect = {pong_field::kRight - 40, 300, 25, 120};
    aiRect = {pong_field::kRight - 40, 300, 25, 120};
    // resetRound();
}

int Pong::getGamesP1() const
{
    return gamesP1;
}
int Pong::getGamesP2() const
{
    return gamesP2;
}
void Pong::moveAi()
{
    const float aiCenter = aiRect.y + aiRect.height / 2.0f;

    if (aiDifficulty == 2)
    {
        // Hard: only moves while the ball is in its own (right) half, and
        // predicts where the ball crosses the AI paddle's X, reflecting off
        // the top and bottom walls.
        const float halfX = pong_field::kX + pong_field::kW / 2.0f;
        const float paddleSpeed = 7.0f;
        if (ball.getX() < halfX)
        {
            if (aiRect.y < pong_field::kY)
                aiRect.y = pong_field::kY;
            if (aiRect.y + aiRect.height >= pong_field::kBottom)
                aiRect.y = pong_field::kBottom - aiRect.height;
            return;
        }
        float targetY = ball.getY();
        if (ball.getSpeedX() > 0)
        {
            const float radius = (float)ball.getRadius();
            const float minY = pong_field::kY + radius;
            const float maxY = pong_field::kBottom - radius;
            const float targetX = aiRect.x - radius;
            const float time = (targetX - ball.getX()) / (float)ball.getSpeedX();
            if (time > 0.0f)
            {
                float y = ball.getY() + ball.getSpeedY() * time;
                const float span = maxY - minY;
                if (span > 0.0f)
                {
                    float rel = fmodf(y - minY, 2.0f * span);
                    if (rel < 0.0f)
                        rel += 2.0f * span;
                    y = minY + (rel <= span ? rel : 2.0f * span - rel);
                }
                targetY = y;
            }
        }
        if (targetY < aiCenter - 2.0f)
            aiRect.y -= paddleSpeed;
        else if (targetY > aiCenter + 2.0f)
            aiRect.y += paddleSpeed;
    }
    else
    {
        // Easy: original movement, follows the ball's current Y at speed 8.
        const float paddleSpeed = 8.0f;
        if (ball.getY() < aiCenter)
            aiRect.y -= paddleSpeed;
        if (ball.getY() >= aiCenter)
            aiRect.y += paddleSpeed;
    }

    if (aiRect.y < pong_field::kY)
        aiRect.y = pong_field::kY;
    if (aiRect.y + aiRect.height >= pong_field::kBottom)
        aiRect.y = pong_field::kBottom - aiRect.height;
}
void Pong::movePaddel1()
{
    float paddleSpeed = 8.0f;
    if (IsKeyDown(KEY_W))
    {
        paddle1Rect.y -= paddleSpeed;
    }
    if (IsKeyDown(KEY_S))
    {
        paddle1Rect.y += paddleSpeed;
    }
    if (paddle1Rect.y < pong_field::kY)
        paddle1Rect.y = pong_field::kY;
    if (paddle1Rect.y + paddle1Rect.height >= pong_field::kBottom)
        paddle1Rect.y = pong_field::kBottom - paddle1Rect.height;
}
void Pong::movePaddel2()
{
    float paddleSpeed = 8.0f;
    if (IsKeyDown(KEY_UP))
    {
        paddle2Rect.y -= paddleSpeed;
    }
    if (IsKeyDown(KEY_DOWN))
    {
        paddle2Rect.y += paddleSpeed;
    }
    if (paddle2Rect.y < pong_field::kY)
        paddle2Rect.y = pong_field::kY;
    if (paddle2Rect.y + paddle2Rect.height >= pong_field::kBottom)
        paddle2Rect.y = pong_field::kBottom - paddle2Rect.height;
}
void Pong::playGame_pvp()
{
    Color c1, c2;
    switch (p1.getSymbol())
    {
    case 'r':
        c1 = RED;
        break;
    case 'g':
        c1 = GREEN;
        break;
    case 'b':
        c1 = BLUE;
        break;
    default:
        c1 = WHITE;
    }
    switch (p2.getSymbol())
    {
    case 'r':
        c2 = RED;
        break;
    case 'g':
        c2 = GREEN;
        break;
    case 'b':
        c2 = BLUE;
        break;
    default:
        c2 = WHITE;
    }
    p1.setScore(0);
    p2.setScore(0);
    paddle1Rect = {pong_field::kX + 15, 300, 25, 120};
    paddle2Rect = {pong_field::kRight - 40, 300, 25, 120};
    ball.setPosition(kCenterX, kCenterY);
    ball.setSpeed(0, 0);
    ball.setRadius(20);
    bool countdownActive = false;
    double countdownEnd = 0.0;
    int serveSpeedX = kServeSpeedX;
    bool paused = false;
    const Rectangle pause_btn = {GetScreenWidth() - 190.0f, 16.0f, 170.0f, 42.0f};

    // --- kamolia 1-point win check (case-insensitive) ---
    std::string p1nameLower = p1.getName();
    std::string p2nameLower = p2.getName();
    std::transform(p1nameLower.begin(), p1nameLower.end(), p1nameLower.begin(), ::tolower);
    std::transform(p2nameLower.begin(), p2nameLower.end(), p2nameLower.begin(), ::tolower);
    bool kamoliaWin = false;
    std::string kamoliaWinnerName;

    StartRoundCountdown(ball, countdownActive, countdownEnd);
    while (!WindowShouldClose())
    {
        UpdateMusicStream(bgm);
        if (mutedBGm)
            PauseMusicStream(bgm);
        else
            ResumeMusicStream(bgm);
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, mute_btn))
                mutedBGm = !mutedBGm;
        }
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), pause_btn))
            paused = !paused;
        if (countdownActive && GetCountdownSecondsLeft(countdownEnd) == 0)
        {
            countdownActive = false;
            ball.setSpeed(serveSpeedX, kServeSpeedY);
        }
        BeginDrawing();
        if (IsKeyPressed(KEY_P))
            paused = !paused;
        if (!paused && !countdownActive)
        {
            ball.update();
        }
        if (!paused)
        {
            movePaddel1();
            movePaddel2();
        }
        // p2 scores
        if (!countdownActive && ball.getX() - ball.getRadius() <= pong_field::kX)
        {
            p2.incrementScore();
            if (p2nameLower == "kamolia")
            {
                kamoliaWin = true;
                kamoliaWinnerName = p2.getName();
                gamesP2++;
                break;
            }
            serveSpeedX = -kServeSpeedX;
            StartRoundCountdown(ball, countdownActive, countdownEnd);
        }
        // p1 scores
        if (!countdownActive && ball.getX() + ball.getRadius() >= pong_field::kRight)
        {
            p1.incrementScore();

            if (p1nameLower == "kamolia")
            {
                kamoliaWin = true;
                kamoliaWinnerName = p1.getName();
                gamesP1++;
                break;
            }
            serveSpeedX = kServeSpeedX;
            StartRoundCountdown(ball, countdownActive, countdownEnd);
        }
        if (p1.getScore() >= threshold)
        {
            gamesP1++;
            break;
        }
        if (p2.getScore() >= threshold)
        {
            gamesP2++;
            break;
        }
        // check for collisions (direction-guarded + push-out to prevent multi-bounce)
        if (ball.getSpeedX() < 0 &&
            CheckCollisionCircleRec(Vector2{ball.getX(), ball.getY()}, ball.getRadius(),
                                    Rectangle{paddle1Rect.x, paddle1Rect.y, paddle1Rect.width, paddle1Rect.height}))
        {
            ball.setSpeed(-ball.getSpeedX(), ball.getSpeedY());
            ball.setPosition(paddle1Rect.x + paddle1Rect.width + ball.getRadius(), ball.getY());
        }
        if (ball.getSpeedX() > 0 &&
            CheckCollisionCircleRec(Vector2{ball.getX(), ball.getY()}, ball.getRadius(),
                                    Rectangle{paddle2Rect.x, paddle2Rect.y, paddle2Rect.width, paddle2Rect.height}))
        {
            ball.setSpeed(-ball.getSpeedX(), ball.getSpeedY());
            ball.setPosition(paddle2Rect.x - ball.getRadius(), ball.getY());
        }
        DrawField();
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);

        // drawing
        ball.draw();
        DrawRectangleRec(paddle1Rect, c1);
        DrawRectangleRec(paddle2Rect, c2);
        DrawText(TextFormat("%d", p1.getScore()), 600, 20, 40, WHITE);
        DrawText(TextFormat("%d", p2.getScore()), 680, 20, 40, WHITE);
        if (countdownActive)
        {
            int countdown = GetCountdownSecondsLeft(countdownEnd);
            if (countdown > 0)
            {
                const char *countdownText = TextFormat("%d", countdown);
                int countdownSize = 90;
                DrawText(
                    countdownText,
                    GetScreenWidth() / 2 - MeasureText(countdownText, countdownSize) / 2,
                    GetScreenHeight() / 2 - countdownSize / 2,
                    countdownSize,
                    WHITE);
            }
        }
        if (paused)
            menu_ui::DrawPauseOverlay();
        menu_ui::DrawMenuButton(pause_btn, menu_ui::PauseButtonLabel(), 20);
        EndDrawing();
    }
    Rectangle continue_btn = {490, 550, 300, 60};
    double gameOverTime = GetTime();

    while (!WindowShouldClose())
    {
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse = GetMousePosition();

            if (CheckCollisionPointRec(mouse, mute_btn))
                mutedBGm = !mutedBGm;

            if (GetTime() - gameOverTime > 0.3)
            {
                if (CheckCollisionPointRec(mouse, continue_btn))
                    break;
            }
        }

        BeginDrawing();

        ClearBackground({20, 20, 40, 255});

        std::string winner = kamoliaWin
                                 ? (kamoliaWinnerName + " wins! (obviously)")
                                 : ((p1.getScore() >= threshold)
                                        ? p1.getName() + " Wins!"
                                        : p2.getName() + " Wins!");

        int fontSize = 60;
        int textWidth = MeasureText(winner.c_str(), fontSize);

        DrawText(
            winner.c_str(),
            GetScreenWidth() / 2 - textWidth / 2,
            GetScreenHeight() / 2 - 50,
            fontSize,
            GREEN);

        menu_ui::DrawMenuButton(continue_btn, "Continue", 25);
        EndDrawing();
    }
}
void Pong::playGame_ai()
{
    Color c;
    switch (p1.getSymbol())
    {
    case 'r':
        c = RED;
        break;
    case 'g':
        c = GREEN;
        break;
    case 'b':
        c = BLUE;
        break;
    default:
        c = WHITE;
    }

    bool paused = false;
    const Rectangle pause_btn = {GetScreenWidth() - 190.0f, 16.0f, 170.0f, 42.0f};
    p1.setScore(0);
    ai.setScore(0);
    paddle1Rect = {pong_field::kX + 15, 300, 25, 120};
    aiRect = {pong_field::kRight - 40, 300, 25, 120};
    ball.setPosition(kCenterX, kCenterY);
    ball.setSpeed(0, 0);
    ball.setRadius(20);
    bool countdownActive = false;
    double countdownEnd = 0.0;
    int serveSpeedX = kServeSpeedX;
    StartRoundCountdown(ball, countdownActive, countdownEnd);

    while (!WindowShouldClose())
    {
        UpdateMusicStream(bgm);
        if (mutedBGm)
            PauseMusicStream(bgm);
        else
            ResumeMusicStream(bgm);

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            Vector2 m = GetMousePosition();
            if (CheckCollisionPointRec(m, mute_btn))
                mutedBGm = !mutedBGm;
        }
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(GetMousePosition(), pause_btn))
            paused = !paused;

        if (countdownActive && GetCountdownSecondsLeft(countdownEnd) == 0)
        {
            countdownActive = false;
            ball.setSpeed(serveSpeedX, kServeSpeedY);
        }

        if (IsKeyPressed(KEY_P))
            paused = !paused;
        if (!paused && !countdownActive)
        {
            ball.update();
        }
        if (!paused)
        {
            movePaddel1();
            moveAi();
        }
        // AI scores
        if (!countdownActive && ball.getX() - ball.getRadius() <= pong_field::kX)
        {
            ai.incrementScore();
            serveSpeedX = -kServeSpeedX;
            StartRoundCountdown(ball, countdownActive, countdownEnd);
        }

        // Player scores
        if (!countdownActive && ball.getX() + ball.getRadius() >= pong_field::kRight)
        {
            p1.incrementScore();
            serveSpeedX = kServeSpeedX;
            StartRoundCountdown(ball, countdownActive, countdownEnd);
        }
        if (p1.getScore() >= threshold)
        {
            gamesP1++;
            break;
        }
        if (ai.getScore() >= threshold)
        {
            gamesP2++;

            break;
        }
        // check for collisions (direction-guarded + push-out to prevent multi-bounce)
        if (ball.getSpeedX() < 0 &&
            CheckCollisionCircleRec(Vector2{ball.getX(), ball.getY()}, ball.getRadius(),
                                    Rectangle{paddle1Rect.x, paddle1Rect.y, paddle1Rect.width, paddle1Rect.height}))
        {
            ball.setSpeed(-ball.getSpeedX(), ball.getSpeedY());
            ball.setPosition(paddle1Rect.x + paddle1Rect.width + ball.getRadius(), ball.getY());
        }
        if (ball.getSpeedX() > 0 &&
            CheckCollisionCircleRec(Vector2{ball.getX(), ball.getY()}, ball.getRadius(),
                                    Rectangle{aiRect.x, aiRect.y, aiRect.width, aiRect.height}))
        {
            ball.setSpeed(-ball.getSpeedX(), ball.getSpeedY());
            ball.setPosition(aiRect.x - ball.getRadius(), ball.getY());
        }
        DrawField();
        // drawing
        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);

        ball.draw();
        Color c2, r = RED;
        if (c.r == r.r &&
            c.g == r.g &&
            c.b == r.b &&
            c.a == r.a)
        {
            c2 = WHITE;
        }
        else
        {
            c2 = RED;
        }
        DrawRectangleRec(paddle1Rect, c);
        DrawRectangleRec(aiRect, c2);
        DrawText(TextFormat("%d", p1.getScore()), 600, 20, 40, WHITE);
        DrawText(TextFormat("%d", ai.getScore()), 680, 20, 40, RED);
        if (countdownActive)
        {
            int countdown = GetCountdownSecondsLeft(countdownEnd);
            if (countdown > 0)
            {
                const char *countdownText = TextFormat("%d", countdown);
                int countdownSize = 90;
                DrawText(
                    countdownText,
                    GetScreenWidth() / 2 - MeasureText(countdownText, countdownSize) / 2,
                    GetScreenHeight() / 2 - countdownSize / 2,
                    countdownSize,
                    WHITE);
            }
        }
        if (paused)
            menu_ui::DrawPauseOverlay();
        menu_ui::DrawMenuButton(pause_btn, menu_ui::PauseButtonLabel(), 20);
        EndDrawing();
    }
    Rectangle continue_btn = {490, 550, 300, 60};
    double gameOverTime = GetTime();

    while (!WindowShouldClose())
    {
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse = GetMousePosition();

            if (CheckCollisionPointRec(mouse, mute_btn))
                mutedBGm = !mutedBGm;

            if (GetTime() - gameOverTime > 0.3)
            {
                if (CheckCollisionPointRec(mouse, continue_btn))
                    break;
            }
        }

        BeginDrawing();

        ClearBackground({20, 20, 40, 255});

        std::string winner =
            (p1.getScore() >= threshold)
                ? p1.getName() + " Wins!"
                : ai.getName() + " Wins!";

        int fontSize = 60;
        int textWidth = MeasureText(winner.c_str(), fontSize);

        DrawText(
            winner.c_str(),
            GetScreenWidth() / 2 - textWidth / 2,
            GetScreenHeight() / 2 - 50,
            fontSize,
            GREEN);

        menu_ui::DrawMenuButton(continue_btn, "Continue", 25);
        EndDrawing();
    }
}
void Pong::setThreshold(int n)
{
    threshold = n;
}
