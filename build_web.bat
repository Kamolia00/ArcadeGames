@echo off
title ArcadeGames Web Build

call D:\emsdk\emsdk_env.bat

echo.
echo ==========================
echo Building WebAssembly...
echo ==========================
echo.

D:\emsdk\upstream\emscripten\emcc.exe ^
-o index.html ^
main.cpp ^
"xo/xo.cpp" ^
"xo/menuXo.cpp" ^
"connect 4/connect4.cpp" ^
"connect 4/menuC4.cpp" ^
"player stuff/player.cpp" ^
"player stuff/valid_input.cpp" ^
"snake_game/snake/snake.cpp" ^
"snake_game/main_game/snake_game.cpp" ^
"snake_game/main_game/menu_snake.cpp" ^
"pong/pong game/pong.cpp" ^
"pong/pong game/ball.cpp" ^
"pong/menus/menu_pong.cpp" ^
"tetris/block.cpp" ^
"tetris/blocks.cpp" ^
"tetris/colors.cpp" ^
"tetris/game.cpp" ^
"tetris/grid.cpp" ^
"tetris/position.cpp" ^
"tetris/tetris_game.cpp" ^
"space_invaders/game.cpp" ^
"space_invaders/menu.cpp" ^
-Wall ^
-std=gnu++14 ^
-D_DEFAULT_SOURCE ^
-Wno-missing-braces ^
-Os ^
-I. ^
-I C:/raylib/raylib/src ^
-I C:/raylib/raylib/src/external ^
-L. ^
-L C:/raylib/raylib/src ^
-s USE_GLFW=3 ^
-s ASYNCIFY ^
-s TOTAL_MEMORY=67108864 ^
-s STACK_SIZE=1048576 ^
-s FORCE_FILESYSTEM=1 ^
--preload-file assets ^
--shell-file shell.html ^
C:/raylib/raylib/src/libraylib.web.a ^
-DPLATFORM_WEB ^
-s "EXPORTED_FUNCTIONS=[\"_free\",\"_malloc\",\"_main\"]" ^
-s EXPORTED_RUNTIME_METHODS=ccall

if errorlevel 1 (
    echo.
    echo Build FAILED.
    pause
    exit /b
)

echo.
echo Build complete.
echo.

start http://localhost:8000

python -m http.server 8000

pause