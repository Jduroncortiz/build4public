#ifndef DELAY_H
#define DELAY_H

#include <xc.h>

#define _XTAL_FREQ 64000000UL  // 64 MHz internal clock

void delay_us(unsigned int us);
void delay_ms(unsigned int ms);

#endif
