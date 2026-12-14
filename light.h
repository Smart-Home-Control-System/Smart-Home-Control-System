#ifndef LIGHT_H
#define LIGHT_H

void Light_Init(void);
unsigned int Light_ReadADC(void);
unsigned char Light_GetLevel(void);
void Light_SetAuto(void);
void Light_SetManual(unsigned char percent);
void Light_Update(unsigned char emergency);

#endif
