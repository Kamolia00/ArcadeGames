cmake_minimum_required(VERSION 4.2)
project(ArcadeGames)
set(CMAKE_CXX_STANDARD 14)
set(RAYLIB_DIR "D:/raylib-6.0_win64_mingw-w64")

get_filename_component(ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

include_directories("${ROOT_DIR}/src")
include_directories(${RAYLIB_DIR}/include)
link_directories(${RAYLIB_DIR}/lib)

add_executable(ArcadeGames
        "${ROOT_DIR}/src/main.cpp"
        "${ROOT_DIR}/src/xo/xo.cpp"                     "${ROOT_DIR}/src/xo/xo.h"
        "${ROOT_DIR}/src/xo/menuXo.cpp"                 "${ROOT_DIR}/src/xo/menuXo.h"
        "${ROOT_DIR}/src/connect4/connect4.cpp"         "${ROOT_DIR}/src/connect4/connect4.h"
        "${ROOT_DIR}/src/connect4/menuC4.cpp"           "${ROOT_DIR}/src/connect4/menuC4.h"
        "${ROOT_DIR}/src/player/player.cpp"             "${ROOT_DIR}/src/player/player.h"
        "${ROOT_DIR}/src/player/valid_input.cpp"        "${ROOT_DIR}/src/player/valid_input.h"
        "${ROOT_DIR}/src/snake/snake.cpp"               "${ROOT_DIR}/src/snake/snake.h"
        "${ROOT_DIR}/src/snake/constants.h"
        "${ROOT_DIR}/src/snake/snake_game.cpp"          "${ROOT_DIR}/src/snake/snake_game.h"
        "${ROOT_DIR}/src/snake/menu_snake.cpp"          "${ROOT_DIR}/src/snake/menu_snake.h"
        "${ROOT_DIR}/src/pong/ball.cpp"                 "${ROOT_DIR}/src/pong/ball.h"
        "${ROOT_DIR}/src/pong/pong.cpp"                 "${ROOT_DIR}/src/pong/pong.h"
        "${ROOT_DIR}/src/pong/menu_pong.h"
        "${ROOT_DIR}/src/pong/menu_pong.cpp"
        "${ROOT_DIR}/src/tetris/block.cpp"              "${ROOT_DIR}/src/tetris/block.h"
        "${ROOT_DIR}/src/tetris/blocks.cpp"             "${ROOT_DIR}/src/tetris/blocks.h"
        "${ROOT_DIR}/src/tetris/colors.cpp"             "${ROOT_DIR}/src/tetris/colors.h"
        "${ROOT_DIR}/src/tetris/game.cpp"               "${ROOT_DIR}/src/tetris/game.h"
        "${ROOT_DIR}/src/tetris/grid.cpp"               "${ROOT_DIR}/src/tetris/grid.h"
        "${ROOT_DIR}/src/tetris/position.cpp"           "${ROOT_DIR}/src/tetris/position.h"
        "${ROOT_DIR}/src/tetris/tetris_game.cpp"        "${ROOT_DIR}/src/tetris/tetris_game.h"
        "${ROOT_DIR}/src/space_invaders/space_invaders.h"
        "${ROOT_DIR}/src/space_invaders/game.cpp"
        "${ROOT_DIR}/src/space_invaders/menu.cpp"
)

target_link_libraries(ArcadeGames raylib winmm gdi32 opengl32)

add_custom_command(TARGET ArcadeGames POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${ROOT_DIR}/assets"
        $<TARGET_FILE_DIR:ArcadeGames>/assets
)
