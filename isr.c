#include <xc.h>

volatile unsigned char sec = 0;
volatile unsigned char return_time = 0;

void __interrupt() isr(void)
{
    static unsigned int count = 0;

    if (TMR2IF == 1)
    {
        count++;

        if (count >= 125)
        {
            count = 0;

            if (return_time > 0)
                return_time--;

            if (sec > 0)
                sec--;
        }

        TMR2IF = 0;
    }
}