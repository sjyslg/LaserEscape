// Game.h
// Laser wave data structures and game function declarations
// Selina Song and Aayush Shah

#ifndef GAME_H_
#define GAME_H_

#include <stdint.h>
#include <stdbool.h>

#define PLAYER_W    20
#define PLAYER_H    20
#define PLAYER_VSPD  4

// LASER WAVE
// Each wave is a horizontal bar that slides downward across the 128x160 screen.
// The bar has one horizontal gap at a random x position — the player must
// align with the gap (using the slidepot) before the wave reaches them.
//
//   ████████████████████  [GAP_W px wide]  ████████████   <- wave.y (top edge)
//                         ↓ moves down LASER_SPEED px each 2Hz tick
//
// Collision: player y-range overlaps wave AND player not inside gap horizontally.

#define MAX_WAVES    4
#define LASER_H      6     // thickness of each beam in pixels
#define GAP_W       30     // safe opening width (wider than PLAYER_W=20 for margin)
#define LASER_SPEED 10     // px per 2Hz tick  (~16 sec to cross full screen)

// Score lives in Game.cpp; top of screen (y=0..11) is reserved for live score text.
// Waves start at y=-LASER_H so they are off-screen initially.
#define SCORE_ROW   19     // character row for live score (bottom of screen)

struct LaserWave {
  int16_t y;        // top edge of the wave
  uint8_t gap_x;    // left edge of the horizontal safe opening
  bool    active;
  bool    scored;
};

extern LaserWave       waves[MAX_WAVES];
extern volatile uint32_t score;
extern volatile int16_t  playerX;
extern volatile int16_t  playerY;

void Waves_Init(void);
void Wave_Spawn(int i);
void Waves_Update(void);
void Waves_SpawnNew(void);
void Wave_Erase(int i);
void Wave_Draw(int i);
void DrawPlayer(void);
bool CheckCollision(void);
void Game_Init(void);
void Game_End(void);

#endif