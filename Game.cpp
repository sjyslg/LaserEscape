// Game.cpp
// Laser wave logic, collision detection, sprite drawing
// Selina Song and Aayush Shah

#include <ti/devices/msp/msp.h>
#include "../inc/ST7735.h"
#include "Game.h"
#include "Sound.h"
#include "images/images.h"

extern uint32_t Random(uint32_t n);

LaserWave        waves[MAX_WAVES];
volatile uint32_t score = 0;

static int16_t prevPlayerX       = -1;
static int16_t prevPlayerY       = -1;
static int16_t prevWaveY[MAX_WAVES];
static uint8_t prevWaveGapX[MAX_WAVES];
static bool    prevWaveActive[MAX_WAVES];


void Waves_Init(void){
  for(int i = 0; i < MAX_WAVES; i++){
    waves[i].active   = false;
    waves[i].scored   = false;
    prevWaveActive[i] = false;
    prevWaveY[i]      = 0;
    prevWaveGapX[i]   = 0;
  }
}

void Wave_Spawn(int i){
  waves[i].y      = -LASER_H;
  waves[i].gap_x  = (uint8_t)(2 + Random(128 - GAP_W - 4));
  waves[i].active = true;
  waves[i].scored = false;
  GPIOA->DOUTTGL31_0 = (1<<0);  // toggle red LED on each wave spawn
  score++;                       // score increments here
}

void Wave_Erase(int i){
  if(!prevWaveActive[i]) return;
  int16_t py  = prevWaveY[i];
  uint8_t pgx = prevWaveGapX[i];
  if(py + LASER_H < 0 || py >= 160) return;
  if(pgx > 0)
    ST7735_FillRect(0,   py, pgx,       LASER_H, ST7735_BLACK);
  uint8_t rx = pgx + GAP_W;
  if(rx < 128)
    ST7735_FillRect(rx,  py, 128 - rx,  LASER_H, ST7735_BLACK);
}

void Wave_Draw(int i){
  if(!waves[i].active) return;
  int16_t y = waves[i].y;
  if(y + LASER_H < 0 || y >= 160) return;
  uint8_t gx = waves[i].gap_x;
  if(gx > 0)
    ST7735_FillRect(0,  y, gx,      LASER_H, ST7735_CYAN);
  uint8_t rx = gx + GAP_W;
  if(rx < 128)
    ST7735_FillRect(rx, y, 128-rx,  LASER_H, ST7735_CYAN);
  prevWaveY[i]      = y;
  prevWaveGapX[i]   = gx;
  prevWaveActive[i] = true;
}

void Waves_Update(void){
  for(int i = 0; i < MAX_WAVES; i++){
    if(!waves[i].active) continue;
    waves[i].y += LASER_SPEED;
    if(waves[i].y > 160){
      waves[i].active   = false;
      prevWaveActive[i] = false;
    }
  }
}

void Waves_SpawnNew(void){
  uint8_t target = 1 + (uint8_t)(score / 5);
  if(target > MAX_WAVES) target = MAX_WAVES;
  uint8_t active = 0;
  for(int i = 0; i < MAX_WAVES; i++) if(waves[i].active) active++;
  for(int i = 0; i < MAX_WAVES && active < target; i++){
    if(!waves[i].active){ Wave_Spawn(i); active++; }
  }
}

bool CheckCollision(void){
  for(int i = 0; i < MAX_WAVES; i++){
    if(!waves[i].active) continue;
    bool yOverlap = (playerY + PLAYER_H >= waves[i].y) &&
                    (playerY <= waves[i].y + LASER_H);
    if(!yOverlap) continue;
    bool inGap = (playerX >= waves[i].gap_x) &&
                 (playerX + PLAYER_W <= waves[i].gap_x + GAP_W);
    if(!inGap) return true;
  }
  return false;
}

void DrawPlayer(void){
  if(prevPlayerX >= 0)
    ST7735_FillRect(prevPlayerX, prevPlayerY, PLAYER_W, PLAYER_H, ST7735_BLACK);
  ST7735_DrawBitmap(playerX, playerY + PLAYER_H, spritecat, PLAYER_W, PLAYER_H);
  prevPlayerX = playerX;
  prevPlayerY = playerY;
}

void Game_Init(void){
  score = 0;  playerX = 54;  playerY = 70;
  prevPlayerX = -1;  prevPlayerY = -1;
  Waves_Init();
  ST7735_FillScreen(ST7735_BLACK);
  GPIOB->DOUTSET31_0  = (1<<27);  // green ON — game is running
  GPIOA->DOUTSET31_0  = (1<<0);   // red OFF  (negative logic: HIGH = off)
}

void Game_End(void){
  Sound_Killed();
  GPIOB->DOUTCLR31_0 = (1<<27);  // green OFF
  GPIOA->DOUTCLR31_0 = (1<<0);   // red ON  (negative logic: LOW = on)
}
