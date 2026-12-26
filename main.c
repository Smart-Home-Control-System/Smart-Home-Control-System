#include <p18f6722.h>

#include "timer.h"
#include "temperature.h"
#include "light.h"
#include "security.h"
#include "keypad.h"
#include "display.h"
#include "devices.h"
#include "lcd.h"

/*
 * Smart Home Control System - integrated application (PIC18F6722 @ 4 MHz)
 *
 * Pin summary (matches the Proteus schematic):
 *   RA0/AN0  LM35 temperature          RA1/AN1  LDR light sensor
 *   RA4      fan control               RA5      relay RL1 coil
 *   RB0      buzzer                    RG3/CCP4 light LED D1 (PWM)
 *   RG4      alarm LED                 RB1      optional servo signal
 *   RB6/RB7  LCD RS / EN               RC0..RC7 LCD D0..D7
 *   RD0..RD7 7-seg segments A..G,DP    RE0..RE3 7-seg digits 1..4
 *   RF0..RF2 keypad columns 1..3       RF3..RF6 keypad rows A..D
 *
 * Behaviour:
 *   - Timer0 interrupt (~1 ms) produces the 100 ms housekeeping tick and
 *     the 30 s operating-time shutdown request.
 *   - Every 100 ms the temperature is read, fan and light are updated
 *     (while unlocked) and the LCD/7-seg are refreshed.
 *   - Password "1234" + '#' unlocks and starts the operating timer.
 *     After unlock, keys 1/2/3/4 select Climate / Lighting / Devices /
 *     Security screens.
 *   - 30 s after unlock it auto-locks, turns the fan/light off and returns
 *     to the password prompt (the alarm resets after 3 s).
 */

#define FAN_MID_TEMP   30u
#define FAN_FULL_TEMP  35u
#define ALERT_TEMP 40u
#define ALERT_LIGHT 10u
#define ALARM_TICKS    30u      /* 30 x 100 ms = 3 s alarm duration */

static unsigned char last_temp = 0;
static unsigned char alarm_ticks = 0;

/*
 * Software idle wait (no timer, no delay library): ~17 us per unit plus
 * ~10 us call overhead at 4 MHz; 600 units is about 10 ms.
 */
static void Idle_Delay(unsigned int units)
{
    while (units > 0)
    {
        units--;
    }
}

static void LCD_PadTo16(unsigned char used)
{
    while (used < 16)
    {
        LCD_PrintChar(' ');
        used++;
    }
}

static void ShowClimate(unsigned char temp_c)
{
    LCD_SetCursor(1, 1);
    LCD_Print("Temp: ");
    LCD_PrintChar((char)('0' + ((temp_c / 10) % 10)));
    LCD_PrintChar((char)('0' + (temp_c % 10)));
    LCD_PrintChar('C');
    LCD_PadTo16(9);

    LCD_SetCursor(2, 1);
    LCD_Print("Fan: ");
    if (Devices_GetFan())
    {
        LCD_Print("ON");
        LCD_PadTo16(7);
    }
    else
    {
        LCD_Print("OFF");
        LCD_PadTo16(8);
    }
}

static void ShowLighting(unsigned char level)
{
    unsigned char used;

    LCD_SetCursor(1, 1);
    LCD_Print("Light Level");
    LCD_PadTo16(11);

    LCD_SetCursor(2, 1);
    LCD_Print("LDR: ");
    used = 5;

    if (level >= 100)
    {
        LCD_Print("100");
        used += 3;
    }
    else
    {
        LCD_PrintChar((char)('0' + ((level / 10) % 10)));
        LCD_PrintChar((char)('0' + (level % 10)));
        used += 2;
    }

    LCD_PrintChar('%');
    used++;
    LCD_PadTo16(used);
}

static void ShowDevices(void)
{
    LCD_SetCursor(1, 1);
    if (Devices_GetFan())
    {
        LCD_Print("Fan: ON");
        LCD_PadTo16(7);
    }
    else
    {
        LCD_Print("Fan: OFF");
        LCD_PadTo16(8);
    }

    LCD_SetCursor(2, 1);
    if (Devices_GetFan())
    {
        LCD_Print("Relay: ON");
        LCD_PadTo16(9);
    }
    else
    {
        LCD_Print("Relay: OFF");
        LCD_PadTo16(10);
    }
}

static void RefreshSevenSeg(void)
{
    switch (Display_GetMode())
    {
        case DISPLAY_MODE_CLIMATE:
            Display_ShowValue((unsigned int)last_temp);
            break;

        case DISPLAY_MODE_LIGHTING:
            Display_ShowValue((unsigned int)Light_GetLevel());
            break;

        case DISPLAY_MODE_DEVICES:
            Display_ShowValue((unsigned int)Devices_GetFan());
            break;

        case DISPLAY_MODE_ALARM:
        case DISPLAY_MODE_SECURITY:
        default:
            Display_ShowValue((unsigned int)Security_GetWrongAttempts());
            break;
    }
}

/* Manual settings last for the current unlocked session. */
static unsigned char fan_auto = 1;
static unsigned char emergency_stopped = 0;

static void ResetControls(void)
{
    fan_auto = 1;
    Light_SetAuto();
}

static void StopOutputs(void)
{
    Temperature_SetFanPercent(0);
    Light_Update(1);
    Security_SetEnvironmentAlert(0);
}

