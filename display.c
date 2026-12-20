#include <delays.h>
#include "display.h"

/*
 * Temporary 7-Segment port assignment until Member 8 confirms final pins.
 * Keep away from PORTB (Keypad), RD0/RD1/RD4-RD7 (LCD), and RC0-RC2 (Security).
 */
#define SEG_PORT_LAT   LATE
#define SEG_PORT_TRIS  TRISE
#define SEG_TYPE_CFG   SEVENSEG_COMMON_CATHODE

static const rom unsigned char digit_font[10] =
{
    0x3F, /* 0 */
    0x06, /* 1 */
    0x5B, /* 2 */
    0x4F, /* 3 */
    0x66, /* 4 */
    0x6D, /* 5 */
    0x7D, /* 6 */
    0x07, /* 7 */
    0x7F, /* 8 */
    0x6F  /* 9 */
};

static LCD_Config lcd_cfg;
static SevenSeg_Display seg_disp;

static Display_Mode current_mode = DISPLAY_MODE_SECURITY;
static unsigned char alarm_locked = 0;

/* Cached values for periodic 100ms refresh */
static char cached_line1[17] = "Enter Password";
static char cached_line2[17] = "";
static unsigned char cached_temp = 0;
static unsigned char cached_setpoint = 0;
static unsigned char cached_light = 0;
static unsigned char cached_fan = 0;
static unsigned char cached_heater = 0;
static unsigned char cached_lamp = 0;

static void Display_ConfigurePins(void)
{
    lcd_cfg.rs.lat  = &LATD;  lcd_cfg.rs.tris  = &TRISD;  lcd_cfg.rs.mask  = 0x01;
    lcd_cfg.en.lat  = &LATD;  lcd_cfg.en.tris  = &TRISD;  lcd_cfg.en.mask  = 0x02;
    lcd_cfg.d4.lat  = &LATD;  lcd_cfg.d4.tris  = &TRISD;  lcd_cfg.d4.mask  = 0x10;
    lcd_cfg.d5.lat  = &LATD;  lcd_cfg.d5.tris  = &TRISD;  lcd_cfg.d5.mask  = 0x20;
    lcd_cfg.d6.lat  = &LATD;  lcd_cfg.d6.tris  = &TRISD;  lcd_cfg.d6.mask  = 0x40;
    lcd_cfg.d7.lat  = &LATD;  lcd_cfg.d7.tris  = &TRISD;  lcd_cfg.d7.mask  = 0x80;

    seg_disp.type = SEG_TYPE_CFG;
    seg_disp.active_level = (SEG_TYPE_CFG == SEVENSEG_COMMON_ANODE) ? 0 : 1;

    seg_disp.segment[SEVENSEG_SEG_A].lat  = &SEG_PORT_LAT; seg_disp.segment[SEVENSEG_SEG_A].tris  = &SEG_PORT_TRIS; seg_disp.segment[SEVENSEG_SEG_A].mask  = 0x01;
    seg_disp.segment[SEVENSEG_SEG_B].lat  = &SEG_PORT_LAT; seg_disp.segment[SEVENSEG_SEG_B].tris  = &SEG_PORT_TRIS; seg_disp.segment[SEVENSEG_SEG_B].mask  = 0x02;
    seg_disp.segment[SEVENSEG_SEG_C].lat  = &SEG_PORT_LAT; seg_disp.segment[SEVENSEG_SEG_C].tris  = &SEG_PORT_TRIS; seg_disp.segment[SEVENSEG_SEG_C].mask  = 0x04;
    seg_disp.segment[SEVENSEG_SEG_D].lat  = &SEG_PORT_LAT; seg_disp.segment[SEVENSEG_SEG_D].tris  = &SEG_PORT_TRIS; seg_disp.segment[SEVENSEG_SEG_D].mask  = 0x08;
    seg_disp.segment[SEVENSEG_SEG_E].lat  = &SEG_PORT_LAT; seg_disp.segment[SEVENSEG_SEG_E].tris  = &SEG_PORT_TRIS; seg_disp.segment[SEVENSEG_SEG_E].mask  = 0x10;
    seg_disp.segment[SEVENSEG_SEG_F].lat  = &SEG_PORT_LAT; seg_disp.segment[SEVENSEG_SEG_F].tris  = &SEG_PORT_TRIS; seg_disp.segment[SEVENSEG_SEG_F].mask  = 0x20;
    seg_disp.segment[SEVENSEG_SEG_G].lat  = &SEG_PORT_LAT; seg_disp.segment[SEVENSEG_SEG_G].tris  = &SEG_PORT_TRIS; seg_disp.segment[SEVENSEG_SEG_G].mask  = 0x40;
    seg_disp.segment[SEVENSEG_SEG_DP].lat = &SEG_PORT_LAT; seg_disp.segment[SEVENSEG_SEG_DP].tris = &SEG_PORT_TRIS; seg_disp.segment[SEVENSEG_SEG_DP].mask = 0x80;
}

