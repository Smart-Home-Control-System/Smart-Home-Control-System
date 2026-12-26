#include <p18f6722.h>
#include "temperature.h"
#include "devices.h"

/*
 * Software busy-wait (no timer, no delay library): ~17 us per unit plus
 * ~10 us call overhead at 4 MHz.
 */
static void Temperature_Delay(unsigned int units)
{
    while (units > 0)
    {
        units--;
    }
}

/*
 * ADC setup for PIC18F6722 at 4 MHz:
 *   ADCON1 = 0x0D -> PCFG = 1101: AN0 and AN1 analog, others digital,
 *                    Vref+ = VDD, Vref- = VSS
 *   ADCON2 = 0x91 -> right justified, 4 TAD acquisition, Fosc/8 (2 us/TAD)
 */
void Temperature_Init(void)
{
    TRISAbits.TRISA0 = 1;       /* RA0/AN0 input */

    ADCON1 = 0x0D;
    ADCON2 = 0x91;
    ADCON0 = 0x01;              /* AN0 selected, ADC enabled */
    Temperature_Delay(3);
}

unsigned int Temperature_ReadRaw(void)
{
    unsigned int result;

    ADCON0 = 0x01;              /* select AN0, ADC on */
    Temperature_Delay(1);       /* acquisition time */

    ADCON0bits.GO_DONE = 1;
    while (ADCON0bits.GO_DONE)
    {
        /* wait for conversion */
    }

    result = ((unsigned int)(ADRESH & 0x03) << 8) | (unsigned int)ADRESL;
    return result;
}

unsigned char Temperature_ReadInt(void)
{
    unsigned int raw;
    unsigned long temp;

    raw = Temperature_ReadRaw();

    /* LM35: 10 mV/C -> temp_C = raw * 500 / 1023 */
    temp = ((unsigned long)raw * 500UL) / 1023UL;

    if (temp > 150UL)
    {
        temp = 150UL;
    }

    return (unsigned char)temp;
}

void Temperature_SetFanPercent(unsigned char percent)
{
    Devices_SetFanPercent(percent);
}
