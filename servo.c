#include <p18f6722.h>
#include "servo.h"

#define SERVO_TRIS TRISAbits.TRISA4
#define SERVO_LAT LATAbits.LATA4

/* Timer1 runs at Fosc/4 with a 1:8 prescaler (8 us/count).
 * The frame is 20 ms. Calibrate the endpoints for the attached servo.
 */
#define FRAME_COUNTS 2500u
#define LOCK_COUNTS   125u
#define UNLOCK_COUNTS 250u

static volatile unsigned char unlocked = 0;
static unsigned char pulse_high = 0;
static unsigned int active_pulse_counts = LOCK_COUNTS;

static void Servo_LoadTimer(unsigned int counts)
{
    unsigned int preload = (unsigned int)(0u - counts);
    T1CONbits.TMR1ON = 0;
    TMR1H = (unsigned char)(preload >> 8);
    TMR1L = (unsigned char)preload;
    PIR1bits.TMR1IF = 0;
    T1CONbits.TMR1ON = 1;
}

void Servo_Init(void)
{
    SERVO_LAT = 0;
    SERVO_TRIS = 0;
    unlocked = 0;
    pulse_high = 0;
    active_pulse_counts = LOCK_COUNTS;
    T1CON = 0x30;              /* internal clock, 1:8, timer stopped */
    PIE1bits.TMR1IE = 0;
    PIR1bits.TMR1IF = 0;
}

void Servo_Start(void)
{
    active_pulse_counts = unlocked ? UNLOCK_COUNTS : LOCK_COUNTS;
    SERVO_LAT = 1;
    pulse_high = 1;
    Servo_LoadTimer(active_pulse_counts);
    PIE1bits.TMR1IE = 1;
}

/* Called from the shared interrupt vector. Latch the pulse width at
 * the start of each frame so a position change cannot alter its gap.
 */
void Servo_HandleInterrupt(void)
{
    if (pulse_high)
    {
        SERVO_LAT = 0;
        pulse_high = 0;
        Servo_LoadTimer(FRAME_COUNTS - active_pulse_counts);
    }
    else
    {
        active_pulse_counts = unlocked ? UNLOCK_COUNTS : LOCK_COUNTS;
        SERVO_LAT = 1;
        pulse_high = 1;
        Servo_LoadTimer(active_pulse_counts);
    }
}

void Servo_Lock(void)
{
    unlocked = 0;
}

void Servo_Unlock(void)
{
    unlocked = 1;
}
