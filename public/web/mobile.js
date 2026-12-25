// ---------------------------------------------------------------------------
// Mobile / touch support for ArcadeGamesByKamolia (single shared web build).
//
// This file is loaded by public/web/shell.html (and therefore by the generated
// public/index.html) on every device. It stays completely inactive on desktop
// mouse/keyboard machines and switches on for phones/tablets:
//   - fits the 1280x720 canvas to the visual viewport + safe areas
//   - replaces the pixel login canvas with a responsive DOM login on phones
//   - shows an on-screen gamepad that sends real keyboard events to raylib
//   - keeps the game's C++ context (menu, snake, pong, tetris, ...) in sync so
//     only the buttons needed by the current game are shown
// ---------------------------------------------------------------------------
(function () {
  'use strict';

  var root = document.documentElement;
  var body = document.body;

  var forced = null;
  try {
    forced = new URLSearchParams(window.location.search).get('touch');
  } catch (_) {}

  // C++ enum values from main.cpp (MobileContextId).
  var CONTEXT_NAMES = {
    0: 'menu',
    1: 'xo',
    2: 'c4',
    3: 'snake',
    4: 'pong_ai',
    5: 'pong_pvp',
    6: 'tetris',
    7: 'space_menu',
    8: 'space_solo',
    9: 'space_coop',
    10: 'pong_score',
    11: 'snake_game',
    12: 'tetris_game',
    13: 'pong_game_ai',
    14: 'pong_game_pvp'
  };

  // Key definitions sent as synthetic KeyboardEvents. Emscripten's GLFW
  // keyboard bridge reads event.keyCode, so define keyCode/which explicitly.
  var KEYS = {
    up: { key: 'ArrowUp', code: 'ArrowUp', keyCode: 38 },
    down: { key: 'ArrowDown', code: 'ArrowDown', keyCode: 40 },
    left: { key: 'ArrowLeft', code: 'ArrowLeft', keyCode: 37 },
    right: { key: 'ArrowRight', code: 'ArrowRight', keyCode: 39 },
    w: { key: 'w', code: 'KeyW', keyCode: 87 },
    a: { key: 'a', code: 'KeyA', keyCode: 65 },
    s: { key: 's', code: 'KeyS', keyCode: 83 },
    d: { key: 'd', code: 'KeyD', keyCode: 68 },
    p: { key: 'p', code: 'KeyP', keyCode: 80 },
    enter: { key: 'Enter', code: 'Enter', keyCode: 13 },
    escape: { key: 'Escape', code: 'Escape', keyCode: 27 },
    backspace: { key: 'Backspace', code: 'Backspace', keyCode: 8 },
    f: { key: 'f', code: 'KeyF', keyCode: 70 },
    l: { key: 'l', code: 'KeyL', keyCode: 76 },
    '1': { key: '1', code: 'Digit1', keyCode: 49 },
    '2': { key: '2', code: 'Digit2', keyCode: 50 },
    '3': { key: '3', code: 'Digit3', keyCode: 51 },
    '4': { key: '4', code: 'Digit4', keyCode: 52 },
    '5': { key: '5', code: 'Digit5', keyCode: 53 },
    '6': { key: '6', code: 'Digit6', keyCode: 54 },
    '7': { key: '7', code: 'Digit7', keyCode: 55 },
    '8': { key: '8', code: 'Digit8', keyCode: 56 }
  };

  var ACTIONS_SMALL = [
    { key: 'p', label: 'P', aria: 'Pause' },
    { key: 'escape', label: 'ESC', aria: 'Back' }
  ];

  // Numeric keypad for Pong score selection (canvas text input can't open the
  // mobile OS keyboard). Buttons emit real key events so raylib sees them.
  var PONG_NUMPAD = { id: 'numpad', pos: 'tc', type: 'numpad', label: 'SCORE', buttons: [
    { key: '1', label: '1' }, { key: '2', label: '2' }, { key: '3', label: '3' }, { key: '4', label: '4' },
    { key: '5', label: '5' }, { key: '6', label: '6' }, { key: '7', label: '7' }, { key: '8', label: '8' },
    { key: 'backspace', label: '\u232b', aria: 'Backspace', cls: 'ag-wide' },
    { key: 'enter', label: '\u21b5', aria: 'Confirm', cls: 'ag-wide' }
  ] };

  // Each group has an id, a screen corner, and a list of buttons or type:dpad.
  var CONTEXTS = {
    menu: [],
    xo: [
      { id: 'actions', pos: 'br', buttons: [
        { key: 'escape', label: 'ESC', aria: 'Back' },
        { key: 'enter', label: '\u21b5', aria: 'Confirm' }
      ] }
    ],
    c4: [
      { id: 'actions', pos: 'br', buttons: [
        { key: 'escape', label: 'ESC', aria: 'Back' },
        { key: 'enter', label: '\u21b5', aria: 'Confirm' }
      ] }
    ],
    // Snake menu: no P/ESC (only during gameplay).
    snake: [
      { id: 'dpad', pos: 'bl', type: 'dpad' }
    ],
    snake_game: [
      { id: 'dpad', pos: 'bl', type: 'dpad' },
      { id: 'actions', pos: 'br', buttons: ACTIONS_SMALL }
    ],
    // Tetris menu: no P/ESC (only during gameplay).
    tetris: [
      { id: 'dpad', pos: 'bl', type: 'dpad' },
      { id: 'actions', pos: 'br', buttons: [
        { key: 'enter', label: '\u21b5', aria: 'Confirm' }
      ] }
    ],
    tetris_game: [
      { id: 'dpad', pos: 'bl', type: 'dpad' },
      { id: 'actions', pos: 'br', buttons: ACTIONS_SMALL }
    ],
    // Pong setup menus: paddles visible, no P/ESC until gameplay.
    pong_ai: [
      { id: 'p1', pos: 'bl', type: 'stack', label: 'P1', buttons: [
        { key: 'w', label: '\u25b2', sub: 'W', aria: 'Paddle up' },
        { key: 's', label: '\u25bc', sub: 'S', aria: 'Paddle down' }
      ] }
    ],
    pong_pvp: [
      { id: 'p1', pos: 'bl', type: 'stack', label: 'P1', buttons: [
        { key: 'w', label: '\u25b2', sub: 'W', aria: 'Player 1 up' },
        { key: 's', label: '\u25bc', sub: 'S', aria: 'Player 1 down' }
      ] },
      { id: 'p2', pos: 'br', type: 'stack', label: 'P2', buttons: [
        { key: 'up', label: '\u25b2', sub: '\u2191', aria: 'Player 2 up' },
        { key: 'down', label: '\u25bc', sub: '\u2193', aria: 'Player 2 down' }
      ] }
    ],
    pong_game_ai: [
      { id: 'p1', pos: 'bl', type: 'stack', label: 'P1', buttons: [
        { key: 'w', label: '\u25b2', sub: 'W', aria: 'Paddle up' },
        { key: 's', label: '\u25bc', sub: 'S', aria: 'Paddle down' }
      ] },
      { id: 'actions', pos: 'br', buttons: ACTIONS_SMALL }
    ],
    pong_game_pvp: [
      { id: 'p1', pos: 'bl', type: 'stack', label: 'P1', buttons: [
        { key: 'w', label: '\u25b2', sub: 'W', aria: 'Player 1 up' },
        { key: 's', label: '\u25bc', sub: 'S', aria: 'Player 1 down' }
      ] },
      { id: 'p2', pos: 'br', type: 'stack', label: 'P2', buttons: [
        { key: 'up', label: '\u25b2', sub: '\u2191', aria: 'Player 2 up' },
        { key: 'down', label: '\u25bc', sub: '\u2193', aria: 'Player 2 down' }
      ] },
      { id: 'actions', pos: 'tm', buttons: ACTIONS_SMALL }
    ],
    // Pong score entry: only the numeric keypad + back/confirm.
    pong_score: [
      PONG_NUMPAD,
      { id: 'actions', pos: 'br', buttons: [
        { key: 'escape', label: 'ESC', aria: 'Back' }
      ] }
    ],
    // Space Invaders menu/setup screens: only confirm (no P/ESC during menus).
    space_menu: [
      { id: 'actions', pos: 'br', buttons: [
        { key: 'enter', label: '\u21b5', aria: 'Confirm' }
      ] }
    ],
    // Solo: split movement for two-thumb play (left = A, right = D), fire on both sides.
    space_solo: [
      { id: 'p1l', pos: 'bl', type: 'stack', label: 'MOVE', buttons: [
        { key: 'p', label: 'P', aria: 'Pause' },
        { key: 'escape', label: 'ESC', aria: 'Back' },
        { key: 'w', label: 'FIRE', sub: 'W / SPACE', cls: 'ag-fire', aria: 'Fire' },
        { key: 'a', label: '\u25c0', sub: 'A', aria: 'Left' }
      ] },
      { id: 'p1r', pos: 'br', type: 'stack', label: 'MOVE', buttons: [
        { key: 'f', label: 'AUTO', sub: 'FIRE', aria: 'Auto fire' },
        { key: 'w', label: 'FIRE', sub: 'W / SPACE', cls: 'ag-fire', aria: 'Fire' },
        { key: 'd', label: '\u25b6', sub: 'D', aria: 'Right' }
      ] }
    ],
    // Co-op: P1 left, P2 right. No P2 controls shown in solo (separate context).
    space_coop: [
      { id: 'p1', pos: 'bl', type: 'stack', label: 'P1', buttons: [
        { key: 'p', label: 'P', aria: 'Pause' },
        { key: 'escape', label: 'ESC', aria: 'Back' },
        { key: 'f', label: 'AUTO', sub: 'P1', aria: 'Auto fire P1' },
        { key: 'w', label: 'FIRE', sub: 'W', cls: 'ag-fire', aria: 'Player 1 fire' },
        { key: 'a', label: '\u25c0', sub: 'A', aria: 'Player 1 left' },
        { key: 'd', label: '\u25b6', sub: 'D', aria: 'Player 1 right' }
      ] },
      { id: 'p2', pos: 'br', type: 'stack', label: 'P2', buttons: [
        { key: 'l', label: 'AUTO', sub: 'P2', aria: 'Auto fire P2' },
        { key: 'up', label: 'FIRE', sub: '\u2191', cls: 'ag-fire', aria: 'Player 2 fire' },
        { key: 'left', label: '\u25c0', sub: '\u2190', aria: 'Player 2 left' },
        { key: 'right', label: '\u25b6', sub: '\u2192', aria: 'Player 2 right' }
      ] }
    ]
  };

  var enabled = false;
  var styleAdded = false;
  var touchOverlay = null;
  var currentContext = 'menu';
  var heldButtons = [];

  // -------------------------------------------------------------------------
  // CSS (all selectors are scoped to .ag-touch so desktop stays untouched)
  // -------------------------------------------------------------------------
  var MOBILE_CSS = [
    'html.ag-touch, html.ag-touch body { -webkit-text-size-adjust: 100%; overscroll-behavior: none; }',
    'body.ag-touch {',
    '  position: fixed !important; left: 0 !important; top: 0 !important; right: auto !important; bottom: auto !important;',
    '  width: var(--ag-vw, 100vw) !important; height: var(--ag-vh, 100dvh) !important;',
    '  padding: env(safe-area-inset-top, 0px) env(safe-area-inset-right, 0px) env(safe-area-inset-bottom, 0px) env(safe-area-inset-left, 0px) !important;',
    '  box-sizing: border-box !important; overflow: hidden !important;',
    '  -webkit-user-select: none; user-select: none; -webkit-touch-callout: none; -webkit-tap-highlight-color: transparent;',
    '}',
    'body.ag-touch:not(.auth-locked) { touch-action: none; }',
    'body.ag-touch.auth-locked { touch-action: manipulation; }',
    'body.ag-touch canvas#canvas {',
    '  width: min(100%, calc((var(--ag-vh, 100dvh) - env(safe-area-inset-top, 0px) - env(safe-area-inset-bottom, 0px)) * 16 / 9)) !important;',
    '  height: min(100%, calc((var(--ag-vw, 100vw) - env(safe-area-inset-left, 0px) - env(safe-area-inset-right, 0px)) * 9 / 16)) !important;',
    '  max-width: none !important; touch-action: none !important; -webkit-user-select: none; user-select: none;',
    '}',
    'body.ag-touch #logoutBtn {',
    '  top: calc(6px + env(safe-area-inset-top, 0px)) !important;',
    '  right: calc(10px + env(safe-area-inset-right, 0px)) !important;',
    '  left: auto !important; bottom: auto !important;',
    '  transform: scale(0.72) !important; transform-origin: top right !important;',
    '  z-index: 8900 !important; max-width: 170px !important; opacity: 0.82;',
    '  font-size: 13px !important; line-height: 13px !important; padding: 4px 7px !important;',
    '}',
    '#agFsBtn {',
    '  position: fixed; top: calc(6px + env(safe-area-inset-top, 0px)); left: calc(10px + env(safe-area-inset-left, 0px));',
    '  z-index: 8900; min-height: 30px; padding: 4px 9px; border: 1px solid rgba(50,150,200,0.7);',
    '  background: rgba(0,20,50,0.78); color: #bfe9ff; font: 12px/1 monospace; letter-spacing: 0.5px;',
    '  touch-action: manipulation; opacity: 0.88; display: none;',
    '}',
    'body.ag-touch #agFsBtn { display: inline-flex; align-items: center; justify-content: center; }',
    '#agFsBtn:active { background: rgba(50,150,200,0.35); }',

    // Rotate hint in portrait game view
    '#agRotateHint {',
    '  position: fixed; left: 50%; top: calc(58px + env(safe-area-inset-top, 0px)); transform: translateX(-50%);',
    '  z-index: 8950; padding: 4px 10px; border: 1px solid rgba(50,150,200,0.55); background: rgba(0,20,50,0.72);',
    '  color: #9ad7ff; font: 11px/1.4 monospace; letter-spacing: 0.4px; white-space: nowrap;',
    '  pointer-events: none; opacity: 0; transition: opacity 0.25s;',
    '}',
    'html.ag-portrait body.ag-touch:not(.auth-locked) #agRotateHint { opacity: 0.9; }',

    // Responsive DOM login (replaces the 1280x720 pixel canvas on touch devices)
    'body.ag-touch #authOverlay {',
    '  position: fixed !important; inset: 0 !important;',
    '  width: var(--ag-vw, 100vw) !important; height: var(--ag-vh, 100vh) !important;',
    '  padding: max(10px, env(safe-area-inset-top, 0px)) max(12px, env(safe-area-inset-right, 0px)) max(10px, env(safe-area-inset-bottom, 0px)) max(12px, env(safe-area-inset-left, 0px)) !important;',
    '  box-sizing: border-box !important; overflow-y: auto !important; -webkit-overflow-scrolling: touch; touch-action: pan-y;',
    '  align-items: flex-start !important; justify-content: center !important;',
    '  background: radial-gradient(circle at 20% 15%, rgba(102,191,255,0.10), transparent 36%),',
    '              radial-gradient(circle at 80% 85%, rgba(230,41,55,0.08), transparent 42%), #141428 !important;',
    '}',
    'body.ag-touch #authStage {',
    '  position: relative !important; left: auto !important; top: auto !important; transform: none !important;',
    '  width: min(100%, 430px) !important; max-width: 430px !important; height: auto !important; min-height: 0 !important;',
    '  margin: auto !important; flex: 0 0 auto !important; overflow: visible !important;',
    '  display: flex !important; flex-direction: column !important; gap: 10px !important;',
    '  padding: 22px 18px 18px !important; box-sizing: border-box !important;',
    '  background: rgba(8,18,42,0.94) !important; border: 2px solid #3296c8 !important;',
    '  box-shadow: 0 10px 40px rgba(0,0,0,0.55) !important;',
    '}',
    'body.ag-touch #authScene { display: none !important; }',
    'body.ag-touch #authTitle, body.ag-touch #authSub, body.ag-touch #authMessage, body.ag-touch #authHintMode {',
    '  position: static !important; left: auto !important; top: auto !important;',
    '  width: auto !important; height: auto !important; margin: 0 !important; padding: 0 !important; border: 0 !important;',
    '  overflow: visible !important; clip: auto !important; clip-path: none !important;',
    '  white-space: normal !important; opacity: 1 !important; pointer-events: none !important; text-align: center !important;',
    '  -webkit-user-select: none; user-select: none;',
    '}',
    'body.ag-touch #authTitle { order: 1; color: #fff !important; font: 700 26px/1.15 monospace !important; letter-spacing: 2px !important; text-shadow: 0 0 14px rgba(102,191,255,0.55); }',
    'body.ag-touch #authSub { order: 2; color: #66bfff !important; font: 13px/1.45 monospace !important; }',
    'body.ag-touch #authMessage { order: 4; color: #ff6e6e !important; font: 13px/1.4 monospace !important; }',
    'body.ag-touch #authMessage:empty { display: none !important; }',
    'body.ag-touch #authMessage.is-warn { color: #ffb95a !important; }',
    'body.ag-touch #authHintKeys { display: none !important; }',
    'body.ag-touch #authHintMode { order: 5; color: #8a8a9a !important; font: 11px/1.4 monospace !important; }',
    'body.ag-touch #authLinks { position: static !important; order: 6; display: flex !important; justify-content: center; gap: 10px; font: 12px/1.3 monospace !important; margin-top: 4px; }',
    'body.ag-touch #authLinks .auth-link { color: #9ad7ff !important; }',
    'body.ag-touch #authForm {',
    '  order: 3; position: static !important; display: grid !important; grid-template-columns: 1fr 1fr !important;',
    '  gap: 9px !important; width: 100% !important; margin: 0 !important; padding: 0 !important;',
    '  pointer-events: auto !important; touch-action: manipulation;',
    '}',
    'body.ag-touch #authOverlay .auth-control {',
    '  position: relative !important; left: auto !important; top: auto !important;',
    '  width: 100% !important; height: 46px !important; min-height: 46px !important; margin: 0 !important;',
    '  padding: 0 12px !important; opacity: 1 !important;',
    '  border: 2px solid #3296c8 !important; border-radius: 4px !important;',
    '  background: #001a66 !important; color: #fff !important; caret-color: #fff !important;',
    '  -webkit-text-fill-color: #fff !important; font: 16px/1.2 monospace !important; letter-spacing: 0.5px !important;',
    '  text-align: center !important; box-sizing: border-box !important; appearance: none !important; -webkit-appearance: none !important;',
    '  cursor: pointer; pointer-events: auto !important; touch-action: manipulation;',
    '  box-shadow: inset 0 0 0 1px rgba(255,255,255,0.06);',
    '}',
    'body.ag-touch #authUsername, body.ag-touch #authPassword { grid-column: 1 / -1 !important; text-align: left !important; background: #001344 !important; }',
    'body.ag-touch #authOverlay .auth-control::placeholder { color: #8a9bb8 !important; opacity: 1 !important; -webkit-text-fill-color: #8a9bb8 !important; }',
    'body.ag-touch #authOverlay .auth-control:focus { border-color: #50c8ff !important; outline: none !important; box-shadow: 0 0 0 2px rgba(80,200,255,0.25) !important; }',
    'body.ag-touch #authLoginTab, body.ag-touch #authSwitch { background: #0052ac !important; }',
    'body.ag-touch #authLoginTab.active, body.ag-touch #authSwitch.active { background: #3296c8 !important; border-color: #fff !important; color: #fff !important; }',
    'body.ag-touch #authSubmit { grid-column: 1 / -1 !important; background: #001a9a !important; font-size: 17px !important; font-weight: 700 !important; letter-spacing: 2px !important; }',
    'body.ag-touch #authSubmit:active { background: #3296c8 !important; }',
    'body.ag-touch #authMuteBtn { grid-column: 1 / -1 !important; justify-self: center !important; width: auto !important; min-width: 110px !important; height: 36px !important; min-height: 36px !important; padding: 0 16px !important; font-size: 13px !important; background: #6b141c !important; border-color: #e02836 !important; color: #ff9aa2 !important; }',
    'body.ag-touch #authMuteBtn.is-muted { background: #0d4a1a !important; border-color: #00e430 !important; color: #7dff99 !important; }',
    'body.ag-touch #authOverlay .auth-control:disabled { opacity: 0.55 !important; }',
    '@media (max-height: 520px) {',
    '  body.ag-touch #authStage { padding: 12px 14px !important; gap: 6px !important; }',
    '  body.ag-touch #authTitle { font-size: 20px !important; }',
    '  body.ag-touch #authSub { font-size: 11px !important; }',
    '  body.ag-touch #authForm { gap: 6px !important; }',
    '  body.ag-touch #authOverlay .auth-control { height: 38px !important; min-height: 38px !important; font-size: 14px !important; }',
    '  body.ag-touch #authMuteBtn { height: 32px !important; min-height: 32px !important; font-size: 12px !important; }',
    '  body.ag-touch #authHintMode { font-size: 10px !important; }',
    '}',

    // On-screen touch controls
    '#agTouch {',
    '  --ag-btn: clamp(60px, 13.5vmin, 84px);',
    '  position: fixed !important; inset: 0 !important; z-index: 9000; pointer-events: none; display: none;',
    '  font-family: monospace; -webkit-user-select: none; user-select: none;',
    '}',
    'body.ag-touch:not(.auth-locked) #agTouch { display: block; }',
    'body.ag-touch.auth-locked #agTouch { display: none !important; }',
    '#agTouch[data-context="menu"] { display: none !important; }',
    '#agTouch .ag-group {',
    '  position: absolute; display: flex; flex-direction: row; align-items: center; gap: 5px; pointer-events: none;',
    '}',
    /* Raise bottom groups above the canvas MUTE/Back area. */
    '#agTouch .ag-group.bl { left: calc(8px + env(safe-area-inset-left, 0px)); bottom: calc(86px + env(safe-area-inset-bottom, 0px)); }',
    '#agTouch .ag-group.br { right: calc(8px + env(safe-area-inset-right, 0px)); bottom: calc(86px + env(safe-area-inset-bottom, 0px)); }',
    '#agTouch .ag-group.bc { left: 50%; bottom: calc(86px + env(safe-area-inset-bottom, 0px)); transform: translateX(-50%); }',
    '#agTouch .ag-group.tc { left: 50%; top: calc(8px + env(safe-area-inset-top, 0px)); transform: translateX(-50%); }',
    '#agTouch .ag-group.tm { left: 50%; top: calc(44px + env(safe-area-inset-top, 0px)); transform: translateX(-50%); }',
    '#agTouch .ag-group.stack { flex-direction: column; gap: 7px; }',
    '#agTouch .ag-ship { display: flex; flex-direction: column; gap: 6px; align-items: center; pointer-events: none; }',
    '#agTouch .ag-ship-move { display: flex; gap: 8px; pointer-events: none; }',
    '#agTouch .ag-numpad-wrap { display: flex; flex-wrap: wrap; gap: 4px; justify-content: center; max-width: min(320px, 82vw); pointer-events: none; }',
    '#agTouch .ag-btn.ag-wide { width: calc(var(--ag-btn) * 1.35); min-width: calc(var(--ag-btn) * 1.35); font-size: calc(var(--ag-btn) * 0.3); }',
    '#agTouch .ag-group-label {',
    '  position: absolute; left: 50%; top: -16px; transform: translateX(-50%);',
    '  color: #9ad7ff; font: 10px/1 monospace; letter-spacing: 0.7px; opacity: 0.9;',
    '  text-shadow: 0 1px 2px rgba(0,0,0,0.9); pointer-events: none; white-space: nowrap;',
    '}',
    '#agTouch .ag-dpad {',
    '  display: grid; grid-template-columns: repeat(3, var(--ag-btn)); grid-template-rows: repeat(2, var(--ag-btn));',
    '  gap: 7px;',
    '}',
    '#agTouch .ag-dpad .ag-btn[data-dir="up"] { grid-area: 1 / 2; }',
    '#agTouch .ag-dpad .ag-btn[data-dir="left"] { grid-area: 2 / 1; }',
    '#agTouch .ag-dpad .ag-btn[data-dir="down"] { grid-area: 2 / 2; }',
    '#agTouch .ag-dpad .ag-btn[data-dir="right"] { grid-area: 2 / 3; }',
    '#agTouch .ag-actions .ag-btn { --ag-btn: clamp(42px, 9vmin, 54px); }',
    '#agTouch .ag-dpad, #agTouch .ag-ship-move, #agTouch .ag-stack { --ag-btn: clamp(64px, 14.5vmin, 90px); }',
    '#agTouch .ag-dpad .ag-btn, #agTouch .ag-ship-move .ag-btn, #agTouch .ag-stack .ag-btn { --ag-btn: clamp(64px, 14.5vmin, 90px); }',
    '#agTouch .ag-btn {',
    '  pointer-events: auto; touch-action: none; -webkit-user-select: none; user-select: none;',
    '  width: var(--ag-btn); height: var(--ag-btn); min-width: var(--ag-btn); min-height: var(--ag-btn);',
    '  flex: 0 0 auto; margin: 0; padding: 0; box-sizing: border-box;',
    '  display: flex; flex-direction: column; align-items: center; justify-content: center; gap: 2px;',
    '  border: 2px solid rgba(102,191,255,0.78); border-radius: 9px;',
    '  background: rgba(0,30,80,0.48); color: #fff;',
    '  font-family: monospace; font-weight: 700; line-height: 1;',
    '  font-size: calc(var(--ag-btn) * 0.38);',
    '  text-shadow: 0 1px 2px rgba(0,0,0,0.95);',
    '  box-shadow: 0 2px 7px rgba(0,0,0,0.4), inset 0 0 0 1px rgba(255,255,255,0.08);',
    '  -webkit-backdrop-filter: blur(2px); backdrop-filter: blur(2px);',
    '  opacity: 0.72; cursor: pointer; -webkit-tap-highlight-color: transparent;',
    '}',
    '#agTouch .ag-btn .ag-glyph { display: block; pointer-events: none; }',
    '#agTouch .ag-btn .ag-sub { display: block; font-size: calc(var(--ag-btn) * 0.19); font-weight: 400; opacity: 0.86; letter-spacing: 0.4px; pointer-events: none; }',
    '#agTouch .ag-btn.ag-fire { border-color: rgba(255,190,90,0.85); background: rgba(100,45,0,0.5); color: #ffd18a; font-size: calc(var(--ag-btn) * 0.28); min-width: calc(var(--ag-btn) * 1.55); width: auto; padding: 0 10px; }',
    '#agTouch .ag-btn.is-down { opacity: 1; background: rgba(50,150,200,0.88); border-color: #fff; transform: scale(0.95); }',
    '#agTouch .ag-btn.ag-fire.is-down { background: rgba(255,161,0,0.88); border-color: #fff; color: #111; }',
    '#agTouch .ag-actions .ag-btn .ag-glyph { font-size: calc(var(--ag-btn) * 0.36); }',
    /* Per-game placement tweaks */
    '#agTouch[data-context="snake"] .ag-group.bl, #agTouch[data-context="snake"] .ag-group.br, #agTouch[data-context="snake_game"] .ag-group.bl, #agTouch[data-context="snake_game"] .ag-group.br { bottom: calc(104px + env(safe-area-inset-bottom, 0px)); }',
    '#agTouch[data-context="tetris"] .ag-group.bl, #agTouch[data-context="tetris"] .ag-group.br, #agTouch[data-context="tetris_game"] .ag-group.bl, #agTouch[data-context="tetris_game"] .ag-group.br { bottom: calc(112px + env(safe-area-inset-bottom, 0px)); }',
    '#agTouch[data-context="snake"] .ag-dpad, #agTouch[data-context="snake_game"] .ag-dpad, #agTouch[data-context="tetris"] .ag-dpad, #agTouch[data-context="tetris_game"] .ag-dpad { --ag-btn: clamp(62px, 13.8vmin, 86px); gap: 8px; }',
    '#agTouch[data-context="snake"] .ag-dpad .ag-btn, #agTouch[data-context="snake_game"] .ag-dpad .ag-btn, #agTouch[data-context="tetris"] .ag-dpad .ag-btn, #agTouch[data-context="tetris_game"] .ag-dpad .ag-btn { --ag-btn: clamp(62px, 13.8vmin, 86px); }',
    '#agTouch[data-context="space_solo"], #agTouch[data-context="space_coop"] { --ag-btn: clamp(64px, 14.5vmin, 90px); }',
    '#agTouch[data-context="space_solo"] .ag-btn.ag-fire, #agTouch[data-context="space_coop"] .ag-btn.ag-fire { min-width: calc(var(--ag-btn) * 1.7); }',
    '@media (max-height: 520px) {',
    '  #agTouch { --ag-btn: clamp(38px, 8.2vmin, 52px); }',
    '  #agTouch .ag-group.bl, #agTouch .ag-group.br, #agTouch .ag-group.bc { bottom: calc(64px + env(safe-area-inset-bottom, 0px)); }',
    '  #agTouch[data-context="snake"] .ag-group.bl, #agTouch[data-context="snake"] .ag-group.br, #agTouch[data-context="snake_game"] .ag-group.bl, #agTouch[data-context="snake_game"] .ag-group.br { bottom: calc(82px + env(safe-area-inset-bottom, 0px)); }',
    '  #agTouch[data-context="tetris"] .ag-group.bl, #agTouch[data-context="tetris"] .ag-group.br, #agTouch[data-context="tetris_game"] .ag-group.bl, #agTouch[data-context="tetris_game"] .ag-group.br { bottom: calc(88px + env(safe-area-inset-bottom, 0px)); }',
    '}'
  ].join('\n');

  function ensureStyle() {
    if (styleAdded) return;
    styleAdded = true;
    var style = document.createElement('style');
    style.id = 'agMobileStyle';
    style.textContent = MOBILE_CSS;
    document.head.appendChild(style);
  }

  // -------------------------------------------------------------------------
  // Synthetic keyboard events for raylib / Emscripten GLFW
  // -------------------------------------------------------------------------
  function dispatchKey(def, type) {
    var event;
    try {
      event = new KeyboardEvent(type, {
        key: def.key,
        code: def.code,
        keyCode: def.keyCode,
        which: def.keyCode,
        bubbles: true,
        cancelable: true,
        composed: true
      });
    } catch (_) {
      event = document.createEvent('Event');
      event.initEvent(type, true, true);
    }
    try {
      if (event.keyCode !== def.keyCode) {
        Object.defineProperty(event, 'keyCode', { get: function () { return def.keyCode; } });
      }
      if (event.which !== def.keyCode) {
        Object.defineProperty(event, 'which', { get: function () { return def.keyCode; } });
      }
    } catch (_) {}
    // Mark our synthetic keys so shell.html's Enter-to-click bridge does not
    // fire an extra canvas click on top of the real raylib Enter key.
    try {
      if (event.__arcadeTouchKey !== true) {
        Object.defineProperty(event, '__arcadeTouchKey', { value: true });
      }
    } catch (_) {
      event.__arcadeTouchKey = true;
    }
    window.dispatchEvent(event);
  }

  function releaseButton(entry) {
    if (!entry || !entry.active) return;
    entry.active = false;
    entry.toggledOn = false;
    if (entry.intervalId) { try { clearInterval(entry.intervalId); } catch (_) {} entry.intervalId = null; }
    entry.el.classList.remove('is-down');
    dispatchKey(entry.def, 'keyup');
    for (var i = heldButtons.length - 1; i >= 0; i--) {
      if (heldButtons[i] === entry) heldButtons.splice(i, 1);
    }
  }

  function releaseAll() {
    heldButtons.slice().forEach(releaseButton);
  }

  function bindTouchButton(button, keyDef, spec) {
    if (!keyDef) return;
    var smallClass = spec && spec.small;
    if (smallClass) button.classList.add('ag-small');
    var entry = { def: keyDef, el: button, active: false, pointerId: null, toggleHold: !!(spec && spec.toggle === 'hold'), toggledOn: false };
    var pressedAt = 0;

    function doRelease() {
      if (!entry.active) return;
      entry.active = false;
      entry.toggledOn = false;
      entry.pointerId = null;
      if (entry.intervalId) { try { clearInterval(entry.intervalId); } catch (_) {} entry.intervalId = null; }
      entry.el.classList.remove('is-down');
      dispatchKey(entry.def, 'keyup');
      for (var i = heldButtons.length - 1; i >= 0; i--) {
        if (heldButtons[i] === entry) heldButtons.splice(i, 1);
      }
    }

    function toggleAutoFire() {
      if (entry.toggledOn) {
        doRelease();
      } else {
        entry.toggledOn = true;
        entry.active = true;
        button.classList.add('is-down');
        heldButtons.push(entry);
        dispatchKey(keyDef, 'keydown');
        // Repeat keydown while active so auto-fire keeps working even if focus
        // changes or manual fire releases the same key.
        entry.intervalId = setInterval(function () {
          if (!entry.active || !entry.toggledOn) return;
          dispatchKey(keyDef, 'keydown');
        }, 120);
      }
    }

    button.addEventListener('pointerdown', function (event) {
      if (event.pointerType === 'mouse' && event.button !== 0) return;
      event.preventDefault();
      event.stopPropagation();

      // Auto-fire toggle: latch on tap end/click to avoid double-toggle.
      if (entry.toggleHold) {
        entry.pointerId = event.pointerId;
        try { button.setPointerCapture(event.pointerId); } catch (_) {}
        return;
      }

      if (entry.active) return;
      entry.active = true;
      entry.pointerId = event.pointerId;
      pressedAt = Date.now();
      try { button.setPointerCapture(event.pointerId); } catch (_) {}
      button.classList.add('is-down');
      heldButtons.push(entry);
      dispatchKey(keyDef, 'keydown');
    });

    function up(event) {
      if (entry.toggleHold) {
        if (event && entry.pointerId != null && event.pointerId !== undefined && event.pointerId !== entry.pointerId) return;
        if (event) {
          event.preventDefault();
          event.stopPropagation();
        }
        toggleAutoFire();
        entry.pointerId = null;
        return;
      }
      if (!entry.active) return;
      if (event && entry.pointerId != null && event.pointerId !== entry.pointerId) return;
      if (event) {
        event.preventDefault();
        event.stopPropagation();
      }
      // Hold briefly so raylib sees the key for at least one frame.
      var elapsed = Date.now() - pressedAt;
      if (elapsed < 120) {
        setTimeout(doRelease, 120 - elapsed);
      } else {
        doRelease();
      }
    }

    button.addEventListener('pointerup', up);
    button.addEventListener('pointercancel', function (event) {
      if (entry.toggleHold) { entry.pointerId = null; return; }
      up(event);
    });
    button.addEventListener('lostpointercapture', function (event) {
      if (entry.toggleHold) return;
      up(event);
    });
    button.addEventListener('contextmenu', function (event) { event.preventDefault(); });
    button.addEventListener('click', function (event) { event.preventDefault(); event.stopPropagation(); });
    // Keep keyboard focus away from the game canvas / login fields.
    button.addEventListener('focus', function () { try { button.blur(); } catch (_) {} });
    button.tabIndex = -1;
  }

  function makeButton(spec) {
    var button = document.createElement('button');
    button.type = 'button';
    button.className = 'ag-btn' + (spec.cls ? ' ' + spec.cls : '');
    button.setAttribute('aria-label', spec.aria || spec.label);
    button.setAttribute('data-key', spec.key);
    var glyph = document.createElement('span');
    glyph.className = 'ag-glyph';
    glyph.textContent = spec.label;
    button.appendChild(glyph);
    if (spec.sub) {
      var sub = document.createElement('span');
      sub.className = 'ag-sub';
      sub.textContent = spec.sub;
      button.appendChild(sub);
    }
    bindTouchButton(button, KEYS[spec.key]);
    return button;
  }

  function makeDpad(spec) {
    var group = document.createElement('div');
    group.className = 'ag-group ag-dpad ' + ((spec && spec.pos) || 'bl');
    [
      { dir: 'up', key: 'up', label: '\u25b2', aria: 'Up' },
      { dir: 'left', key: 'left', label: '\u25c0', aria: 'Left' },
      { dir: 'down', key: 'down', label: '\u25bc', aria: 'Down' },
      { dir: 'right', key: 'right', label: '\u25b6', aria: 'Right' }
    ].forEach(function (item) {
      var btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'ag-btn';
      btn.setAttribute('data-dir', item.dir);
      btn.setAttribute('aria-label', item.aria);
      var glyph = document.createElement('span');
      glyph.className = 'ag-glyph';
      glyph.textContent = item.label;
      btn.appendChild(glyph);
      bindTouchButton(btn, KEYS[item.key]);
      group.appendChild(btn);
    });
    return group;
  }

  function buildGroup(spec) {
    if (spec.type === 'dpad') return makeDpad(spec);
    var group = document.createElement('div');
    group.className = 'ag-group ag-' + spec.id + ' ' + spec.pos + (spec.type ? ' ' + spec.type : '');
    if (spec.label) {
      var label = document.createElement('span');
      label.className = 'ag-group-label';
      label.textContent = spec.label;
      group.appendChild(label);
    }

    // Space-invaders ship layout: FIRE above, movement row below.
    if (spec.type === 'ship') {
      var ship = document.createElement('div');
      ship.className = 'ag-ship';
      var fire = (spec.buttons || []).find(function (b) { return b.cls && b.cls.indexOf('ag-fire') !== -1; });
      if (fire) ship.appendChild(makeButton(fire));
      var move = document.createElement('div');
      move.className = 'ag-ship-move';
      (spec.buttons || []).forEach(function (buttonSpec) {
        if (buttonSpec === fire) return;
        move.appendChild(makeButton(buttonSpec));
      });
      ship.appendChild(move);
      group.appendChild(ship);
      return group;
    }

    // Numpad: wrap for small screens.
    if (spec.type === 'numpad') {
      var wrap = document.createElement('div');
      wrap.className = 'ag-numpad-wrap';
      (spec.buttons || []).forEach(function (buttonSpec) {
        wrap.appendChild(makeButton(buttonSpec));
      });
      group.appendChild(wrap);
      return group;
    }

    (spec.buttons || []).forEach(function (buttonSpec) {
      group.appendChild(makeButton(buttonSpec));
    });
    return group;
  }

  function renderContext(name) {
    if (!touchOverlay) return;
    touchOverlay.setAttribute('data-context', name);
    touchOverlay.innerHTML = '';
    var groups = CONTEXTS[name] || [];
    groups.forEach(function (spec) {
      touchOverlay.appendChild(buildGroup(spec));
    });
  }

  function normalizeContext(context) {
    if (typeof context === 'number') return CONTEXT_NAMES[context] || 'menu';
    if (typeof context === 'string') {
      if (CONTEXT_NAMES[context]) return CONTEXT_NAMES[context];
      if (CONTEXTS[context]) return context;
    }
    return 'menu';
  }

  function applyContext(name, force) {
    name = normalizeContext(name);
    if (!force && name === currentContext) return;
    releaseAll();
    currentContext = name;
    renderContext(name);
  }

  // -------------------------------------------------------------------------
  // Viewport fitting + global mobile event guards
  // -------------------------------------------------------------------------
  function updateViewport() {
    var vv = window.visualViewport;
    var w = vv ? vv.width : window.innerWidth;
    var h = vv ? vv.height : window.innerHeight;
    root.style.setProperty('--ag-vw', Math.round(w * 100) / 100 + 'px');
    root.style.setProperty('--ag-vh', Math.round(h * 100) / 100 + 'px');
    root.classList.toggle('ag-portrait', h > w);
  }

  function targetInAuthOverlay(event) {
    var target = event && event.target;
    if (!target || !target.closest) return false;
    return !!target.closest('#authOverlay');
  }

  function bindGlobalGuards() {
    window.addEventListener('resize', updateViewport, { passive: true });
    window.addEventListener('orientationchange', function () {
      updateViewport();
      setTimeout(updateViewport, 120);
      setTimeout(updateViewport, 400);
    }, { passive: true });
    if (window.visualViewport) {
      window.visualViewport.addEventListener('resize', updateViewport, { passive: true });
      window.visualViewport.addEventListener('scroll', updateViewport, { passive: true });
    }

    // Stop pull-to-refresh / page rubber-banding during gameplay while leaving
    // the login overlay free to scroll on small screens.
    document.addEventListener('touchmove', function (event) {
      if (!enabled) return;
      if (body.classList.contains('auth-locked') && targetInAuthOverlay(event)) return;
      if (event.cancelable) event.preventDefault();
    }, { passive: false });

    document.addEventListener('gesturestart', function (event) { event.preventDefault(); }, { passive: false });
    document.addEventListener('gesturechange', function (event) { event.preventDefault(); }, { passive: false });
    document.addEventListener('contextmenu', function (event) {
      if (!enabled) return;
      var t = event.target;
      if (body.classList.contains('auth-locked') && t && t.closest && t.closest('#authOverlay input')) return;
      event.preventDefault();
    }, { passive: false });
    document.addEventListener('dblclick', function (event) { if (enabled) event.preventDefault(); }, { passive: false });

    // A touch on a hybrid device (for example a touchscreen laptop) switches
    // the touch UI on the first real touch, so desktop mice stay unaffected.
    window.addEventListener('touchstart', function () {
      if (enabled || forced === '0') return;
      if (window.innerWidth <= 1024) enableTouch();
    }, { passive: true, capture: true });

    window.addEventListener('blur', function () { if (enabled) releaseAll(); });
    document.addEventListener('visibilitychange', function () {
      if (document.hidden && enabled) releaseAll();
    });
    document.addEventListener('fullscreenchange', function () { updateFsButton(); updateViewport(); setTimeout(updateViewport, 120); });
    document.addEventListener('webkitfullscreenchange', function () { updateFsButton(); updateViewport(); setTimeout(updateViewport, 120); });
  }

  // -------------------------------------------------------------------------
  // Enable / disable
  // -------------------------------------------------------------------------
  function isFullscreen() {
    return !!(document.fullscreenElement || document.webkitFullscreenElement);
  }
  function updateFsButton() {
    var btn = document.getElementById('agFsBtn');
    if (btn) btn.textContent = isFullscreen() ? 'EXIT FULL' : 'FULLSCREEN';
  }
  function toggleFullscreen() {
    if (isFullscreen()) {
      var exit = document.exitFullscreen || document.webkitExitFullscreen;
      if (exit) try { exit.call(document); } catch (_) {}
      return;
    }
    var el = document.documentElement;
    var req = el.requestFullscreen || el.webkitRequestFullscreen;
    if (req) {
      try {
        var p = req.call(el);
        if (p && p.catch) p.catch(function () {});
      } catch (_) {}
    }
  }

  function ensureOverlay() {
    if (touchOverlay) return;
    touchOverlay = document.createElement('div');
    touchOverlay.id = 'agTouch';
    touchOverlay.setAttribute('aria-hidden', 'false');
    touchOverlay.setAttribute('data-context', currentContext);
    document.body.appendChild(touchOverlay);

    var hint = document.createElement('div');
    hint.id = 'agRotateHint';
    hint.textContent = 'Rotate phone for a bigger view';
    document.body.appendChild(hint);

    var fs = document.createElement('button');
    fs.id = 'agFsBtn';
    fs.type = 'button';
    fs.textContent = 'FULLSCREEN';
    var fsLast = 0;
    var fsHandler = function (e) {
      e.preventDefault(); e.stopPropagation();
      var now = Date.now();
      if (now - fsLast < 400) return;
      fsLast = now;
      toggleFullscreen();
    };
    fs.addEventListener('click', fsHandler);
    fs.addEventListener('touchend', fsHandler, { passive: false });
    document.body.appendChild(fs);
    updateFsButton();
  }

  function enableTouch() {
    if (enabled) return;
    enabled = true;
    root.classList.add('ag-touch');
    body.classList.add('ag-touch');
    ensureStyle();
    ensureOverlay();
    updateViewport();
    applyContext(currentContext, true);
  }

  function disableTouch() {
    if (!enabled) return;
    releaseAll();
    enabled = false;
    root.classList.remove('ag-touch', 'ag-portrait');
    body.classList.remove('ag-touch');
    if (touchOverlay && touchOverlay.parentNode) touchOverlay.parentNode.removeChild(touchOverlay);
    var hint = document.getElementById('agRotateHint');
    if (hint && hint.parentNode) hint.parentNode.removeChild(hint);
    var fs = document.getElementById('agFsBtn');
    if (fs && fs.parentNode) fs.parentNode.removeChild(fs);
    touchOverlay = null;
  }

  function initialTouchDevice() {
    if (forced === '0') return false;
    if (forced === '1') return true;
    var coarse = false;
    var noHover = false;
    try {
      coarse = window.matchMedia('(pointer: coarse)').matches;
      noHover = window.matchMedia('(hover: none)').matches;
    } catch (_) {}
    if (coarse) return true;
    return !!(navigator.maxTouchPoints > 0 && noHover);
  }

  // -------------------------------------------------------------------------
  // Public API (called from C++ main.cpp via EM_ASM)
  // -------------------------------------------------------------------------
  window.arcadeMobile = {
    setContext: function (context) {
      var name = normalizeContext(context);
      if (!enabled) {
        currentContext = name;
        return;
      }
      applyContext(name);
    },
    get context() { return currentContext; },
    enable: enableTouch,
    disable: disableTouch
  };

  bindGlobalGuards();
  if (initialTouchDevice()) {
    enableTouch();
  } else if (forced === '1') {
    enableTouch();
  }
})();