static void EmergencyStop(void)
{
    emergency_stopped = 1;
    StopOutputs();
    Timer_Stop();
    Security_LockDoor();
    ResetControls();
    Display_SetMode(DISPLAY_MODE_SECURITY);
    LCD_Clear();
    LCD_SetCursor(1, 1);
    LCD_Print("Emergency Stop");
    LCD_SetCursor(2, 1);
    LCD_Print("Press # to reset");
}

static void HandleUnlockedKey(char key)
{
    Display_Mode mode;

    if (key == '#')
    {
        EmergencyStop();
        return;
    }
    if (key == '*')
    {
        Timer_Stop();
        Security_LockDoor();
        ResetControls();
        StopOutputs();
        Display_SetMode(DISPLAY_MODE_SECURITY);
        Security_ShowPrompt();
        return;
    }
    if (key == '1')
    {
        Display_SetMode(DISPLAY_MODE_CLIMATE);
        ShowClimate(last_temp);
    }
    else if (key == '2')
    {
        Display_SetMode(DISPLAY_MODE_LIGHTING);
        ShowLighting(Light_GetLevel());
    }
    else if (key == '3')
    {
        Display_SetMode(DISPLAY_MODE_DEVICES);
        ShowDevices();
    }
    else if (key == '4')
    {
        Display_SetMode(DISPLAY_MODE_SECURITY);
        Security_ShowStatus();
    }
    else
    {
        mode = Display_GetMode();
        if (mode == DISPLAY_MODE_LIGHTING)
        {
            if (key == '7') Light_SetAuto();
            else if (key == '8') Light_SetManual(0);
            else if (key == '9') Light_SetManual(50);
            else if (key == '0') Light_SetManual(100);
        }
        else if (mode == DISPLAY_MODE_DEVICES)
        {
            if (key == '7')
            {
                fan_auto = 1;
            }
            else if (key == '8')
            {
                fan_auto = 0;
                Temperature_SetFanPercent(0);
            }
            else if (key == '9')
            {
                fan_auto = 0;
                Temperature_SetFanPercent(100);
            }
        }
    }
}

void main(void)
{
    unsigned char key;
    Display_Mode mode;

    LCD_Init();
    Display_Init();
        Keypad_Init();
    TRISBbits.TRISB1 = 1;
    INTCON2bits.RBPU = 0;
    Devices_Init();
    Temperature_Init();
    Light_Init();
    Security_Init();
    ResetControls();
    Timer_Init();

    for (;;)
    {
                if (!PORTBbits.RB1 && !emergency_stopped)
            EmergencyStop();
        key = PORTBbits.RB1 ? Keypad_GetKey() : 0;
        if (key != 0)
        {
            if (emergency_stopped)
            {
                if (key == '#')
                {
                    emergency_stopped = 0;
                    Security_ShowPrompt();
                }
            }
            else if (Security_IsAlarmActive())
            {
                /* Wait for the alarm to reset. */
            }
            else if (Security_IsUnlocked())
            {
                HandleUnlockedKey(key);
            }
            else
            {
                Security_ProcessKey(key);
                if (Security_IsUnlocked())
                {
                    ResetControls();
                    Timer_Start();
                    Display_SetMode(DISPLAY_MODE_SECURITY);
                }
            }
        }

        if (Timer_TakeDisplayUpdate())
        {
            last_temp = Temperature_ReadInt();

            if (Security_IsAlarmActive())
            {
                alarm_ticks++;
                if (alarm_ticks >= ALARM_TICKS)
                {
                    alarm_ticks = 0;
                    Security_ResetAlarm();
                    Display_SetMode(DISPLAY_MODE_SECURITY);
                }
            }
            else
            {
                alarm_ticks = 0;
            }

            if (Security_IsUnlocked() && !Security_IsAlarmActive() &&
                !emergency_stopped)
            {
                if (fan_auto)
                {
                    if (last_temp >= FAN_FULL_TEMP)
                        Temperature_SetFanPercent(100);
                    else if (last_temp >= FAN_MID_TEMP)
                        Temperature_SetFanPercent(50);
                    else
                        Temperature_SetFanPercent(0);
                }
                Light_Update(0);
            }
            else
            {
                StopOutputs();
            }

            if (Security_IsUnlocked() && !Security_IsAlarmActive() && !emergency_stopped)
            {
                Security_SetEnvironmentAlert((unsigned char)(
                    last_temp >= ALERT_TEMP || Light_GetLevel() <= ALERT_LIGHT));
            }

            mode = Display_GetMode();
            if (!Security_IsAlarmActive() && !emergency_stopped)
            {
                if (mode == DISPLAY_MODE_CLIMATE)
                    ShowClimate(last_temp);
                else if (mode == DISPLAY_MODE_LIGHTING)
                    ShowLighting(Light_GetLevel());
                else if (mode == DISPLAY_MODE_DEVICES)
                    ShowDevices();
            }
            RefreshSevenSeg();

            if (Timer_TakeShutdownRequest())
            {
                Timer_Stop();
                Security_LockDoor();
                ResetControls();
                StopOutputs();
                Display_SetMode(DISPLAY_MODE_SECURITY);
                Security_ShowPrompt();
                RefreshSevenSeg();
            }
        }
        Idle_Delay(600);
    }
}
