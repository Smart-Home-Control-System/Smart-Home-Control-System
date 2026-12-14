#include <p18f6722.h>
#include "servo.h"

#define SERVO_TRIS TRISCbits.TRISC2
#define SERVO_LAT  LATCbits.LATC2

void Servo_Init(void)
{
    SERVO_TRIS = 0;
    SERVO_LAT = 0;
}

void Servo_Lock(void)
{
    SERVO_LAT = 0;
}

void Servo_Unlock(void)
{
    SERVO_LAT = 1;
}
