#include <p18f6722.h>
#include <string.h>

#include "security.h"
#include "lcd.h"
#include "servo.h"

#define PASSWORD_LENGTH 4
#define MAX_WRONG_ATTEMPTS 3

/* Buzzer on RB0, alarm LED on RG4 (per schematic) */
#define BUZZER_TRIS     TRISBbits.TRISB0
#define BUZZER_LAT      LATBbits.LATB0
#define ALARM_LED_TRIS  TRISGbits.TRISG4
#define ALARM_LED_LAT   LATGbits.LATG4

static char correct_password[PASSWORD_LENGTH + 1] = "1234";

static char entered_password[PASSWORD_LENGTH + 1];
static unsigned char entered_length;
static unsigned char wrong_attempts;
static unsigned char door_unlocked;
static unsigned char alarm_active;
static unsigned char environment_alert;

void Security_SetEnvironmentAlert(unsigned char active)
{
    unsigned char output;
    environment_alert = active ? 1 : 0;
    output = (unsigned char)(alarm_active || environment_alert);
    BUZZER_LAT = output;
    ALARM_LED_LAT = output;
}

static void Security_ClearInput(void);
static void Security_CheckPassword(void);

void Security_Init(void)
{
    BUZZER_TRIS = 0;
    ALARM_LED_TRIS = 0;

    BUZZER_LAT = 0;
    ALARM_LED_LAT = 0;

    entered_length = 0;
    wrong_attempts = 0;
    door_unlocked = 0;
    alarm_active = 0;
    environment_alert = 0;

    Security_ClearInput();
    Servo_Init();
    Security_LockDoor();

    Security_ShowPrompt();
}

void Security_ProcessKey(char key)
{
    if (alarm_active)
    {
        return;
    }

    if (key >= '0' && key <= '9')
    {
        if (entered_length < PASSWORD_LENGTH)
        {
            entered_password[entered_length] = key;
            entered_length++;

            LCD_SetCursor(2, entered_length);
            LCD_PrintChar('*');
        }
        return;
    }

    if (key == '*')
    {
        Security_ClearInput();
        Security_ShowPrompt();
        return;
    }

    if (key == '#')
    {
        Security_CheckPassword();
        return;
    }
}

void Security_ShowPrompt(void)
{
    LCD_Clear();
    LCD_SetCursor(1, 1);
    LCD_Print("Enter Password");
}

void Security_ShowStatus(void)
{
    if (alarm_active)
    {
        LCD_Clear();
        LCD_SetCursor(1, 1);
        LCD_Print("ALARM ACTIVE");
        LCD_SetCursor(2, 1);
        LCD_Print("System Locked");
    }
    else if (door_unlocked)
    {
        LCD_Clear();
        LCD_SetCursor(1, 1);
        LCD_Print("Access Granted");
        LCD_SetCursor(2, 1);
        LCD_Print("Welcome");
    }
    else
    {
        Security_ShowPrompt();
    }
}

static void Security_ClearInput(void)
{
    unsigned char i;

    for (i = 0; i < PASSWORD_LENGTH + 1; i++)
    {
        entered_password[i] = '\0';
    }

    entered_length = 0;
}

static void Security_CheckPassword(void)
{
        if (entered_length == 0) return;
    entered_password[entered_length] = '\0';

    if (entered_length == PASSWORD_LENGTH &&
        strcmp(entered_password, correct_password) == 0)
    {
        wrong_attempts = 0;
        door_unlocked = 1;

        Servo_Unlock();

        LCD_Clear();
        LCD_SetCursor(1, 1);
        LCD_Print("Access Granted");
        LCD_SetCursor(2, 1);
        LCD_Print("Welcome");

        Security_ClearInput();
    }
    else
    {
        wrong_attempts++;

        LCD_Clear();
        LCD_SetCursor(1, 1);
        LCD_Print("Access Denied");

        Security_ClearInput();

        if (wrong_attempts >= MAX_WRONG_ATTEMPTS)
        {
            Security_TriggerAlarm();
        }
        else
        {
            LCD_SetCursor(2, 1);
            LCD_Print("Try Again");
        }
    }
}

void Security_LockDoor(void)
{
    Servo_Lock();
    door_unlocked = 0;
}

void Security_UnlockDoor(void)
{
    if (!alarm_active)
    {
        Servo_Unlock();
        door_unlocked = 1;
    }
}

void Security_ResetAlarm(void)
{
    wrong_attempts = 0;
    alarm_active = 0;

    Security_SetEnvironmentAlert(environment_alert);

    Security_ClearInput();
    Security_LockDoor();
    Security_ShowPrompt();
}

void Security_TriggerAlarm(void)
{
    alarm_active = 1;
    door_unlocked = 0;

    Servo_Lock();

    Security_SetEnvironmentAlert(environment_alert);

    LCD_Clear();
    LCD_SetCursor(1, 1);
    LCD_Print("ALARM ACTIVE");
    LCD_SetCursor(2, 1);
    LCD_Print("System Locked");
}

unsigned char Security_IsUnlocked(void)
{
    return door_unlocked;
}

unsigned char Security_IsAlarmActive(void)
{
    return alarm_active;
}

unsigned char Security_GetWrongAttempts(void)
{
    return wrong_attempts;
}
