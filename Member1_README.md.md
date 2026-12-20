# Task 1: Temperature Sensor & Fan PWM
Smart Home Control System | PIC18F6722 | Member 1

## Description
Reads room temperature from an LM35 sensor through the ADC, shows it on the LCD (refreshed every 200 ms), and drives a DC fan with PWM speed control.

## Setup
- IDE/Compiler: MPLAB IDE v8.56 + MPLAB C18 v3.36
- Linker script: 18f6722_g.lkr (C:\MCC18\bin\LKR)
- Clock: 8 MHz internal oscillator (set the same value in Proteus)

## How it works
- LM35 gives 10 mV per 1 C, connected to RA0/AN0
- 10-bit ADC, 5 V reference: Temp (C) = ADC x 488 / 1000
- Fan connected to RC2/CCP1 (PWM) through a transistor

## Fan logic
| Temperature | Fan speed |
|---|---|
| 30 C or below | OFF (0%) |
| Above 30 C up to 40 C | 50% |
| Above 40 C | 100% |

## Components (Proteus)
PIC18F6722, LM35, LM016L (16x2 LCD), MOTOR (fan), 2N2222 (NPN), 1N4007 (flyback diode across fan), 1k resistor (transistor base)

## Pin connections
| Device | PIC pin | Notes |
|---|---|---|
| LM35 output | RA0 / AN0 | Analog input |
| Fan (via transistor) | RC2 / CCP1 | PWM output |
| LCD RS | RD0 | Control |
| LCD E | RD1 | Control |
| LCD D4-D7 | RD4-RD7 | 4-bit data |

Wiring of the fan: fan between supply and the transistor collector, emitter to ground, base to RC2 through 1k, 1N4007 reverse-connected across the fan.

## Notes
- Builds with 0 errors in MPLAB, but NOT tested in Proteus yet.
- LCD pins are provisional: confirm with Member 5 (LCD) and Member 8 (integration).
- Thresholds (30 and 40 C) can be changed if the team agrees.
