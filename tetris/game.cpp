#include "tetris/game.h"
#include <cstdlib>

namespace tetris
{
    Game::Game()
    {
        grid = Grid();
        blocks = GetAllBlocks();
        currentBlock = GetRandomBlock();
        nextBlock = GetRandomBlock();
        gameOver = false;
        score = 0;
        muted = false;
        music = {};
        rotateSound = {};
        clearSound = {};

        // The audio device is initialized once by main.cpp. Only load this
        // game's audio when the device is actually ready (also matters on web
        // where audio may be blocked until the first user interaction).
        if (IsAudioDeviceReady())
        {
            music = LoadMusicStream("assets/sounds/tetris_music.mp3");
            if (IsMusicValid(music))
            {
                SetMusicVolume(music, 0.5f);
                PlayMusicStream(music);
            }
            rotateSound = LoadSound("assets/sounds/tetris_rotate.mp3");
            clearSound = LoadSound("assets/sounds/tetris_clear.mp3");
        }
    }

    Game::~Game()
    {
        if (IsSoundValid(rotateSound))
            UnloadSound(rotateSound);
        if (IsSoundValid(clearSound))
            UnloadSound(clearSound);
        if (IsMusicValid(music))
            UnloadMusicStream(music);
    }

    void Game::SetMuted(bool muted)
    {
        this->muted = muted;
        if (IsMusicValid(music))
        {
            if (muted)
                PauseMusicStream(music);
            else
                ResumeMusicStream(music);
        }
    }

    Block Game::GetRandomBlock()
    {
        if (blocks.empty())
        {
            blocks = GetAllBlocks();
        }
        int randomIndex = rand() % blocks.size();
        Block block = blocks[randomIndex];
        blocks.erase(blocks.begin() + randomIndex);
        return block;
    }

    std::vector<Block> Game::GetAllBlocks()
    {
        return {IBlock(), JBlock(), LBlock(), OBlock(), SBlock(), TBlock(), ZBlock()};
    }

    void Game::Draw(int boardX, int boardY, int nextOriginX, int nextOriginY)
    {
        grid.Draw(boardX, boardY);
        currentBlock.Draw(boardX, boardY);
        // The reference game positions the next-block preview with per-shape
        // offsets inside its 170x180 panel; keep those offsets relative to the
        // panel origin so the preview looks identical here.
        switch (nextBlock.id)
        {
        case 3:
            nextBlock.Draw(nextOriginX - 65, nextOriginY + 75);
            break;
        case 4:
            nextBlock.Draw(nextOriginX - 65, nextOriginY + 65);
            break;
        default:
            nextBlock.Draw(nextOriginX - 50, nextOriginY + 55);
            break;
        }
    }

    void Game::HandleInput()
    {
        int keyPressed = GetKeyPressed();
        if (gameOver && keyPressed != 0)
        {
            gameOver = false;
            Reset();
        }
        switch (keyPressed)
        {
        case KEY_LEFT:
        case KEY_A:
            MoveBlockLeft();
            break;
        case KEY_RIGHT:
        case KEY_D:
            MoveBlockRight();
            break;
        case KEY_DOWN:
        case KEY_S:
            MoveBlockDown();
            UpdateScore(0, 1);
            break;
        case KEY_UP:
        case KEY_W:
            RotateBlock();
            break;
        }
    }

    void Game::MoveBlockLeft()
    {
        if (!gameOver)
        {
            currentBlock.Move(0, -1);
            if (IsBlockOutside() || BlockFits() == false)
            {
                currentBlock.Move(0, 1);
            }
        }
    }

    void Game::MoveBlockRight()
    {
        if (!gameOver)
        {
            currentBlock.Move(0, 1);
            if (IsBlockOutside() || BlockFits() == false)
            {
                currentBlock.Move(0, -1);
            }
        }
    }

    void Game::MoveBlockDown()
    {
        if (!gameOver)
        {
            currentBlock.Move(1, 0);
            if (IsBlockOutside() || BlockFits() == false)
            {
                currentBlock.Move(-1, 0);
                LockBlock();
            }
        }
    }

    bool Game::IsBlockOutside()
    {
        std::vector<Position> tiles = currentBlock.GetCellPositions();
        for (Position item : tiles)
        {
            if (grid.IsCellOutside(item.row, item.column))
            {
                return true;
            }
        }
        return false;
    }

    void Game::RotateBlock()
    {
        if (!gameOver)
        {
            currentBlock.Rotate();
            if (IsBlockOutside() || BlockFits() == false)
            {
                currentBlock.UndoRotation();
            }
            else if (!muted && IsSoundValid(rotateSound))
            {
                PlaySound(rotateSound);
            }
        }
    }

    void Game::LockBlock()
    {
        std::vector<Position> tiles = currentBlock.GetCellPositions();
        for (Position item : tiles)
        {
            grid.grid[item.row][item.column] = currentBlock.id;
        }
        currentBlock = nextBlock;
        if (BlockFits() == false)
        {
            gameOver = true;
        }
        nextBlock = GetRandomBlock();
        int rowsCleared = grid.ClearFullRows();
        if (rowsCleared > 0)
        {
            if (!muted && IsSoundValid(clearSound))
                PlaySound(clearSound);
            UpdateScore(rowsCleared, 0);
        }
    }

    bool Game::BlockFits()
    {
        std::vector<Position> tiles = currentBlock.GetCellPositions();
        for (Position item : tiles)
        {
            if (grid.IsCellEmpty(item.row, item.column) == false)
            {
                return false;
            }
        }
        return true;
    }

    void Game::Reset()
    {
        grid.Initialize();
        blocks = GetAllBlocks();
        currentBlock = GetRandomBlock();
        nextBlock = GetRandomBlock();
        score = 0;
    }

    void Game::UpdateScore(int linesCleared, int moveDownPoints)
    {
        switch (linesCleared)
        {
        case 1:
            score += 100;
            break;
        case 2:
            score += 300;
            break;
        case 3:
            score += 500;
            break;
        default:
            break;
        }

        score += moveDownPoints;
    }
}