static void Display_WritePin(const Display_Pin *pin, unsigned char level)
{
    if (pin == 0 || pin->lat == 0 || pin->tris == 0 || pin->mask == 0)
    {
        return;
    }

    if (level)
    {
        *(pin->lat) |= pin->mask;
    }
    else
    {
        *(pin->lat) &= (unsigned char)(~pin->mask);
    }

    *(pin->tris) &= (unsigned char)(~pin->mask);
}

static void LCD_PulseEnable(void)
{
    Display_WritePin(&lcd_cfg.en, 1);
    Delay1KTCYx(1);
    Display_WritePin(&lcd_cfg.en, 0);
    Delay1KTCYx(1);
}

static void LCD_SendNibble(unsigned char nibble)
{
    Display_WritePin(&lcd_cfg.d4, (unsigned char)(nibble & 0x01));
    Display_WritePin(&lcd_cfg.d5, (unsigned char)((nibble >> 1) & 0x01));
    Display_WritePin(&lcd_cfg.d6, (unsigned char)((nibble >> 2) & 0x01));
    Display_WritePin(&lcd_cfg.d7, (unsigned char)((nibble >> 3) & 0x01));
    LCD_PulseEnable();
}

static void LCD_SendByte(unsigned char value, unsigned char is_data)
{
    Display_WritePin(&lcd_cfg.rs, (unsigned char)(is_data != 0));
    LCD_SendNibble((unsigned char)(value >> 4));
    LCD_SendNibble((unsigned char)(value & 0x0F));
    Delay1KTCYx(2);
}

static void LCD_Cmd(unsigned char cmd)
{
    LCD_SendByte(cmd, 0);
}

static void LCD_Data(char ch)
{
    LCD_SendByte((unsigned char)ch, 1);
}

static void LCD_ClearScreen(void)
{
    LCD_Cmd(0x01);
    Delay10KTCYx(2);
}

static void LCD_Goto(unsigned char row, unsigned char col)
{
    unsigned char addr;

    if (col < 1) col = 1;
    if (col > 16) col = 16;

    addr = (row == 1) ? (unsigned char)(0x80 + (col - 1)) : (unsigned char)(0xC0 + (col - 1));
    LCD_Cmd(addr);
}

static void LCD_WriteRamText(const char *str)
{
    unsigned char count = 0;

    while (str != 0 && *str != '\0' && count < 16)
    {
        LCD_Data(*str);
        str++;
        count++;
    }
}

static void LCD_WriteRomText(const rom char *str)
{
    unsigned char count = 0;

    while (str != 0 && *str != '\0' && count < 16)
    {
        LCD_Data(*str);
        str++;
        count++;
    }
}

