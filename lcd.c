#include <p18f6722.h>
#include "lcd.h"

/* Control lines: RS = RB6, EN = RB7. Data bus: RC0..RC7. */
#define LCD_RS LATBbits.LATB6
#define LCD_EN LATBbits.LATB7

/*
 * Software busy-wait (no timer, no delay library).
 * At 4 MHz one instruction cycle is 1 us. With C18's code generation this
 * loop takes about 17 cycles per unit, so LCD_Delay(1) is ~27 us including
 * the call overhead.
 */
static void LCD_Delay(unsigned int units)
{
    while (units > 0)
    {
        units--;
    }
}

static void LCD_WriteByte(unsigned char value, unsigned char is_data)
{
    LCD_RS = (is_data != 0) ? 1 : 0;
    LATC = value;               /* D0..D7 on RC0..RC7 */

    LCD_EN = 1;
    LCD_Delay(12);              /* EN pulse ~200 us at 4 MHz */
    LCD_EN = 0;
    LCD_Delay(30);              /* command execution time (~500 us) */
}

static void LCD_Command(unsigned char command)
{
    LCD_WriteByte(command, 0);
}

void LCD_Init(void)
{
    TRISC = 0x00;               /* RC0..RC7 as outputs */
    LATC = 0x00;

    TRISBbits.TRISB6 = 0;       /* RS output */
    TRISBbits.TRISB7 = 0;       /* EN output */
    LATBbits.LATB6 = 0;
    LATBbits.LATB7 = 0;

    LCD_Delay(1200);            /* 20 ms power-on delay */

    /* 8-bit interface, 2 lines, 5x8 font */
    LCD_Command(0x38);
    LCD_Delay(30);
    LCD_Command(0x38);
    LCD_Delay(30);

    LCD_Command(0x0C);          /* display on, cursor off, blink off */
    LCD_Command(0x06);          /* increment cursor, no shift */
    LCD_Command(0x01);          /* clear display */
    LCD_Delay(1200);
}

void LCD_Clear(void)
{
    LCD_Command(0x01);
    LCD_Delay(1200);
}

void LCD_SetCursor(unsigned char row, unsigned char column)
{
    unsigned char address;

    if (column < 1)
    {
        column = 1;
    }
    if (column > 16)
    {
        column = 16;
    }

    if (row == 1)
    {
        address = (unsigned char)(0x80 + (column - 1));
    }
    else
    {
        address = (unsigned char)(0xC0 + (column - 1));
    }

    LCD_Command(address);
}

void LCD_PrintChar(char value)
{
    LCD_WriteByte((unsigned char)value, 1);
}

void LCD_Print(const rom char *text)
{
    if (text == 0)
    {
        return;
    }

    while (*text != '\0')
    {
        LCD_PrintChar(*text);
        text++;
    }
}

void LCD_PrintRam(const char *text)
{
    if (text == 0)
    {
        return;
    }

    while (*text != '\0')
    {
        LCD_PrintChar(*text);
        text++;
    }
}
