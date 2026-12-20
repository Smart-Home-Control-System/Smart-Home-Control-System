#ifndef DISPLAY_H
#define DISPLAY_H

#include <p18f6722.h>

typedef enum
{
    DISPLAY_MODE_SECURITY = 0,
    DISPLAY_MODE_CLIMATE  = 1,
    DISPLAY_MODE_LIGHTING = 2,
    DISPLAY_MODE_DEVICES  = 3,
    DISPLAY_MODE_ALARM    = 4
} Display_Mode;

typedef enum
{
    SEVENSEG_COMMON_CATHODE = 0,
    SEVENSEG_COMMON_ANODE   = 1
} SevenSeg_Type;

typedef enum
{
    SEVENSEG_SEG_A = 0,
    SEVENSEG_SEG_B,
    SEVENSEG_SEG_C,
    SEVENSEG_SEG_D,
    SEVENSEG_SEG_E,
    SEVENSEG_SEG_F,
    SEVENSEG_SEG_G,
    SEVENSEG_SEG_DP,
    SEVENSEG_SEG_COUNT
} SevenSeg_Segment;

typedef struct
{
    volatile unsigned char *lat;
    volatile unsigned char *tris;
    unsigned char mask;
} Display_Pin;

typedef struct
{
    Display_Pin rs;
    Display_Pin en;
    Display_Pin d4;
    Display_Pin d5;
    Display_Pin d6;
    Display_Pin d7;
} LCD_Config;

typedef struct
{
    SevenSeg_Type type;
    unsigned char active_level;
    Display_Pin segment[SEVENSEG_SEG_COUNT];
} SevenSeg_Display;

/* Public Display Module APIs */
void Display_Init(void);
void Display_SetMode(Display_Mode mode);
Display_Mode Display_GetMode(void);

/* Security & Alarm Display Helpers (ROM string literals for MCC18) */
void Display_ShowSecurity(const rom char *line1, const rom char *line2);
void Display_ShowSecurityRam(const char *line1, const char *line2);
void Display_ShowPasswordMask(unsigned char count);
void Display_ShowAlarm(void);

/* Status & Telemetry Display Helpers */
void Display_ShowClimate(unsigned char temp_c, unsigned char setpoint_c);
void Display_ShowLighting(unsigned char light_pct);
void Display_ShowDevices(unsigned char fan_on, unsigned char heater_on, unsigned char lamp_on);
void Display_SetSevenSegDigit(unsigned char digit);
void Display_ClearSevenSeg(void);

/* Periodic Refresh Handler (called every 100ms from Timer module) */
void Display_Update(void);

#endif
