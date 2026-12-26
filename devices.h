#ifndef DEVICES_H
#define DEVICES_H

/* RA4: fan control signal. RA5: relay RL1 (on while fan runs).
 * Devices_Tick is called by the Timer0 interrupt for fan PWM.
 */
void Devices_Init(void);
void Devices_SetFanPercent(unsigned char percent);
void Devices_SetFan(unsigned char on);
unsigned char Devices_GetFan(void);
void Devices_Tick(void);

#endif
