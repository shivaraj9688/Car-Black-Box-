
#include <xc.h>
#include "digital_keypad.h"
#include "clcd.h"

void init_digital_keypad(void)
{
    /* Configure RB0-RB5 as inputs */
    KEYPAD_PORT_DDR |= INPUT_LINES;

    /* Enable PORTB weak pull-ups */
    OPTION_REGbits.nRBPU = 0;
}

unsigned char read_digital_keypad(unsigned char mode)
{
    static unsigned char once = 1;
    unsigned char key;

    key = KEYPAD_PORT & INPUT_LINES;

    if (mode == LEVEL_DETECTION)
    {
        return key;
    }

    if (key == ALL_RELEASED)
    {
        once = 1;
    }
    else if (once == 1)
    {
        __delay_ms(20);

        key = KEYPAD_PORT & INPUT_LINES;

        if (key != ALL_RELEASED)
        {
            once = 0;
            return key;
        }
    }

    return ALL_RELEASED;
}
