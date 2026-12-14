#include <p18f6722.h>
#include <string.h>

#include "security.h"
#include "keypad.h"
#include "lcd.h"
#include "servo.h"

#define PASSWORD_LENGTH 4
#define MAX_WRONG_ATTEMPTS 3

#define BUZZER_TRIS TRISCbits.TRISC0
#define BUZZER_LAT  LATCbits.LATC0

#define ALARM_LED_TRIS TRISCbits.TRISC1
#define ALARM_LED_LAT  LATCbits.LATC1

static char correct_password[PASSWORD_LENGTH + 1] = "1234";

static char entered_password[PASSWORD_LENGTH + 1];
static unsigned char entered_length;
static unsigned char wrong_attempts;
static unsigned char door_unlocked;
static unsigned char alarm_active;

static void Security_ClearInput(void);
static void Security_ShowPasswordPrompt(void);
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

    Security_ClearInput();
    Servo_Init();
    Security_LockDoor();

    LCD_Clear();
    LCD_SetCursor(1, 1);
    LCD_Print("Enter Password");
}

void Security_ProcessKey(char key)
{
    unsigned char i;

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
        Security_ShowPasswordPrompt();
        return;
    }

    if (key == '#')
    {
        Security_CheckPassword();
        return;
    }

    /* ??? ????? compiler ?? ??????? ??? ???????? */
    i = 0;
    i = i;
}

void Security_Task(void)
{
    /*
     * ???? ????? ???? ????? ??? ????? ??? ??????.
     */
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

static void Security_ShowPasswordPrompt(void)
{
    LCD_Clear();
    LCD_SetCursor(1, 1);
    LCD_Print("Enter Password");
}

static void Security_CheckPassword(void)
{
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

    BUZZER_LAT = 0;
    ALARM_LED_LAT = 0;

    Security_LockDoor();
    Security_ShowPasswordPrompt();
}

void Security_TriggerAlarm(void)
{
    alarm_active = 1;
    door_unlocked = 0;

    Servo_Lock();

    BUZZER_LAT = 1;
    ALARM_LED_LAT = 1;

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