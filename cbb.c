#include <xc.h>
#include <string.h>
#include "cbb.h"
#include "digital_keypad.h"
#include "ds1307.h"
#include "clcd.h"
#include "i2c.h"
#include "external_eeprom.h"
#include "timers.h"
#include "uart.h"

#ifndef _XTAL_FREQ
#define _XTAL_FREQ 20000000UL
#endif

char time[7];
char log[11];

static unsigned char pos = 0;
static unsigned char log_count = 0;

extern volatile unsigned char sec;
extern volatile unsigned char return_time;

/* Read RTC time */

static void get_time(void)
{
    unsigned char clock_reg[3];

    clock_reg[0] = read_ds1307(HOUR_ADDR);
    clock_reg[1] = read_ds1307(MIN_ADDR);
    clock_reg[2] = read_ds1307(SEC_ADDR);

    time[0] = ((clock_reg[0] >> 4) & 0x03) + '0';
    time[1] = (clock_reg[0] & 0x0F) + '0';

    time[2] = ((clock_reg[1] >> 4) & 0x07) + '0';
    time[3] = (clock_reg[1] & 0x0F) + '0';

    time[4] = ((clock_reg[2] >> 4) & 0x07) + '0';
    time[5] = (clock_reg[2] & 0x0F) + '0';

    time[6] = '\0';
}

/* Dashboard display */

void display_dashboard(char event[], unsigned int speed)
{
    clcd_print("TIME      EV SP", LINE1(0));

    get_time();

    clcd_putch(time[0], LINE2(0));
    clcd_putch(time[1], LINE2(1));
    clcd_putch(':', LINE2(2));
    clcd_putch(time[2], LINE2(3));
    clcd_putch(time[3], LINE2(4));
    clcd_putch(':', LINE2(5));
    clcd_putch(time[4], LINE2(6));
    clcd_putch(time[5], LINE2(7));

    clcd_print(event, LINE2(10));

    clcd_putch((speed / 10) + '0', LINE2(13));
    clcd_putch((speed % 10) + '0', LINE2(14));
}

/* Store event in EEPROM */

void log_car_event(char event[], unsigned int speed)
{
    unsigned char addr;
    unsigned char i;

    get_time();

    memcpy(log, time, 6);

    log[6] = event[0];
    log[7] = event[1];

    log[8] = (speed / 10U) + '0';
    log[9] = (speed % 10U) + '0';

    log[10] = '\0';

    addr = pos * LOG_SIZE;

    for (i = 0; i < LOG_SIZE; i++)
    {
        write_external_eeprom(addr + i, log[i]);
    }

    pos++;

    if (pos >= MAX_LOGS)
    {
        pos = 0;
    }

    if (log_count < MAX_LOGS)
    {
        log_count++;
    }
}

/* Save password in EEPROM */

void save_password(const char *password)
{
    unsigned char i;

    for (i = 0; i < 4; i++)
    {
        write_external_eeprom(PASSWORD_ADDRESS + i,
                              password[i]);
    }
}

/* Password verification */

unsigned char check_password(unsigned char key,
                             unsigned char reset_flag)
{
    static char npassword[4];
    static char spassword[4] = {'1', '1', '0', '0'};

    static unsigned char i = 0;
    static unsigned char attempts_rem = 3;
    static unsigned char password_loaded = 0;

    unsigned char j;
    unsigned char data;

    if (reset_flag == RESET_PASSWORD)
    {
        i = 0;
        return_time = 3;

        if (password_loaded == 0)
        {
            for (j = 0; j < 4; j++)
            {
                data = read_external_eeprom(PASSWORD_ADDRESS + j);

                if (data != '0' && data != '1')
                {
                    password_loaded = 0;
                    break;
                }

                spassword[j] = data;
                password_loaded = 1;
            }

            if (password_loaded == 0)
            {
                spassword[0] = '1';
                spassword[1] = '1';
                spassword[2] = '0';
                spassword[3] = '0';

                save_password(spassword);
                password_loaded = 1;
            }
        }

        npassword[0] = '\0';
        npassword[1] = '\0';
        npassword[2] = '\0';
        npassword[3] = '\0';

        return RESET_NOTHING;
    }

    if (return_time == 0)
    {
        i = 0;
        return RETURN_BACK;
    }

    /* SW4 = 0 */

    if (key == SW4 && i < 4)
    {
        npassword[i] = '0';

        clcd_putch('*', LINE2(6 + i));

        i++;
        return_time = 3;
    }

    /* SW5 = 1 */

    else if (key == SW5 && i < 4)
    {
        npassword[i] = '1';

        clcd_putch('*', LINE2(6 + i));

        i++;
        return_time = 3;
    }

    if (i == 4)
    {
        if (strncmp(spassword, npassword, 4) == 0)
        {
            i = 0;
            return LOGIN_SUCCESS;
        }

        attempts_rem--;
        i = 0;

        clear_display();

        if (attempts_rem == 0)
        {
            sec = 90;

            clcd_print("You Are Blocked", LINE1(0));
            clcd_print("Wait for ", LINE2(0));

            while (sec != 0)
            {
                if (sec >= 10)
                {
                    clcd_putch((sec / 10) + '0', LINE2(9));
                    clcd_putch((sec % 10) + '0', LINE2(10));
                }
                else
                {
                    clcd_putch(sec + '0', LINE2(10));
                    clcd_putch(' ', LINE2(9));
                }

                clcd_print(" sec", LINE2(11));
            }

            attempts_rem = 3;
        }
        else
        {
            clcd_print(" Wrong Password ", LINE1(0));

            clcd_putch(attempts_rem + '0', LINE2(0));

            clcd_print(" Attempt Remain", LINE2(1));

            __delay_ms(2000);
        }

        clear_display();

        clcd_print(" Enter Password ", LINE1(0));

        return_time = 3;

        clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);

        return RESET_NOTHING;
    }

    return RESET_NOTHING;
}

/* Return valid log count */

unsigned char get_log_count(void)
{
    return log_count;
}

/* Read EEPROM log record */

unsigned char get_log_record(unsigned char index, char *record)
{
    unsigned char addr;
    unsigned char physical_index;
    unsigned char i;

    if (index >= log_count)
    {
        return 0;
    }

    if (log_count < MAX_LOGS)
    {
        physical_index = index;
    }
    else
    {
        physical_index = (pos + index) % MAX_LOGS;
    }

    addr = physical_index * LOG_SIZE;

    for (i = 0; i < LOG_SIZE; i++)
    {
        record[i] = read_external_eeprom(addr + i);
    }

    record[LOG_SIZE] = '\0';

    return 1;
}

/* Clear EEPROM logs */

void clear_logs(void)
{
    unsigned char i;

    for (i = 0; i < (MAX_LOGS * LOG_SIZE); i++)
    {
        write_external_eeprom(i, 0xFF);
    }

    pos = 0;
    log_count = 0;
}