static void CopyRomText(char *dst, const rom char *src)
{
    unsigned char i = 0;

    if (src == 0)
    {
        dst[0] = '\0';
        return;
    }

    while (src[i] != '\0' && i < 16)
    {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void CopyRamText(char *dst, const char *src)
{
    unsigned char i = 0;

    if (src == 0)
    {
        dst[0] = '\0';
        return;
    }

    while (src[i] != '\0' && i < 16)
    {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void SevenSeg_WriteSegment(SevenSeg_Display *d, SevenSeg_Segment seg, unsigned char on)
{
    unsigned char level;

    if (d == 0 || seg >= SEVENSEG_SEG_COUNT)
    {
        return;
    }

    level = on ? d->active_level : (unsigned char)(!d->active_level);
    Display_WritePin(&d->segment[seg], level);
}

static void SevenSeg_InitDriver(SevenSeg_Display *d)
{
    unsigned char i;

    if (d == 0)
    {
        return;
    }

    for (i = 0; i < SEVENSEG_SEG_COUNT; i++)
    {
        SevenSeg_WriteSegment(d, (SevenSeg_Segment)i, 0);
    }
}

static void LCD_InitDriver(void)
{
    Delay10KTCYx(2);

    Display_WritePin(&lcd_cfg.rs, 0);
    Display_WritePin(&lcd_cfg.en, 0);

    LCD_SendNibble(0x03);
    Delay1KTCYx(1);
    LCD_SendNibble(0x03);
    Delay1KTCYx(1);
    LCD_SendNibble(0x03);
    Delay1KTCYx(1);
    LCD_SendNibble(0x02);
    Delay1KTCYx(1);

    LCD_Cmd(0x28);
    LCD_Cmd(0x0C);
    LCD_Cmd(0x06);
    LCD_ClearScreen();
}

void Display_Init(void)
{
    Display_ConfigurePins();
    LCD_InitDriver();
    SevenSeg_InitDriver(&seg_disp);

    alarm_locked = 0;
    current_mode = DISPLAY_MODE_SECURITY;

    CopyRomText(cached_line1, "Enter Password");
    cached_line2[0] = '\0';

    LCD_Goto(1, 1);
    LCD_WriteRamText(cached_line1);
    Display_SetSevenSegDigit(0);
}

void Display_SetMode(Display_Mode mode)
{
    if (alarm_locked && mode != DISPLAY_MODE_ALARM)
    {
        return;
    }

    current_mode = mode;
    Display_Update();
}

Display_Mode Display_GetMode(void)
{
    return current_mode;
}

void Display_ShowSecurity(const rom char *line1, const rom char *line2)
{
    CopyRomText(cached_line1, line1);
    CopyRomText(cached_line2, line2);

    if (!alarm_locked)
    {
        current_mode = DISPLAY_MODE_SECURITY;
    }

    LCD_ClearScreen();
    LCD_Goto(1, 1);
    LCD_WriteRamText(cached_line1);

    if (cached_line2[0] != '\0')
    {
        LCD_Goto(2, 1);
        LCD_WriteRamText(cached_line2);
    }
}

void Display_ShowSecurityRam(const char *line1, const char *line2)
{
    CopyRamText(cached_line1, line1);
    CopyRamText(cached_line2, line2);

    if (!alarm_locked)
    {
        current_mode = DISPLAY_MODE_SECURITY;
    }

    LCD_ClearScreen();
    LCD_Goto(1, 1);
    LCD_WriteRamText(cached_line1);

    if (cached_line2[0] != '\0')
    {
        LCD_Goto(2, 1);
        LCD_WriteRamText(cached_line2);
    }
}

void Display_ShowPasswordMask(unsigned char count)
{
    unsigned char i;

    if (alarm_locked)
    {
        return;
    }

    if (count > 16) count = 16;

    cached_line2[0] = '\0';
    LCD_Goto(2, 1);
    LCD_WriteRomText("                ");
    LCD_Goto(2, 1);

    for (i = 0; i < count; i++)
    {
        LCD_Data('*');
    }
}

void Display_ShowAlarm(void)
{
    alarm_locked = 1;
    current_mode = DISPLAY_MODE_ALARM;
    Display_ShowSecurity("ALARM ACTIVE", "System Locked");
}

void Display_ShowClimate(unsigned char temp_c, unsigned char setpoint_c)
{
    cached_temp = temp_c;
    cached_setpoint = setpoint_c;

    if (alarm_locked) return;

    if (current_mode == DISPLAY_MODE_CLIMATE)
    {
        LCD_ClearScreen();
        LCD_Goto(1, 1);
        LCD_WriteRomText("Temp: ");
        LCD_Data((char)('0' + ((temp_c / 10) % 10)));
        LCD_Data((char)('0' + (temp_c % 10)));
        LCD_WriteRomText("C");

        LCD_Goto(2, 1);
        LCD_WriteRomText("Set : ");
        LCD_Data((char)('0' + ((setpoint_c / 10) % 10)));
        LCD_Data((char)('0' + (setpoint_c % 10)));
        LCD_WriteRomText("C");
    }
}

void Display_ShowLighting(unsigned char light_pct)
{
    cached_light = light_pct;

    if (alarm_locked) return;

    if (current_mode == DISPLAY_MODE_LIGHTING)
    {
        LCD_ClearScreen();
        LCD_Goto(1, 1);
        LCD_WriteRomText("Lighting Level");

        LCD_Goto(2, 1);
        if (light_pct >= 100)
        {
            LCD_WriteRomText("100%");
        }
        else
        {
            LCD_Data((char)('0' + ((light_pct / 10) % 10)));
            LCD_Data((char)('0' + (light_pct % 10)));
            LCD_WriteRomText("%");
        }
    }
}

void Display_ShowDevices(unsigned char fan_on, unsigned char heater_on, unsigned char lamp_on)
{
    cached_fan = fan_on;
    cached_heater = heater_on;
    cached_lamp = lamp_on;

    if (alarm_locked) return;

    if (current_mode == DISPLAY_MODE_DEVICES)
    {
        LCD_ClearScreen();
        LCD_Goto(1, 1);
        LCD_WriteRomText(fan_on ? "Fan:ON  " : "Fan:OFF ");
        LCD_WriteRomText(heater_on ? "Ht:ON" : "Ht:OFF");

        LCD_Goto(2, 1);
        LCD_WriteRomText(lamp_on ? "Lamp: ON" : "Lamp: OFF");
    }
}

void Display_SetSevenSegDigit(unsigned char digit)
{
    unsigned char i;
    unsigned char pattern;

    if (digit > 9) return;

    pattern = digit_font[digit];
    for (i = 0; i < 7; i++)
    {
        SevenSeg_WriteSegment(&seg_disp, (SevenSeg_Segment)i, (unsigned char)((pattern >> i) & 0x01));
    }
}

void Display_ClearSevenSeg(void)
{
    unsigned char i;

    for (i = 0; i < SEVENSEG_SEG_COUNT; i++)
    {
        SevenSeg_WriteSegment(&seg_disp, (SevenSeg_Segment)i, 0);
    }
}

void Display_Update(void)
{
    if (alarm_locked)
    {
        Display_ShowSecurity("ALARM ACTIVE", "System Locked");
        return;
    }

    switch (current_mode)
    {
        case DISPLAY_MODE_SECURITY:
            Display_ShowSecurityRam(cached_line1, cached_line2);
            break;

        case DISPLAY_MODE_CLIMATE:
            Display_ShowClimate(cached_temp, cached_setpoint);
            break;

        case DISPLAY_MODE_LIGHTING:
            Display_ShowLighting(cached_light);
            break;

        case DISPLAY_MODE_DEVICES:
            Display_ShowDevices(cached_fan, cached_heater, cached_lamp);
            break;

        case DISPLAY_MODE_ALARM:
            Display_ShowSecurity("ALARM ACTIVE", "System Locked");
            break;

        default:
            break;
    }
}
