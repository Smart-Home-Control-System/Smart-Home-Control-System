#ifndef SECURITY_H
#define SECURITY_H

void Security_Init(void);
void Security_ProcessKey(char key);
void Security_Task(void);

void Security_LockDoor(void);
void Security_UnlockDoor(void);

void Security_ResetAlarm(void);
void Security_TriggerAlarm(void);

unsigned char Security_IsUnlocked(void);
unsigned char Security_IsAlarmActive(void);
unsigned char Security_GetWrongAttempts(void);

#endif