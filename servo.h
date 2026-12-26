#ifndef SERVO_H
#define SERVO_H

/* Optional standard servo signal on RB1. Timer1 supplies approximately
 * 1 ms (locked) or 2 ms (unlocked) pulses every 20 ms at Fosc = 4 MHz.
 * Adjust the endpoints in servo.c to suit the actual servo and mechanism.
 */
void Servo_Init(void);
void Servo_Start(void);
void Servo_HandleInterrupt(void);
void Servo_Lock(void);
void Servo_Unlock(void);

#endif
