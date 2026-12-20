#include "auth/login_screen.h"

#include "ui/button_helpers.h"

#include <cmath>
#include <string>

extern bool mutedBGm;
extern Rectangle mute_btn;

namespace
{
    enum class Field
    {
        Username = 0,
        Password = 1
    };

    void DrawInputBox(int x, int y, int w, int h, const std::string &value,
                      bool focused, bool masked, const char *placeholder)
    {
        const bool hovered = CheckCollisionPointRec(GetMousePosition(), {(float)x, (float)y, (float)w, (float)h});
        const Color border = focused ? Color{80, 200, 255, 255}
                                     : (hovered ? Color{70, 160, 220, 255} : Color{50, 150, 200, 255});

        DrawRectangleRec({(float)x, (float)y, (float)w, (float)h}, {0, 0, 139, 255});
        DrawRectangleLinesEx({(float)x, (float)y, (float)w, (float)h}, focused ? 3.0f : 2.0f, border);

        std::string shown;
        if (value.empty())
        {
            shown = placeholder;
        }
        else if (masked)
        {
            shown.assign(value.size(), '*');
        }
        else
        {
            shown = value;
        }

        const int textX = x + 14;
        const int textY = y + 15;
        DrawText(shown.c_str(), textX, textY, 24,
                 value.empty() ? GRAY : WHITE);

        if (focused && fmod(GetTime(), 1.0) < 0.5)
        {
            const int cursorX = value.empty()
                                    ? textX
                                    : textX + MeasureText(shown.c_str(), 24) + 2;
            DrawRectangle(cursorX, textY, 2, 24, WHITE);
        }
    }

    void DrawTabButton(const Rectangle &button, const char *label, bool active)
    {
        const bool hovered = CheckCollisionPointRec(GetMousePosition(), button);
        const Rectangle fill = hovered
                                   ? Rectangle{button.x - 2, button.y - 2, button.width + 4, button.height + 4}
                                   : button;
        const Color color = active ? Color{50, 150, 200, 255} : menu_ui::ButtonFill(hovered);
        DrawRectangleRec(fill, color);
        if (active)
            DrawRectangleLinesEx(fill, 2.0f, WHITE);

        const int labelWidth = MeasureText(label, 22);
        DrawText(label,
                 fill.x + (fill.width - labelWidth) / 2,
                 fill.y + (fill.height - 22) / 2,
                 22,
                 active ? WHITE : LIGHTGRAY);
    }

    void DrawCenteredMessage(const std::string &message, int y, int fontSize, Color color)
    {
        if (message.empty())
            return;
        const int width = MeasureText(message.c_str(), fontSize);
        DrawText(message.c_str(), (GetScreenWidth() - width) / 2, y, fontSize, color);
    }
}

