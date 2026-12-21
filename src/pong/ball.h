#ifndef BALL_H
#define BALL_H
#include "raylib.h"

// Pong playing field: a 960x540 grid centered inside the 1280x720 window
// (75% of the window, like Snake's centered grid).
namespace pong_field
{
    constexpr float kX = 160.0f;
    constexpr float kY = 90.0f;
    constexpr float kW = 960.0f;
    constexpr float kH = 540.0f;
    constexpr float kRight = kX + kW;
    constexpr float kBottom = kY + kH;
    constexpr int kCell = 60;
}

class Ball
{
private:
    float x, y;
    int speed_x, speed_y;
    int radius;

public:
    void draw();
    Ball(float x, float y, int speed_x, int speed_y, int radius);
    void setPosition(float x, float y);
    void setSpeed(int speed_x, int speed_y);
    void setRadius(int radius);
    float getX();
    float getY();
    int getSpeedX();
    int getSpeedY();
    int getRadius();
    void update();
};
#endif