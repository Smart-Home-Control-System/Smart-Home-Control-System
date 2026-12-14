#include <p18f6722.h>
#include "light.h"

#pragma config OSC = HS
#pragma config WDT = OFF
#pragma config LVP = OFF

/* Standalone test only; do not add alongside the team's main.c. */
volatile unsigned char test_mode = 0; /* 0 auto, 1 manual */
volatile unsigned char test_brightness = 50;
volatile unsigned char test_emergency = 0;
volatile unsigned char measured_light = 0;

void main(void)
{
    ADCON1 = 0x0D; /* AN0 and AN1 analog, AVDD/AVSS reference */
    ADCON2 = 0xBA; /* right justified, 20 TAD, Fosc/32 */
    T3CON = 0x40;  /* CCP4 uses Timer4; CCP1/2 use Timer2 */
    T4CON = 0;
    PR4 = 124;
    TMR4 = 0;
    Light_Init();
    T4CON = 0x07; /* Timer4 enabled, 1:16 prescale: 1 kHz at 8 MHz */
    while (1) {
        if (test_mode) Light_SetManual(test_brightness);
        else Light_SetAuto();
        Light_Update(test_emergency);
        measured_light = Light_GetLevel();
    }
}
