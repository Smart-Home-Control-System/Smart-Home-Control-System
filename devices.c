#include <p18f6722.h>
#include "devices.h"

/* RG0 drives the fan PWM transistor. RA5 holds the relay on. */
#define FAN_TRIS   TRISGbits.TRISG0
#define FAN_LAT    LATGbits.LATG0
#define RELAY_TRIS TRISAbits.TRISA5
#define RELAY_LAT  LATAbits.LATA5
#define FAN_PERIOD_TICKS 20u

static volatile unsigned char fan_on_ticks = 0;
static unsigned char fan_phase = 0;

void Devices_Init(void)
{
    FAN_LAT = 0;
    RELAY_LAT = 0;
    FAN_TRIS = 0;
    RELAY_TRIS = 0;
    fan_on_ticks = 0;
    fan_phase = 0;
}

void Devices_SetFanPercent(unsigned char percent)
{
    if (percent > 100u) percent = 100u;
    fan_on_ticks = (unsigned char)(percent / 5u);
    if (fan_on_ticks == 0)
    {
        FAN_LAT = 0;
        RELAY_LAT = 0;
    }
    else
    {
        RELAY_LAT = 1;
    }
}

void Devices_SetFan(unsigned char on)
{
    Devices_SetFanPercent(on ? 100u : 0u);
}

unsigned char Devices_GetFan(void)
{
    return (unsigned char)(fan_on_ticks != 0);
}

/* Called every millisecond by the Timer0 interrupt. */
void Devices_Tick(void)
{
    FAN_LAT = (fan_phase < fan_on_ticks) ? 1 : 0;
    fan_phase++;
    if (fan_phase >= FAN_PERIOD_TICKS) fan_phase = 0;
}
