#ifndef TEMPERATURE_H
#define TEMPERATURE_H

/*
 * temperature.h - LM35 temperature sensor on AN0 / RA0
 *
 * 10 mV per degree Celsius, Vref = VDD (5 V), 10-bit ADC.
 * temperature (C) = ADC * 500 / 1023
 */

void Temperature_Init(void);

/* Raw 10-bit ADC value from AN0 (0..1023). */
unsigned int Temperature_ReadRaw(void);

/* Temperature in whole degrees Celsius (0..150). */
unsigned char Temperature_ReadInt(void);

/* Set the fan PWM request from 0 to 100 percent. */
void Temperature_SetFanPercent(unsigned char percent);

#endif
