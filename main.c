#include <p18f6722.h>
#include <delays.h>
#include "display.h"

#pragma config OSC = HS
#pragma config WDT = OFF
#pragma config LVP = OFF

void main(void)
{
    unsigned char d;

    Display_Init();
    Delay10KTCYx(50);

    Display_ShowPasswordMask(3);
    Delay10KTCYx(50);

    Display_ShowSecurity("Access Granted", "Welcome");
    Delay10KTCYx(50);

    Display_ShowAlarm();

    while (1)
    {
        for (d = 0; d <= 9; d++)
        {
            Display_SetSevenSegDigit(d);
            Delay10KTCYx(30);
        }
    }
}
