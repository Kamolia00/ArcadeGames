#ifndef PONG_H
#define PONG_H
#include "pong/ball.h"
#include "player/player.h"
#include "raylib.h"
class Pong
{
private:
    Player &p1;
    Player &p2;
    Player ai;
    int threshold{};
    int gamesP1 = 0;
    int gamesP2 = 0;
    int aiWins = 0;
    Rectangle paddle1Rect{};
    Rectangle paddle2Rect{};
    Rectangle aiRect{};
    int aiDifficulty = 1; // 1 = Easy (tracks ball), 2 = Hard (predicts intercept)
    Ball ball;
    void movePaddel1(bool allowArrows = false);
    void movePaddel2();
    void moveAi();

public:
    int getGamesP1() const;
    int getGamesP2() const;
    int getAiWins() const;
    void setThreshold(int n);

    Pong(Player &p1, Player &p2, const Ball &ball, int threshold, int aiLevel = 1);
    void playGame_pvp();
    void playGame_ai();
};
#endif
