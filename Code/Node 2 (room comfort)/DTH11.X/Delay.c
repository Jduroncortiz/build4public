#include "xc.h"
#include "Delay.h"
#define _XTAL_FREQ 64000000  // 64 MHz internal clock

// Delay in microseconds
void delay_us(unsigned int us)
{
    while(us--)
    {
        // each iteration roughly takes 1 µs at 64 MHz
        __asm("NOP"); __asm("NOP"); __asm("NOP"); __asm("NOP");
        __asm("NOP"); __asm("NOP"); __asm("NOP"); __asm("NOP");
        // You can adjust number of NOPs to fine-tune timing
    }
}

// Delay in milliseconds
void delay_ms(unsigned int ms)
{
    while(ms--)
    {
        delay_us(1000);
    }
}
