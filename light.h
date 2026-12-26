#ifndef LIGHT_H
#define LIGHT_H

/*
 * light.h - LDR lighting sensor and LED PWM
 *
 * Schematic mapping:
 *   RA1/AN1 -> LDR divider
 *   RG3/CCP4 -> LED D1 (through R3) via Timer4 + CCP4 PWM
 */

void Light_Init(void);
unsigned int Light_ReadADC(void);       /* raw AN1 value 0..1023 */
unsigned char Light_GetLevel(void);     /* brightness 0..100 % */
void Light_SetAuto(void);
void Light_SetManual(unsigned char percent);
void Light_Update(unsigned char emergency);

#endif
