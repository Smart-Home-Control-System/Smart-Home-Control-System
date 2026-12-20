#include <p18f6722.h>
#include <delays.h>

#pragma config OSC = INTIO67
#pragma config WDT = OFF
#pragma config LVP = OFF

/* clock = 8 MHz  ->  1 instruction = 0.5 us */

/* ---------- ADC ---------- */
void ADC_Init(void)
{
    ADCON1 = 0x0E;          /* AN0 analog only */
    ADCON2 = 0xA9;          /* right justified, Fosc/8 */
    ADCON0 = 0x01;          /* ADC ON, channel 0 */
}

unsigned int ADC_Read(void)
{
    ADCON0bits.GO_DONE = 1;
    while (ADCON0bits.GO_DONE);
    return (((unsigned int)ADRESH << 8) | ADRESL);
}

/* ---------- PWM on RC2 / CCP1 ---------- */
void PWM_Init(void)
{
    TRISCbits.TRISC2 = 0;
    PR2 = 249;              /* about 2 kHz */
    CCP1CON = 0x0C;         /* PWM mode */
    T2CON = 0x05;           /* Timer2 ON, prescaler 4 */
}

void PWM_Duty(unsigned int duty)    /* duty: 0 - 1000 */
{
    CCPR1L = duty >> 2;
    CCP1CON = (CCP1CON & 0xCF) | ((duty & 0x03) << 4);
}

/* ---------- LCD 4-bit: D4-D7 = RD4-RD7, RS = RD0, E = RD1 ---------- */
void LCD_Pulse(void)
{
    LATDbits.LATD1 = 1;
    Delay10TCYx(1);
    LATDbits.LATD1 = 0;
    Delay100TCYx(1);
}

void LCD_Cmd(unsigned char cmd)
{
    LATDbits.LATD0 = 0;                         /* RS = 0 */
    LATD = (LATD & 0x0F) | (cmd & 0xF0);
    LCD_Pulse();
    LATD = (LATD & 0x0F) | ((cmd << 4) & 0xF0);
    LCD_Pulse();
    Delay1KTCYx(4);                             /* 2 ms */
}

void LCD_Char(unsigned char data)
{
    LATDbits.LATD0 = 1;                         /* RS = 1 */
    LATD = (LATD & 0x0F) | (data & 0xF0);
    LCD_Pulse();
    LATD = (LATD & 0x0F) | ((data << 4) & 0xF0);
    LCD_Pulse();
    Delay1KTCYx(4);
}

void LCD_Init(void)
{
    TRISD = 0x00;
    Delay10KTCYx(40);                           /* 200 ms */
    LCD_Cmd(0x02);                              /* 4-bit mode */
    LCD_Cmd(0x28);                              /* 2 lines */
    LCD_Cmd(0x0C);                              /* display ON */
    LCD_Cmd(0x01);                              /* clear */
}

void LCD_String(const rom char *s)
{
    while (*s)
    {
        LCD_Char(*s);
        s++;
    }
}

void LCD_Number(unsigned int n)
{
    LCD_Char('0' + (n / 100) % 10);
    LCD_Char('0' + (n / 10) % 10);
    LCD_Char('0' + n % 10);
}

/* ---------- MAIN ---------- */
void main(void)
{
    unsigned int adc;
    unsigned int temp;

    OSCCON = 0x72;          /* internal oscillator 8 MHz */

    ADC_Init();
    PWM_Init();
    LCD_Init();

    while (1)
    {
        adc  = ADC_Read();
        temp = (unsigned int)(((unsigned long)adc * 488) / 1000);   /* LM35: 10 mV per 1 C */

        if (temp > 40)
            PWM_Duty(1000);     /* full speed */
        else if (temp > 30)
            PWM_Duty(500);      /* medium speed */
        else
            PWM_Duty(0);        /* fan OFF */

        LCD_Cmd(0x80);
        LCD_String("Temp: ");
        LCD_Number(temp);
        LCD_String(" C   ");

        Delay10KTCYx(40);       /* 200 ms */
    }
}
