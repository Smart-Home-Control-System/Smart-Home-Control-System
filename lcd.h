#ifndef LCD_H
#define LCD_H

/*
 * lcd.h - HD44780-compatible 16x2 LCD, 8-bit interface
 *
 * Schematic mapping:
 *   RS -> RB6
 *   EN -> RB7
 *   D0..D7 -> RC0..RC7
 *   RW is not driven by the MCU (write-only driver; tie RW to GND on hardware)
 */

void LCD_Init(void);
void LCD_Clear(void);
void LCD_SetCursor(unsigned char row, unsigned char column);
void LCD_PrintChar(char value);

/* Print a string stored in program memory (string literals). */
void LCD_Print(const rom char *text);

/* Print a string stored in RAM (char buffer). */
void LCD_PrintRam(const char *text);

#endif
