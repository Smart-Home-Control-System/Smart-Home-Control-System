#include <p18f6722.h>
#include <delays.h>
#include "lcd.h"

#define LCD_RS LATDbits.LATD0
#define LCD_EN LATDbits.LATD1

#define LCD_D4 LATDbits.LATD4
#define LCD_D5 LATDbits.LATD5
#define LCD_D6 LATDbits.LATD6
#define LCD_D7 LATDbits.LATD7

static void LCD_SendNibble(unsigned char value)
{
    LCD_D4 = value & 1;
    LCD_D5 = (value >> 1) & 1;
    LCD_D6 = (value >> 2) & 1;
    LCD_D7 = (value >> 3) & 1;

    LCD_EN = 1;
    Delay1KTCYx(1);
    LCD_EN = 0;
    Delay1KTCYx(1);
}

static void LCD_SendByte(unsigned char value, unsigned char data)
{
    LCD_RS = data;

    LCD_SendNibble(value >> 4);
    LCD_SendNibble(value & 0x0F);

    Delay1KTCYx(2);
}

static void LCD_Command(unsigned char command)
{
    LCD_SendByte(command, 0);
}

void LCD_Init(void)
{
    TRISD = 0x00;
    LATD = 0x00;

    Delay10KTCYx(2);

    LCD_RS = 0;
    LCD_EN = 0;

    LCD_SendNibble(0x03);
    Delay10KTCYx(1);

    LCD_SendNibble(0x03);
    Delay10KTCYx(1);

    LCD_SendNibble(0x03);
    Delay10KTCYx(1);

    LCD_SendNibble(0x02);
    Delay10KTCYx(1);

    LCD_Command(0x28);
    LCD_Command(0x0C);
    LCD_Command(0x06);
    LCD_Command(0x01);

    Delay10KTCYx(2);
}

void LCD_Clear(void)
{
    LCD_Command(0x01);
    Delay10KTCYx(2);
}

void LCD_SetCursor(unsigned char row, unsigned char column)
{
    unsigned char address;

    if (row == 1)
    {
        address = 0x80 + (column - 1);
    }
    else
    {
        address = 0xC0 + (column - 1);
    }

    LCD_Command(address);
}

void LCD_PrintChar(char value)
{
    LCD_SendByte((unsigned char)value, 1);
}

void LCD_Print(char *text)
{
    while (*text != '\0')
    {
        LCD_PrintChar(*text);
        text++;
    }
}