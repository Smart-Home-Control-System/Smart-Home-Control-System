#include <p18f6722.h>
#include "light.h"

/* Shared setup is in test_main.c; coordinate with team at integration.
 * AN1: LDR to +5V, 10k to GND. CCP4: active-high LED.
 * Timer4 PR4=124 gives 500 duty counts per period. */
#define PWM_COUNTS 500UL
#define LIGHT_THRESHOLD 70u
static unsigned char auto_mode = 1;
static unsigned char manual_percent = 0;
static unsigned char light_level = 0;

static void Light_WritePWM(unsigned char percent)
{
    unsigned int duty;
    if (percent > 100u) percent = 100u;
    duty = (unsigned int)((PWM_COUNTS * percent) / 100UL);
    CCPR4L = (unsigned char)(duty >> 2);
    CCP4CON = (unsigned char)(0x0C | ((duty & 3u) << 4));
}

void Light_Init(void)
{
    TRISAbits.TRISA1 = 1;
    TRISGbits.TRISG3 = 1;
    LATGbits.LATG3 = 0;
    CCPR4L = 0;
    CCP4CON = 0x0C;
    TRISGbits.TRISG3 = 0;
    auto_mode = 1;
    manual_percent = 0;
    light_level = 0;
}

unsigned int Light_ReadADC(void)
{
    /* Channel AN1, ADC on. Acquisition time set by ADCON2. */
    ADCON0 = 0x05;
    ADCON0 |= 0x02;
    while (ADCON0 & 0x02);
    return ((unsigned int)ADRESH << 8) | ADRESL;
}

unsigned char Light_GetLevel(void)
{
    return light_level;
}

void Light_SetAuto(void)
{
    auto_mode = 1;
}

void Light_SetManual(unsigned char percent)
{
    manual_percent = percent > 100u ? 100u : percent;
    auto_mode = 0;
}

void Light_Update(unsigned char emergency)
{
    unsigned char duty;
    if (emergency) Light_WritePWM(0);
    light_level = (unsigned char)(((unsigned long)Light_ReadADC() * 100UL + 511UL) / 1023UL);
    if (emergency) return;
    if (!auto_mode) duty = manual_percent;
    else if (light_level >= LIGHT_THRESHOLD) duty = 0;
    else duty = (unsigned char)(((unsigned int)(LIGHT_THRESHOLD - light_level) * 100u) / LIGHT_THRESHOLD);
    Light_WritePWM(duty);
}
