#include <p18f6722.h>
#include <delays.h>
#include "keypad.h"

static const char key_map[4][4] =
{
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

void Keypad_Init(void)
{
    /*
     * RB0-RB3: rows as outputs
     * RB4-RB7: columns as inputs
     */

    TRISB = 0xF0;
    LATB = 0x0F;

    /* Enable PORTB internal pull-ups */
    INTCON2bits.RBPU = 0;
}

char Keypad_GetKey(void)
{
    unsigned char row;
    unsigned char column;
    unsigned char value;

    for (row = 0; row < 4; row++)
    {
        /*
         * All rows high, current row low
         */
        LATB = 0x0F;
        LATB &= ~(1 << row);

        Delay1KTCYx(1);

        /*
         * Read only keypad columns
         */
        value = PORTB & 0xF0;

        if (value != 0xF0)
        {
            for (column = 0; column < 4; column++)
            {
                if ((value & (1 << (column + 4))) == 0)
                {
                    /*
                     * Debounce delay
                     */
                    Delay10KTCYx(1);

                    /*
                     * Do not wait forever.
                     * Return the key immediately.
                     */
                    return key_map[row][column];
                }
            }
        }
    }

    return 0;
}