/*
 * Switch.cpp
 *
 *  Created on: Nov 5, 2023
 *      Author:
 */
#include <ti/devices/msp/msp.h>
#include "../inc/LaunchPad.h"
// LaunchPad.h defines all the indices into the PINCM table
void Switch_Init(void){
  IOMUX->SECCFG.PINCM[PA27INDEX] = 0x00050081;
  IOMUX->SECCFG.PINCM[PA9INDEX]  = 0x00040081;  // DOWN
  IOMUX->SECCFG.PINCM[PA8INDEX]  = 0x00040081;  // UP
}

uint32_t Switch_In(void){
  uint32_t data = GPIOA->DIN31_0;
  return ((data>>8)&0x03) | (((data>>27)&0x01)<<2);
}