#ifndef SECURITY_H
#define SECURITY_H

/*
 * security.h - keypad password security
 *
 * Password: "1234" followed by '#' to confirm, '*' clears the entry.
 * After 3 wrong attempts the buzzer (RB0) and alarm LED (RG4) turn on.
 *
 * The LCD (lcd.c) and optional servo (servo.c) are used for messages
 * and for the door-lock output.
 */

void Security_Init(void);
void Security_ProcessKey(char key);

/* Reprint the "Enter Password" prompt (clears the LCD). */
void Security_ShowPrompt(void);

/* Reprint the LCD for the current state (prompt / granted / alarm). */
void Security_ShowStatus(void);

void Security_LockDoor(void);
void Security_UnlockDoor(void);

void Security_ResetAlarm(void);
void Security_TriggerAlarm(void);
void Security_SetEnvironmentAlert(unsigned char active);

unsigned char Security_IsUnlocked(void);
unsigned char Security_IsAlarmActive(void);
unsigned char Security_GetWrongAttempts(void);

#endif
