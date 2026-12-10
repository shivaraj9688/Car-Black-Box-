
#include <xc.h>

void init_timer0(void)
{
    T0CS = 0;
    PSA = 1;
    TMR0 = 6;
    TMR0IE = 1;
}

void init_timer2(void)
{
    /* Stop Timer2 while configuring */
    T2CON = 0x00;

    /* Prescaler = 1:16 */
    T2CKPS0 = 1;
    T2CKPS1 = 1;

    /* Postscaler = 1:10 */
    T2CONbits.TOUTPS = 0b1001;

    /* Timer2 period */
    PR2 = 249;
    TMR2 = 0;

    /* Clear interrupt flag */
    TMR2IF = 0;

    /* Enable Timer2 interrupt */
    TMR2IE = 1;

    /* Start Timer2 */
    TMR2ON = 1;
}
