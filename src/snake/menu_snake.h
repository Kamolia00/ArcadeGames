#include <iostream>
#include "raylib.h"
#include "snake/snake.h"
#include "snake/snake_game.h"
#include "snake/constants.h"
#include <map>
#include <string>
#include <vector>
#include <algorithm>

int showPostGame_menu(bool won, bool levelComplete, int level,
std::map<std::string, int>& board, const std::string& boardKey);
int showmenu_snake();
bool getPlayerName_snake(Snake &snake, const std::string& prompt);
bool getPlayerColor_snake(Snake &snake, std::string prompt);