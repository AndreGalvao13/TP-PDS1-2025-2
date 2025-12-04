#ifndef _CONSTANTS_H_
#define _CONSTANTS_H_

#define GAME_KEY_SEEN 1
#define GAME_KEY_DOWN 2

#define DISPLAY_BUFFER_WIDTH 1408.0
#define DISPLAY_BUFFER_HEIGHT 720.0

#define DISPLAY_SCALE 1.0
#define DISPLAY_WIDTH DISPLAY_SCALE * DISPLAY_BUFFER_WIDTH
#define DISPLAY_HEIGHT DISPLAY_SCALE * DISPLAY_BUFFER_HEIGHT

// Jogo
#define MAX_DECK_SIZE 20
#define MAX_HAND_SIZE 10
#define MAX_ENEMIES 2
#define MAX_AI_ACTIONS 3
#define MAX_COMBATS 10

// Posições
#define DRAW_DECK_X 1240
#define DRAW_DECK_Y 540
#define DECK_WIDTH 130
#define DECK_HEIGHT 130

#define DRAW_DECK_SCALE 1.0f   
#define DISCARD_DECK_SCALE 1.5f 

#define DISCARD_DECK_X 20
#define DISCARD_DECK_Y 500

#define PLAYER_BEGIN_X 300
#define PLAYER_BEGIN_Y 200
#define PLAYER_RADIUS 110

#define ENEMY_BEGIN_X 800
#define ENEMY_BEGIN_Y 250
#define ENEMY_RADIUS 75

#define ENERGY_X 180
#define ENERGY_Y 60

#define HEALTH_BAR_HEIGHT 20
#define HEALTH_BAR_BACKGROUND_EXTRA 1
#define HEALTH_BAR_RX 0
#define HEALTH_BAR_RY 0

#define HAND_BEGIN_Y 500
#define CARD_WIDTH 170
#define CARD_HEIGHT 210
#define CARD_SPACING 30

#define STRONG_ENEMY_SPRITE_PATH "inimigo_forte.png"
#define WEAK_ENEMY_SPRITE_PATH "inimigo_fraco.png"
#define PLAYER_SPRITE_PATH "player.png"
#define BACKGROUND_IMAGE "background.png"
#define DISCARD_IMAGE "descarte.png"
#define BUY_IMAGE "compra.jpg"
#define DECK_SCALE_FACTOR 1.5 

typedef enum {
  MOVE_LEFT = 0,
  MOVE_RIGHT = 1,
} CursorMovementDirection;

#endif