MEMBER 2 - Lighting module | PIC18F6722 | MPLAB C18

Build light.c and test_main.c, with light.h in the same project. Select PIC18F6722. Use the resulting HEX in Proteus, clock 8 MHz. These sources have not been compiled or simulated here.

Hardware: +5V -> LDR -> AN1 (pin 23) -> 10k -> GND; RG3/CCP4 (pin 6) -> 330 ohm -> LED anode; cathode to GND. For standalone testing supply MCU power, reset and clock (or use the team's base circuit). Use a common GND. A 10k potentiometer across 5V/GND with wiper to AN1 can substitute for the LDR divider during controlled tests; disconnect the divider first.

Automatic expected cases with 5V reference: 0V -> 0% sensor level, 100% PWM; 1.75V -> 35% sensor level, 50% PWM; >=3.5V -> >=70% level, 0% PWM. Connect oscilloscope to RG3 and GND to observe ~1 kHz PWM. Sensor percent is normalized ADC, not calibrated lux.

Manual/emergency test: change test_mode to 1, test_brightness to 0/50/100, and test_emergency to 1 using debugger watch if supported, or edit initial values and rebuild. Emergency 1 forces PWM off. Return test_emergency to 0 to resume.

Integration: deliver light.c and light.h only. Call Light_Init once after common hardware configuration, Light_Update(emergency) repeatedly from main context, Light_GetLevel for display. Keypad calls Light_SetAuto or Light_SetManual(percent). ADC is shared; do not call ADC operations concurrently. Agree on ADCON1/2 and timer routing with the team. This version requires CCP4 routed to Timer4 and PR4=124; Timer4 is shared with CCP3/5 in the chosen routing. Fan can use Timer2 if CCP1/2. Do not copy standalone main over team's main. No ADC interrupts used. No physical lamp driver; LED simulation only.
