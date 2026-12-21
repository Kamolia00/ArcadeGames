#ifndef TETRIS_BLOCK_H
#define TETRIS_BLOCK_H

#include <map>
#include <vector>
#include "tetris/colors.h"
#include "tetris/position.h"

namespace tetris
{
    class Block
    {
    public:
        Block();
        void Draw(int offsetX, int offsetY);
        void Move(int rows, int columns);
        std::vector<Position> GetCellPositions();
        void Rotate();
        void UndoRotation();
        int id;
        std::map<int, std::vector<Position>> cells;

    private:
        int cellSize;
        int rotationState;
        std::vector<Color> colors;
        int rowOffset;
        int columnOffset;
    };
}

#endif
