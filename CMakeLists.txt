cmake_minimum_required(VERSION 4.2)
project(ArcadeGames)
set(CMAKE_CXX_STANDARD 14)
set(RAYLIB_DIR "D:/raylib-6.0_win64_mingw-w64")

include_directories(src)
include_directories(${RAYLIB_DIR}/include)
link_directories(${RAYLIB_DIR}/lib)

add_executable(ArcadeGames
        src/main.cpp
        src/xo/xo.cpp                     src/xo/xo.h
        src/xo/menuXo.cpp                 src/xo/menuXo.h
        src/connect4/connect4.cpp         src/connect4/connect4.h
        src/connect4/menuC4.cpp           src/connect4/menuC4.h
        src/player/player.cpp             src/player/player.h
        src/player/valid_input.cpp        src/player/valid_input.h
        src/snake/snake.cpp               src/snake/snake.h
        src/snake/constants.h
        src/snake/snake_game.cpp          src/snake/snake_game.h
        src/snake/menu_snake.cpp          src/snake/menu_snake.h
        src/pong/ball.cpp                 src/pong/ball.h
        src/pong/pong.cpp                 src/pong/pong.h
        src/pong/menu_pong.h
        src/pong/menu_pong.cpp
        src/tetris/block.cpp              src/tetris/block.h
        src/tetris/blocks.cpp             src/tetris/blocks.h
        src/tetris/colors.cpp             src/tetris/colors.h
        src/tetris/game.cpp               src/tetris/game.h
        src/tetris/grid.cpp               src/tetris/grid.h
        src/tetris/position.cpp           src/tetris/position.h
        src/tetris/tetris_game.cpp        src/tetris/tetris_game.h
        src/space_invaders/space_invaders.h
        src/space_invaders/game.cpp
        src/space_invaders/menu.cpp
)

target_link_libraries(ArcadeGames raylib winmm gdi32 opengl32)

add_custom_command(TARGET ArcadeGames POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:ArcadeGames>/assets
)
