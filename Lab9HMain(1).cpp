// Lab9HMain.cpp
// Runs on MSPM0G3507
// Laser Escape - ECE319H Lab 9
// Selina Song and Aayush Shah

#include <stdio.h>
#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "../inc/ST7735.h"
#include "../inc/Clock.h"
#include "../inc/LaunchPad.h"
#include "../inc/TExaS.h"
#include "../inc/Timer.h"
#include "../inc/SlidePot.h"
#include "SmallFont.h"
#include "LED.h"
#include "Switch.h"
#include "Sound.h"
#include "Game.h"
#include "images/images.h"

extern "C" void __disable_irq(void);
extern "C" void __enable_irq(void);
extern "C" void TIMG12_IRQHandler(void);
extern "C" void TIMG0_IRQHandler(void);
extern volatile uint32_t score;

void PLL_Init(void){ Clock_Init80MHz(0); }

uint32_t M = 1;
uint32_t Random32(void){ M = 1664525*M + 1013904223; return M; }
uint32_t Random(uint32_t n){ return (Random32() >> 16) % n; }

SlidePot Sensor(1894, 91);

#define SW_UP   0x01
#define SW_DOWN 0x02
#define SW_SEL  0x04

volatile bool     gameFlag   = false;
volatile bool     deadFlag   = false;
volatile bool     laserTick  = false;
volatile uint8_t  inputEvent = 0;
#define EV_UP   0x01
#define EV_DOWN 0x02
#define EV_SEL  0x04

volatile int16_t  playerX = 54;
volatile int16_t  playerY = 70;
volatile uint32_t lastButtons = 0;

typedef enum { English, Spanish } Language_t;
Language_t myLanguage = English;

typedef enum {
  PH_PRESS_START, PH_SELECT_LANG,
  PH_ENGLISH, PH_SPANISH,
  PH_START, PH_BACK,
  PH_PLAY_AGAIN, PH_HOME,
  PH_SCORE, PH_GAME_OVER,
  PH_COUNT
} phrase_t;

const char* Phrases[PH_COUNT][2] = {
  {"Press to Start",  "Presiona Iniciar"},
  {"Select Language", "Selecciona Idioma"},
  {"English",         "Ingl\xA2s"},
  {"Spanish",         "Espa\xA4ol"},
  {"Start",           "Iniciar"},
  {"Back",            "Regresar"},
  {"Play Again",      "Jugar de nuevo"},
  {"Home",            "Inicio"},
  {"Score: ",         "Puntaje: "},
  {"GAME OVER",       "JUEGO TERMINADO"},
};

void OutPhrase(phrase_t p){
  ST7735_OutString((char*)Phrases[p][myLanguage]);
}

typedef enum {
  FSM_START,
  FSM_LANG_EN,
  FSM_LANG_ES,
  FSM_CONFIRM_START,
  FSM_CONFIRM_BACK,
  FSM_DEAD_AGAIN,
  FSM_DEAD_HOME
} FSMState_t;

uint8_t TExaS_LaunchPadLogicPB27PB26(void){
  return (0x80 | ((GPIOB->DOUT31_0 >> 26) & 0x03));
}

extern "C" void TIMG12_IRQHandler(void){
  if((TIMG12->CPU_INT.IIDX) == 1){
    GPIOB->DOUTTGL31_0 = GREEN;
    GPIOB->DOUTTGL31_0 = GREEN;
    uint32_t now = Switch_In();
    if(!gameFlag){
      if(!(lastButtons & SW_UP)   && (now & SW_UP))   inputEvent |= EV_UP;
      if(!(lastButtons & SW_DOWN) && (now & SW_DOWN))  inputEvent |= EV_DOWN;
      if(!(lastButtons & SW_SEL)  && (now & SW_SEL))   inputEvent |= EV_SEL;
    } else {
      uint32_t adc = Sensor.In();
      playerX = (int16_t)((adc * (128 - PLAYER_W)) / 4096);
      if(now & SW_UP)   playerY -= PLAYER_VSPD;
      if(now & SW_DOWN) playerY += PLAYER_VSPD;
      if(playerY < 0)               playerY = 0;
      if(playerY > 160 - PLAYER_H)  playerY = 160 - PLAYER_H;
    }
    lastButtons = now;
    GPIOB->DOUTTGL31_0 = GREEN;
  }
}

extern "C" void TIMG0_IRQHandler(void){
  if((TIMG0->CPU_INT.IIDX) == 1){
    if(gameFlag) laserTick = true;
  }
}

void Timer_Init30Hz(void){ TimerG12_IntArm(2666667, 2); }
void Timer_Init2Hz(void){  TimerG0_IntArm(50000, 400, 3); }

void DrawScreen_Start(void){
  ST7735_FillScreen(ST7735_BLACK);
  ST7735_DrawBitmap(0, 159, NOTITLESTART, 128, 160);
  for(int row = 0; row < 56; row++)
    for(int col = 0; col < 100; col++){
      uint16_t px = ENGTITLE[(55 - row) * 100 + col];
      if(px) ST7735_DrawPixel(14 + col, 4 + row, px);
    }
  ST7735_SetCursor(2, 14);
  OutPhrase(PH_PRESS_START);
}

