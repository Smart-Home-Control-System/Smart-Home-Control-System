#include <p18f6722.h>
#include "display.h"

#define SEG_PORT    LATD
#define SEG_TRIS    TRISD
#define DIGIT_PORT  LATE
#define DIGIT_TRIS  TRISE

#define DIGIT_BLANK 0xFF

/* Common-cathode segment font: bit0=A ... bit6=G, bit7=DP */
static const rom unsigned char digit_font[10] =
{
    0x3F, /* 0 */
    0x06, /* 1 */
    0x5B, /* 2 */
    0x4F, /* 3 */
    0x66, /* 4 */
    0x6D, /* 5 */
    0x7D, /* 6 */
    0x07, /* 7 */
    0x7F, /* 8 */
    0x6F  /* 9 */
};

/* One entry per physical digit, index 0 = leftmost (RE0/Q1) */
static volatile unsigned char seg_digits[4];
static unsigned char seg_pos = 0;
static unsigned char seg_enabled = 0;
static Display_Mode current_mode = DISPLAY_MODE_SECURITY;

void Display_Init(void)
{
    unsigned char i;

    SEG_TRIS = 0x00;        /* RD0..RD7 outputs */
    SEG_PORT = 0x00;        /* all segments off */

    DIGIT_TRIS = 0xF0;      /* RE0..RE3 outputs, RE4..RE7 inputs */
    DIGIT_PORT = 0x00;      /* all digits off */

    for (i = 0; i < 4; i++)
    {
        seg_digits[i] = DIGIT_BLANK;
    }

    seg_pos = 0;
    seg_enabled = 1;
    current_mode = DISPLAY_MODE_SECURITY;
}

void Display_SetMode(Display_Mode mode)
{
    current_mode = mode;
}

Display_Mode Display_GetMode(void)
{
    return current_mode;
}

void Display_ShowValue(unsigned int value)
{
    unsigned int v;

    if (value > 9999U)
    {
        value = 9999U;
    }

    v = value;

    /* Fill from the rightmost digit (index 3) towards the left */
    seg_digits[3] = (unsigned char)(v % 10U);
    v /= 10U;

    if (v > 0U)
    {
        seg_digits[2] = (unsigned char)(v % 10U);
        v /= 10U;
    }
    else
    {
        seg_digits[2] = DIGIT_BLANK;
    }

    if (v > 0U)
    {
        seg_digits[1] = (unsigned char)(v % 10U);
        v /= 10U;
    }
    else
    {
        seg_digits[1] = DIGIT_BLANK;
    }

    if (v > 0U)
    {
        seg_digits[0] = (unsigned char)(v % 10U);
    }
    else
    {
        seg_digits[0] = DIGIT_BLANK;
    }
}

void Display_ClearSevenSeg(void)
{
    unsigned char i;

    for (i = 0; i < 4; i++)
    {
        seg_digits[i] = DIGIT_BLANK;
    }

    DIGIT_PORT = 0x00;
    SEG_PORT = 0x00;
}

/*
 * Advances multiplexing to the next digit.
 * Blank the digits before changing the segment lines to avoid ghosting,
 * then enable the selected digit only.
 * Called by the Timer0 ISR every ~1 ms.
 */
void Display_Tick(void)
{
    unsigned char d;

    if (!seg_enabled)
    {
        return;
    }

    DIGIT_PORT = 0x00;

    seg_pos++;
    if (seg_pos >= 4)
    {
        seg_pos = 0;
    }

    d = seg_digits[seg_pos];
    if (d == DIGIT_BLANK)
    {
        SEG_PORT = 0x00;
    }
    else
    {
        SEG_PORT = digit_font[d];
    }

    DIGIT_PORT = (unsigned char)(0x01 << seg_pos);
}
