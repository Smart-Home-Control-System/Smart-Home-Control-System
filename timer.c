#include <p18f6722.h>
#include "timer.h"
#include "display.h"
#include "devices.h"
#include "servo.h"

/* Fosc = 4 MHz, instruction clock = 1 MHz.
 * Timer0: 1:8 prescaler, 125 counts = 1 ms, preload 0xFF83.
 * Timer1 is reserved for the servo pulse generator.
 */
#define TIMER0_HIGH 0xFF
#define TIMER0_LOW  0x83
#define UPDATE_MS   100
#define SHUTDOWN_UPDATES 300

static volatile unsigned char update_ms = 0;
static volatile unsigned char operating_updates = 0;
static volatile unsigned char operating_seconds = 0;
static volatile unsigned char timer_running = 0;
static volatile unsigned char shutdown_requested = 0;
static volatile unsigned char display_update_requested = 0;

void timer_isr(void);

#pragma code high_vector=0x08
void high_vector(void)
{
    _asm
    goto timer_isr
    _endasm
}
#pragma code

#pragma interrupt timer_isr
void timer_isr(void)
{
    if (PIE1bits.TMR1IE && PIR1bits.TMR1IF)
    {
        Servo_HandleInterrupt();
    }

    if (INTCONbits.TMR0IE && INTCONbits.TMR0IF)
    {
        INTCONbits.TMR0IF = 0;
        TMR0H = TIMER0_HIGH;
        TMR0L = TIMER0_LOW;
        Display_Tick();
        Devices_Tick();

        update_ms++;
        if (update_ms >= UPDATE_MS)
        {
            update_ms = 0;
            display_update_requested = 1;

            if (timer_running)
            {
                operating_updates++;
                if (operating_updates >= 10)
                {
                    operating_updates = 0;
                    operating_seconds++;
                    if (operating_seconds >= (SHUTDOWN_UPDATES / 10))
                    {
                        timer_running = 0;
                        shutdown_requested = 1;
                    }
                }
            }
        }
    }
}

void Timer_Init(void)
{
    INTCONbits.GIE = 0;
    RCONbits.IPEN = 0;
    T0CON = 0x02;              /* 16-bit, internal clock, prescaler 1:8 */
    TMR0H = TIMER0_HIGH;
    TMR0L = TIMER0_LOW;
    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;
    T0CONbits.TMR0ON = 1;
    Servo_Start();
    INTCONbits.PEIE = 1;         /* Timer1 peripheral interrupt */
    INTCONbits.GIE = 1;
}

void Timer_Start(void)
{
    unsigned char gie = INTCONbits.GIE;
    INTCONbits.GIE = 0;
    if (!timer_running)
    {
        operating_updates = 0;
        operating_seconds = 0;
        shutdown_requested = 0;
        /* Count the first full 100 ms interval from this start. */
        update_ms = 0;
        timer_running = 1;
    }
    INTCONbits.GIE = gie;
}

void Timer_Stop(void)
{
    unsigned char gie = INTCONbits.GIE;
    INTCONbits.GIE = 0;
    timer_running = 0;
    operating_updates = 0;
    operating_seconds = 0;
    shutdown_requested = 0;
    INTCONbits.GIE = gie;
}

unsigned char Timer_TakeShutdownRequest(void)
{
    unsigned char result;
    unsigned char gie = INTCONbits.GIE;
    INTCONbits.GIE = 0;
    result = shutdown_requested;
    shutdown_requested = 0;
    INTCONbits.GIE = gie;
    return result;
}

unsigned char Timer_TakeDisplayUpdate(void)
{
    unsigned char result;
    unsigned char gie = INTCONbits.GIE;
    INTCONbits.GIE = 0;
    result = display_update_requested;
    display_update_requested = 0;
    INTCONbits.GIE = gie;
    return result;
}
