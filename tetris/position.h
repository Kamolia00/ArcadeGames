#ifndef TETRIS_POSITION_H
#define TETRIS_POSITION_H

namespace tetris
{
    class Position
    {
    public:
        Position(int row, int column);
        int row;
        int column;
    };
}

#endif
