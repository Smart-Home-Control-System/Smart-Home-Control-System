#include <p18f6722.h>
#include "keypad.h"

static const rom char key_map[4][3] =
{
    {'1', '2', '3'},
    {'4', '5', '6'},
    {'7', '8', '9'},
    {'*', '0', '#'}
};

static unsigned char key_down = 0;

/*
 * Software busy-wait (no timer, no delay library): ~17 us per unit plus
 * ~10 us call overhead at 4 MHz. Keypad_Delay(1) ~ 27 us, Keypad_Delay(1200)
 * ~ 20 ms.
 */
static void Keypad_Delay(unsigned int units)
{
    while (units > 0)
    {
        units--;
    }
}

void Keypad_Init(void)
{
    /*
     * RF0..RF2 = columns (inputs, need external 10k pull-ups to +5 V)
     * RF3..RF6 = rows    (outputs, idle high)
     * RF7      = input (unused)
     */
    LATF = 0x78;                /* rows latches high, columns low */
    TRISF = 0x87;               /* RF0..RF2 and RF7 inputs, RF3..RF6 outputs */

    key_down = 0;
}

static void Keypad_RowsHigh(void)
{
    LATFbits.LATF3 = 1;
    LATFbits.LATF4 = 1;
    LATFbits.LATF5 = 1;
    LATFbits.LATF6 = 1;
}

static char Keypad_ScanRaw(void)
{
    unsigned char row;
    unsigned char col;
    unsigned char columns;

    for (row = 0; row < 4; row++)
    {
        Keypad_RowsHigh();

        /* Drive only the selected row low */
        if (row == 0)
        {
            LATFbits.LATF3 = 0;
        }
        else if (row == 1)
        {
            LATFbits.LATF4 = 0;
        }
        else if (row == 2)
        {
            LATFbits.LATF5 = 0;
        }
        else
        {
            LATFbits.LATF6 = 0;
        }

        Keypad_Delay(1);        /* let the lines settle (~20 us) */

        /* Columns RF0..RF2 are bits 0..2 of PORTF; a pressed key pulls low */
        columns = (unsigned char)(PORTF & 0x07);

        for (col = 0; col < 3; col++)
        {
            if ((columns & (0x01 << col)) == 0)
            {
                Keypad_RowsHigh();
                return key_map[row][col];
            }
        }
    }

    Keypad_RowsHigh();
    return 0;
}

char Keypad_GetKey(void)
{
    char first;
    char second;

    first = Keypad_ScanRaw();

    if (first == 0)
    {
        key_down = 0;           /* key released */
        return 0;
    }

    if (key_down)
    {
        return 0;               /* same press already reported */
    }

    /* Debounce: confirm the key is still pressed after ~20 ms */
    Keypad_Delay(1200);
    second = Keypad_ScanRaw();

    if (second != first)
    {
        return 0;
    }

    key_down = 1;
    return first;
}
