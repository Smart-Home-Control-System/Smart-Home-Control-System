#ifndef DISPLAY_H
#define DISPLAY_H

/*
 * display.h - 4-digit multiplexed 7-segment display (PORTD/PORTE)
 *
 * Schematic mapping:
 *   RD0..RD7 -> segments A,B,C,D,E,F,G,DP (through 330 ohm resistors)
 *   RE0..RE3 -> digit 1..4 drivers Q1..Q4 (NPN bases, active high)
 *
 * The LCD is handled by lcd.c (PORTC data + RB6/RB7 control).
 * Display_Tick() advances the multiplexing to the next digit; main code
 * only writes the value to show. Timer0 calls Display_Tick() every ~1 ms.
 */

typedef enum
{
    DISPLAY_MODE_SECURITY = 0,
    DISPLAY_MODE_CLIMATE  = 1,
    DISPLAY_MODE_LIGHTING = 2,
    DISPLAY_MODE_DEVICES  = 3,
    DISPLAY_MODE_ALARM    = 4
} Display_Mode;

/* Configure PORTD/PORTE and blank the display. Call before Timer_Init(). */
void Display_Init(void);

void Display_SetMode(Display_Mode mode);
Display_Mode Display_GetMode(void);

/* Show a 0..9999 value on the 4-digit display (leading zeros blanked). */
void Display_ShowValue(unsigned int value);

/* Blank all four digits. */
void Display_ClearSevenSeg(void);

/* Advance multiplexing to the next digit (call periodically if needed). */
void Display_Tick(void);

#endif
