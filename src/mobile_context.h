#ifndef MOBILE_CONTEXT_H
#define MOBILE_CONTEXT_H

// Touch-control layout ids shared between main.cpp and the games that change
// mode mid-session (Space Invaders solo / co-op). Must match CONTEXT_NAMES in
// public/web/mobile.js.
enum MobileContextId
{
    MOBILE_CTX_MENU = 0,
    MOBILE_CTX_XO = 1,
    MOBILE_CTX_C4 = 2,
    MOBILE_CTX_SNAKE = 3,
    MOBILE_CTX_PONG_AI = 4,
    MOBILE_CTX_PONG_PVP = 5,
    MOBILE_CTX_TETRIS = 6,
    MOBILE_CTX_SPACE_MENU = 7,
    MOBILE_CTX_SPACE_SOLO = 8,
    MOBILE_CTX_SPACE_COOP = 9,
    MOBILE_CTX_PONG_SCORE = 10,
    MOBILE_CTX_SNAKE_GAME = 11,
    MOBILE_CTX_TETRIS_GAME = 12,
    MOBILE_CTX_PONG_GAME_AI = 13,
    MOBILE_CTX_PONG_GAME_PVP = 14
};

void setMobileContext(int context);

// Central mute control. Applies master volume and pauses/resumes the global
// menu bgm so every SFX/music source is silenced consistently (important on
// mobile browsers where multiple WebAudio paths can exist).
void SyncMuteState();
void ToggleMute();

#endif
