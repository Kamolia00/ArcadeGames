#ifndef TETRIS_COLORS_H
#define TETRIS_COLORS_H

#include <raylib.h>
#include <vector>

namespace tetris
{
    // Tetromino palette from the reference Tetris implementation.
    extern const Color darkGrey;
    extern const Color green;
    extern const Color red;
    extern const Color orange;
    extern const Color yellow;
    extern const Color purple;
    extern const Color cyan;
    extern const Color blue;

    // ArcadeGames UI palette (matches the main menu and ui/button_helpers.h).
    extern const Color uiBackground;
    extern const Color uiPanel;
    extern const Color uiAccent;

    std::vector<Color> GetCellColors();
}

#endif
