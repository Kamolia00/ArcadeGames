#include "tetris/colors.h"

namespace tetris
{
    const Color darkGrey = {26, 31, 40, 255};
    const Color green = {47, 230, 23, 255};
    const Color red = {232, 18, 18, 255};
    const Color orange = {226, 116, 17, 255};
    const Color yellow = {237, 234, 4, 255};
    const Color purple = {166, 0, 247, 255};
    const Color cyan = {21, 204, 209, 255};
    const Color blue = {13, 64, 216, 255};

    // Same background as the main menu, DARKBLUE panels/buttons and the
    // hover/selected accent used by menu_ui::ButtonFill().
    const Color uiBackground = {20, 20, 40, 255};
    const Color uiPanel = {0, 0, 139, 255};
    const Color uiAccent = {50, 150, 200, 255};

    std::vector<Color> GetCellColors()
    {
        return {darkGrey, green, red, orange, yellow, purple, cyan, blue};
    }
}
