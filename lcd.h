#ifndef LCD_H
#define LCD_H

void LCD_Init(void);
void LCD_Clear(void);
void LCD_SetCursor(unsigned char row, unsigned char column);
void LCD_Print(char *text);
void LCD_PrintChar(char value);

#endif