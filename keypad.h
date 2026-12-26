#ifndef KEYPAD_H
#define KEYPAD_H

/*
 * keypad.h - 4x3 matrix keypad on PORTF
 *
 * Schematic mapping:
 *   RF3..RF6 -> rows A..D (outputs, driven low one at a time)
 *   RF0..RF2 -> columns 1..3 (inputs, pulled high by external 10k resistors)
 *
 * IMPORTANT: PORTF on the PIC18F6722 has NO internal weak pull-ups.
 * The schematic wires the keypad directly to RF0..RF6, so three external
 * 10k pull-up resistors from RF0, RF1 and RF2 to +5 V are required for
 * the columns to read high when no key is pressed.
 *
 * Key layout:
 *   row A (RF3): 1 2 3
 *   row B (RF4): 4 5 6
 *   row C (RF5): 7 8 9
 *   row D (RF6): * 0 #
 */

void Keypad_Init(void);

/* Non-blocking, debounced scan. Returns the key character or 0 if none. */
char Keypad_GetKey(void);

#endif
