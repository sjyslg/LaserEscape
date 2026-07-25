// Sound.cpp
// Runs on MSPM0G3507
// Audio output via 5-bit R-2R DAC (DAC5) on PB0-PB4
// SysTick fires at ~11kHz and outputs one sample per tick
// Selina Song and Aayush Shah

#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "Sound.h"
#include "sounds/sounds.h"
#include "../inc/DAC.h"

static const uint8_t *SoundPt;
static uint32_t       SoundCount;

static const uint8_t *BgPt  = 0;   // background music array
static uint32_t       BgLen = 0;   // background music length
static bool           BgOn  = false;

// 80MHz / 11025 = 7256 counts per SysTick tick → ~11kHz sample rate
#define SYSTICK_PERIOD 7256

// Arm SysTick at given period. Priority in SCB->SHP[1] bits [31:30] on Cortex-M0+.
void SysTick_IntArm(uint32_t period, uint32_t priority){
  SysTick->CTRL = 0;
  SysTick->LOAD = period - 1;
  SysTick->VAL  = 0;
  SCB->SHP[1]   = (SCB->SHP[1] & 0x3FFFFFFF) | ((priority & 0x03) << 30);
  SysTick->CTRL = 0x07;       // enable, TICKINT on, processor clock
}

// Initialize DAC5 and SysTick at 11kHz — silent until Sound_Start is called.
void Sound_Init(void){
  SoundPt    = 0;
  SoundCount = 0;
  DAC_Init();
  SysTick_IntArm(SYSTICK_PERIOD, 2);
  SysTick->CTRL &= ~0x02;     // TICKINT off — no sound yet
}

// Called at ~11kHz. Outputs one DAC sample per tick; self-disables when done.
extern "C" void SysTick_Handler(void){
  if(SoundCount > 0){
    DAC_Out(((uint32_t)(*SoundPt)) << 4);
    SoundPt++;
    SoundCount--;
  } else if(BgOn && BgPt){
    SoundPt    = BgPt;
    SoundCount = BgLen;
  } else {
    DAC_Out(0);
    SysTick->CTRL &= ~0x02;
  }
}
// Begin playing a sound. Interrupts the current sound if one is playing.
void Sound_Start(const uint8_t *pt, uint32_t count){
  SoundPt    = pt;
  SoundCount = count;
  SysTick->CTRL |= 0x02;     // re-enable TICKINT
}

// Short high beep — played on every FSM screen transition
void Sound_Shoot(void){
  Sound_Start(beep_sound, BEEP_LEN);
}

// Descending tone — played when the player is hit by a laser
void Sound_Killed(void){
  BgOn = false;              // pause background
  Sound_Start(death_sound, DEATH_LEN);
}


void Sound_BgStart(const uint8_t *pt, uint32_t count){
  BgPt  = pt;
  BgLen = count;
  BgOn  = true;
  Sound_Start(pt, count);  // kick it off immediately
}

void Sound_BgStop(void){
  BgOn = false;
}
// Unused stubs — kept so Sound.h compiles without changes
void Sound_Explosion(void)    {}
void Sound_Fastinvader1(void) { Sound_Start(beep_sound, BEEP_LEN); }
void Sound_Fastinvader2(void) {}
void Sound_Fastinvader3(void) {}
void Sound_Fastinvader4(void) {}
void Sound_Highpitch(void)    {}

void Sound_BgPlay(void){
  Sound_BgStart(fastinvader1, sizeof(fastinvader1));
}
