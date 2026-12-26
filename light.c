#include <p18f6722.h>
#include "light.h"

/*
 * CCP4 PWM on RG3 using Timer4:
  * PR4 = 124, prescale 1:16 gives 500 Hz at 4 MHz
 *   duty range 0..500 (100 % = 500)
 */
#define PWM_COUNTS      500UL
#define LIGHT_THRESHOLD 70u

static unsigned char auto_mode = 1;
static unsigned char manual_percent = 0;
static unsigned char light_level = 0;

/*
 * Software busy-wait (no timer, no delay library): ~17 us per unit plus
 * ~10 us call overhead at 4 MHz.
 */
static void Light_Delay(unsigned int units)
{
    while (units > 0)
    {
        units--;
    }
}

static void Light_WritePWM(unsigned char percent)
{
    unsigned int duty;

    if (percent > 100u)
    {
        percent = 100u;
    }

    duty = (unsigned int)((PWM_COUNTS * (unsigned long)percent) / 100UL);

    /* 10-bit duty: CCPR4L = upper 8 bits, DC4B<1:0> = lower 2 bits */
    CCPR4L = (unsigned char)(duty >> 2);
    CCP4CON = (unsigned char)(0x0C | ((duty & 0x03u) << 4));
}

void Light_Init(void)
{
    TRISAbits.TRISA1 = 1;       /* AN1 input */

    ADCON1 = 0x0D;              /* AN0 + AN1 analog */
    ADCON2 = 0x91;              /* right justified, 4 TAD, Fosc/8 */

    /* CCP4 / RG3 output */
    LATGbits.LATG3 = 0;
    TRISGbits.TRISG3 = 0;

    /* Timer4 for PWM timebase */
        T3CON |= 0x48;             /* Select Timer4 for CCP4 */
    PR4 = 124;
    TMR4 = 0;
        T4CON = 0x06;               /* Timer4 on, prescale 1:16, 500 Hz */

    CCPR4L = 0;
    CCP4CON = 0x0C;             /* CCP4 PWM mode, duty LSBs = 00 */

    auto_mode = 1;
    manual_percent = 0;
    light_level = 0;
}

unsigned int Light_ReadADC(void)
{
    unsigned int result;

    ADCON0 = 0x05;              /* channel AN1 (CHS=0001), ADC on */
    Light_Delay(1);             /* acquisition time */

    ADCON0bits.GO_DONE = 1;
    while (ADCON0bits.GO_DONE)
    {
        /* wait for conversion */
    }

    result = ((unsigned int)(ADRESH & 0x03) << 8) | (unsigned int)ADRESL;
    return result;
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
    if (percent > 100u)
    {
        percent = 100u;
    }
    manual_percent = percent;
    auto_mode = 0;
}

void Light_Update(unsigned char emergency)
{
    unsigned char duty;

    if (emergency)
    {
        Light_WritePWM(0);
        light_level = (unsigned char)(((unsigned long)Light_ReadADC() * 100UL + 511UL) / 1023UL);
        return;
    }

    light_level = (unsigned char)(((unsigned long)Light_ReadADC() * 100UL + 511UL) / 1023UL);

    if (!auto_mode)
    {
        duty = manual_percent;
    }
    else if (light_level >= LIGHT_THRESHOLD)
    {
        duty = 0;
    }
    else
    {
        duty = (unsigned char)(((unsigned int)(LIGHT_THRESHOLD - light_level) * 100u) / LIGHT_THRESHOLD);
    }

    Light_WritePWM(duty);
}
