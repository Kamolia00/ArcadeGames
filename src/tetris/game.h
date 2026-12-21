#ifndef TETRIS_GAME_H
#define TETRIS_GAME_H

#include "tetris/blocks.h"
#include "tetris/grid.h"

namespace tetris
{
    class Game
    {
    public:
        Game();
        ~Game();
        void Draw(int boardX, int boardY, int nextOriginX, int nextOriginY);
        void HandleInput();
        void MoveBlockDown();
        void SetMuted(bool muted);
        bool gameOver;
        int score;
        Music music;

    private:
        void MoveBlockLeft();
        void MoveBlockRight();
        Block GetRandomBlock();
        std::vector<Block> GetAllBlocks();
        bool IsBlockOutside();
        void RotateBlock();
        void LockBlock();
        bool BlockFits();
        void Reset();
        void UpdateScore(int linesCleared, int moveDownPoints);
        Grid grid;
        std::vector<Block> blocks;
        Block currentBlock;
        Block nextBlock;
        Sound rotateSound;
        Sound clearSound;
        bool muted;
    };
}

#endif
