#include <p18f6722.h>

#include "security.h"
#include "keypad.h"
#include "lcd.h"

#pragma config OSC = HS
#pragma config WDT = OFF
#pragma config LVP = OFF

void main(void)
{
    char key;

    Keypad_Init();
    LCD_Init();
    Security_Init();

    while (1)
    {
        key = Keypad_GetKey();

        if (key != 0)
        {
            Security_ProcessKey(key);
        }

        Security_Task();
    }
}