void DrawScreen_Lang(bool esHighlighted){
  ST7735_FillScreen(ST7735_BLACK);
  ST7735_SetCursor(1, 4);  OutPhrase(PH_SELECT_LANG);
  ST7735_SetCursor(1, 7);
  ST7735_OutChar(esHighlighted ? ' ' : '>'); ST7735_OutChar(' '); OutPhrase(PH_ENGLISH);
  ST7735_SetCursor(1, 9);
  ST7735_OutChar(esHighlighted ? '>' : ' '); ST7735_OutChar(' '); OutPhrase(PH_SPANISH);
}

void DrawScreen_Confirm(bool backHighlighted){
  ST7735_FillScreen(ST7735_BLACK);
  ST7735_SetCursor(3, 7);
  ST7735_OutChar(backHighlighted ? ' ' : '>'); ST7735_OutChar(' '); OutPhrase(PH_START);
  ST7735_SetCursor(3, 9);
  ST7735_OutChar(backHighlighted ? '>' : ' '); ST7735_OutChar(' '); OutPhrase(PH_BACK);
}

void DrawScreen_Dead(bool homeHighlighted){
  ST7735_FillScreen(ST7735_BLACK);
  ST7735_SetCursor(2, 3);  OutPhrase(PH_GAME_OVER);
  ST7735_SetCursor(1, 5);  OutPhrase(PH_SCORE); ST7735_OutUDec(score);
  ST7735_SetCursor(1, 9);
  ST7735_OutChar(homeHighlighted ? ' ' : '>'); ST7735_OutChar(' '); OutPhrase(PH_PLAY_AGAIN);
  ST7735_SetCursor(1, 11);
  ST7735_OutChar(homeHighlighted ? '>' : ' '); ST7735_OutChar(' '); OutPhrase(PH_HOME);
}

int main(void){
  __disable_irq();
  PLL_Init();
  LaunchPad_Init();
  ST7735_InitPrintf(INITR_BLACKTAB);
  ST7735_FillScreen(ST7735_BLACK);
  Sensor.Init();
  Switch_Init();
  lastButtons = Switch_In();  // read initial pin state — prevents false edge on boot if PA27 floats high
  LED_Init();
  Sound_Init();
  Timer_Init30Hz();
  Timer_Init2Hz();
  TExaS_Init(0, 0, &TExaS_LaunchPadLogicPB27PB26);
  __enable_irq();

  FSMState_t state     = FSM_START;
  FSMState_t lastState = (FSMState_t)(-1);

  while(1){

    // FSM LOOP
    while(!gameFlag){

      if(state != lastState){
        Sound_Fastinvader1();
        switch(state){
          case FSM_START:         DrawScreen_Start();        break;
          case FSM_LANG_EN:       DrawScreen_Lang(false);    break;
          case FSM_LANG_ES:       DrawScreen_Lang(true);     break;
          case FSM_CONFIRM_START: DrawScreen_Confirm(false); break;
          case FSM_CONFIRM_BACK:  DrawScreen_Confirm(true);  break;
          case FSM_DEAD_AGAIN:    DrawScreen_Dead(false);    break;
          case FSM_DEAD_HOME:     DrawScreen_Dead(true);     break;
        }
        lastState = state;
      }

      __disable_irq();
      uint8_t ev = inputEvent;
      inputEvent = 0;
      __enable_irq();

      if(!ev) continue;

      switch(state){
        case FSM_START:
          state = FSM_LANG_EN;
          break;
        case FSM_LANG_EN:
          if(ev & EV_DOWN) state = FSM_LANG_ES;
          if(ev & EV_SEL){ myLanguage = English; state = FSM_CONFIRM_START; }
          break;
        case FSM_LANG_ES:
          if(ev & EV_UP)   state = FSM_LANG_EN;
          if(ev & EV_SEL){ myLanguage = Spanish; state = FSM_CONFIRM_START; }
          break;
        case FSM_CONFIRM_START:
          if(ev & EV_DOWN) state = FSM_CONFIRM_BACK;
          if(ev & EV_SEL){ Game_Init(); Sound_BgPlay(); gameFlag = true; }
          break;
        case FSM_CONFIRM_BACK:
          if(ev & EV_UP)   state = FSM_CONFIRM_START;
          if(ev & EV_SEL)  state = FSM_LANG_EN;
          break;
        case FSM_DEAD_AGAIN:
          if(ev & EV_DOWN) state = FSM_DEAD_HOME;
          if(ev & EV_SEL){
            GPIOA->DOUTSET31_0 = (1<<0);  // red OFF
            deadFlag = false; Game_Init(); Sound_BgPlay(); gameFlag = true;
          }
          break;
        case FSM_DEAD_HOME:
          if(ev & EV_UP) state = FSM_DEAD_AGAIN;
          if(ev & EV_SEL){
            GPIOA->DOUTSET31_0 = (1<<0);  // red OFF
            deadFlag = false; state = FSM_CONFIRM_START;
          }
          break;
      }
    } // end FSM while

    lastState = (FSMState_t)(-1);
    state     = FSM_DEAD_AGAIN;

    // GAME LOOP
    while(gameFlag){
      DrawPlayer();

      ST7735_SetCursor(0, 19);
      ST7735_OutString((char*)"   ");

      if(laserTick){
        __disable_irq(); laserTick = false; __enable_irq();
        for(int i = 0; i < MAX_WAVES; i++) Wave_Erase(i);
        Waves_Update();
        Waves_SpawnNew();
        for(int i = 0; i < MAX_WAVES; i++) Wave_Draw(i);
      }

      if(CheckCollision()){
        Game_End();
        Sound_BgStop();
        gameFlag = false;
        deadFlag = true;
        DrawScreen_Dead(false);
      }
    } // end game while

  } // end while(1)
} // end main