bool ShowLoginScreen(LocalAuth &auth, std::string &loggedInUser)
{
    // Consume the click/key that may have opened the window.
    BeginDrawing();
    EndDrawing();

    const Rectangle loginTab = {400, 176, 230, 48};
    const Rectangle signupTab = {650, 176, 230, 48};
    const Rectangle usernameBox = {440, 290, 400, 54};
    const Rectangle passwordBox = {440, 392, 400, 54};
    const Rectangle submitBtn = {440, 500, 400, 56};
    const int usernameBoxX = (int)usernameBox.x;
    const int usernameBoxY = (int)usernameBox.y;
    const int passwordBoxX = (int)passwordBox.x;
    const int passwordBoxY = (int)passwordBox.y;

    auth.Load();

    bool signupMode = false;
    Field focused = Field::Username;
    std::string username;
    std::string password;
    std::string message;
    Color messageColor = {255, 110, 110, 255};

    auto setMessage = [&](const std::string &text, Color color) {
        message = text;
        messageColor = color;
    };

    auto submit = [&]() -> bool {
        std::string error;
        if (signupMode)
        {
            if (auth.Register(username, password, error))
            {
                loggedInUser = LocalAuth::NormalizeUsername(username);
                return true;
            }
            setMessage(error, Color{255, 110, 110, 255});
        }
        else
        {
            if (auth.Login(username, password, error))
            {
                loggedInUser = LocalAuth::NormalizeUsername(username);
                return true;
            }
            // "No account found ... Please create a new account."
            setMessage(error, Color{255, 185, 90, 255});
        }
        return false;
    };

    while (!WindowShouldClose())
    {
        menu_ui::UpdateMenuMusic();
        menu_ui::UpdateAnimatedMenuBackground();

        // Keyboard text entry for the focused field.
        int key = GetCharPressed();
        while (key > 0)
        {
            if (focused == Field::Username)
            {
                // Same character rules as LocalAuth::ValidateUsername.
                if ((key >= '0' && key <= '9') ||
                    (key >= 'A' && key <= 'Z') ||
                    (key >= 'a' && key <= 'z') ||
                    key == '_')
                {
                    if (username.size() < 20)
                        username.push_back((char)key);
                }
            }
            else if (key >= 32 && key <= 126 && key != '|' && password.size() < 32)
            {
                password.push_back((char)key);
            }
            key = GetCharPressed();
        }

        if (IsKeyPressed(KEY_BACKSPACE))
        {
            if (focused == Field::Username && !username.empty())
                username.pop_back();
            else if (focused == Field::Password && !password.empty())
                password.pop_back();
            message.clear();
        }

        if (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_UP))
        {
            focused = (focused == Field::Username) ? Field::Password : Field::Username;
        }

        if (IsKeyPressed(KEY_ENTER))
        {
            if (submit())
                return true;
        }

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            Vector2 mouse = GetMousePosition();
            if (CheckCollisionPointRec(mouse, usernameBox))
            {
                focused = Field::Username;
            }
            else if (CheckCollisionPointRec(mouse, passwordBox))
            {
                focused = Field::Password;
            }
            else if (CheckCollisionPointRec(mouse, loginTab))
            {
                signupMode = false;
                message.clear();
            }
            else if (CheckCollisionPointRec(mouse, signupTab))
            {
                signupMode = true;
                message.clear();
            }
            else if (CheckCollisionPointRec(mouse, submitBtn))
            {
                if (submit())
                    return true;
            }
            else if (CheckCollisionPointRec(mouse, mute_btn))
            {
                mutedBGm = !mutedBGm;
            }
        }

        BeginDrawing();
        menu_ui::DrawAnimatedMenuBackground();

        menu_ui::DrawCenteredText("ARCADE LOGIN", 68, 48, WHITE);
        menu_ui::DrawCenteredText("Log in before playing - accounts are saved locally on this PC",
                                  132, 19, SKYBLUE);

        DrawTabButton(loginTab, "Log In", !signupMode);
        DrawTabButton(signupTab, "Create Account", signupMode);

        menu_ui::DrawCenteredText("Username", 258, 22, LIGHTGRAY);
        DrawInputBox(usernameBoxX, usernameBoxY, (int)usernameBox.width, (int)usernameBox.height,
                     username, focused == Field::Username, false, "3-20 letters, numbers, _");

        menu_ui::DrawCenteredText("Password", 360, 22, LIGHTGRAY);
        DrawInputBox(passwordBoxX, passwordBoxY, (int)passwordBox.width, (int)passwordBox.height,
                     password, focused == Field::Password, true, "At least 4 characters");

        menu_ui::DrawMenuButton(submitBtn, signupMode ? "Create Account" : "Log In", 26);
        DrawCenteredMessage(message, 458, 19, messageColor);

        menu_ui::DrawMenuButton(mute_btn, mutedBGm ? "SOUND" : "MUTE", 20, mutedBGm ? GREEN : RED);
        menu_ui::DrawMenuHint("Default user: kamolia / 676769   Tab = switch field   Enter = submit", 610);
        menu_ui::DrawMenuHint("Local mode: usernames and passwords are stored in users.txt next to the game.", 638);

        EndDrawing();
    }

    return false;
}
