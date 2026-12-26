#ifndef TIMER_H
#define TIMER_H

/* Timer0 scans the display every 1 ms and requests updates every 100 ms.
 * The operating timeout starts on unlock and lasts approximately 30 s.
 */
void Timer_Init(void);
void Timer_Start(void);
void Timer_Stop(void);
unsigned char Timer_TakeShutdownRequest(void);
unsigned char Timer_TakeDisplayUpdate(void);

#endif
