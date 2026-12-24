@echo off
title ArcadeGamesByKamolia Web Build

cd /d "%~dp0.."
call D:\emsdk\emsdk_env.bat

echo.
echo ==========================
echo Building WebAssembly...
echo ==========================
echo.

D:\emsdk\upstream\emscripten\emcc.exe ^
-o public/index.html ^
src/main.cpp ^
"src/xo/xo.cpp" ^
"src/xo/menuXo.cpp" ^
"src/connect4/connect4.cpp" ^
"src/connect4/menuC4.cpp" ^
"src/player/player.cpp" ^
"src/player/valid_input.cpp" ^
"src/snake/snake.cpp" ^
"src/snake/snake_game.cpp" ^
"src/snake/menu_snake.cpp" ^
"src/pong/pong.cpp" ^
"src/pong/ball.cpp" ^
"src/pong/menu_pong.cpp" ^
"src/tetris/block.cpp" ^
"src/tetris/blocks.cpp" ^
"src/tetris/colors.cpp" ^
"src/tetris/game.cpp" ^
"src/tetris/grid.cpp" ^
"src/tetris/position.cpp" ^
"src/tetris/tetris_game.cpp" ^
"src/space_invaders/game.cpp" ^
"src/space_invaders/menu.cpp" ^
-Wall ^
-std=gnu++14 ^
-D_DEFAULT_SOURCE ^
-Wno-missing-braces ^
-Os ^
-I src ^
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
--shell-file public/web/shell.html ^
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

python -m http.server 8000 --directory public

pause
