#include <xc.h>
#include <string.h>
#include "cbb.h"
#include "digital_keypad.h"
#include "timers.h"
#include "ds1307.h"
#include "clcd.h"
#include "i2c.h"
#include "external_eeprom.h"
#include "adc.h"
#include "uart.h"

#ifndef _XTAL_FREQ
#define _XTAL_FREQ 20000000UL
#endif

#pragma config WDTE = OFF

void init_uart(unsigned long baud);
void uart_putchar(unsigned char data);
void uart_puts(const char *s);

const char *menu_items[] =
{
    "View Log",
    "Clear Log",
    "Download Log",
    "Set Time",
    "Change Password"
};

/* Global initialization */

void init_config(void)
{
    init_i2c(100000);
    init_adc();
    init_clcd();
    init_digital_keypad();
    init_ds1307();
    init_timer2();
    init_uart(9600);

    PEIE = 1;
    GIE = 1;
}

/* Convert decimal to BCD */

static unsigned char decimal_to_bcd(unsigned char value)
{
    return (unsigned char)(((value / 10U) << 4) |
                       (value % 10U));
}

/* Convert BCD to decimal */

static unsigned char bcd_to_decimal(unsigned char value)
{
    return ((value >> 4) * 10) + (value & 0x0F);
}

/* Display main menu */

static void display_menu(unsigned char position)
{
    clear_display();

    clcd_putch('>', LINE1(0));
    clcd_print(menu_items[position], LINE1(2));

    if (position < 4)
    {
        clcd_putch(' ', LINE2(0));
        clcd_print(menu_items[position + 1], LINE2(2));
    }
    else
    {
        clcd_print("                ", LINE2(0));
    }
}

/* Display log */

static void display_log(unsigned char index)
{
    char record[11];

    if (get_log_record(index, record))
    {
        clcd_print("TIME    EV  SP", LINE1(0));

        clcd_putch(record[0], LINE2(0));
        clcd_putch(record[1], LINE2(1));
        clcd_putch(':', LINE2(2));

        clcd_putch(record[2], LINE2(3));
        clcd_putch(record[3], LINE2(4));
        clcd_putch(':', LINE2(5));

        clcd_putch(record[4], LINE2(6));
        clcd_putch(record[5], LINE2(7));

        clcd_putch(record[6], LINE2(9));
        clcd_putch(record[7], LINE2(10));

        clcd_putch(record[8], LINE2(13));
        clcd_putch(record[9], LINE2(14));
    }
}

/* Display and edit RTC time */

static void display_set_time(unsigned char hour,
                             unsigned char minute,
                             unsigned char second,
                             unsigned char field)
{
    clcd_print("SET TIME", LINE1(0));

    clcd_putch((hour / 10) + '0', LINE2(3));
    clcd_putch((hour % 10) + '0', LINE2(4));

    clcd_putch(':', LINE2(5));

    clcd_putch((minute / 10) + '0', LINE2(6));
    clcd_putch((minute % 10) + '0', LINE2(7));

    clcd_putch(':', LINE2(8));

    clcd_putch((second / 10) + '0', LINE2(9));
    clcd_putch((second % 10) + '0', LINE2(10));

    /* Cursor indication */

    if (field == 0)
    {
        clcd_putch('^', LINE2(3));
    }
    else if (field == 1)
    {
        clcd_putch('^', LINE2(6));
    }
    else
    {
        clcd_putch('^', LINE2(9));
    }
}

/* Download logs through UART */

static void download_logs(void)
{
    unsigned char count;
    unsigned char i;

    char record[11];

    count = get_log_count();

    puts("\r\n");
    puts("===== CAR BLACK BOX LOG =====\r\n");
    puts("TIME       EVENT  SPEED\r\n");

    if (count == 0)
    {
        puts("NO LOGS FOUND\r\n");
    }
    else
    {
        for (i = 0; i < count; i++)
        {
            if (get_log_record(i, record))
            {
                /* HH:MM:SS */

                putchar(record[0]);
                putchar(record[1]);
                putchar(':');

                putchar(record[2]);
                putchar(record[3]);
                putchar(':');

                putchar(record[4]);
                putchar(record[5]);

                puts("   ");

                /* Event */

                putchar(record[6]);
                putchar(record[7]);

                puts("     ");

                /* Speed */

                putchar(record[8]);
                putchar(record[9]);

                puts("\r\n");
            }
        }
    }

    puts("==============================\r\n");
    puts("DOWNLOAD COMPLETE\r\n\r\n");
}

/* Main program */

void main(void)
{
    unsigned char key;
    unsigned char gr = 0;

    unsigned char screen_flag = DASHBOARD_SCREEN;
    unsigned char reset_flag = RESET_NOTHING;

    unsigned char menu_pos = 0;
    unsigned char log_index = 0;
    unsigned char log_count = 0;

    unsigned char menu_refresh = 1;

    unsigned char hour = 0;
    unsigned char minute = 0;
    unsigned char second = 0;
    unsigned char time_field = 0;
    unsigned char time_initialized = 0;

    unsigned char pwd_index = 0;
    unsigned char pwd_phase = 0;

    unsigned char download_flag = 0;

    unsigned int speed;

    char new_password[5];
    char confirm_password[5];

    char *gear[] = {"G1", "G2", "G3", "G4", "GN", "GR"};

    char event[3] = "ON";

    init_config();

    while (1)
    {
        speed = read_adc(CHANNEL0);

        if (speed > 99)
        {
            speed = 99;
        }

        key = read_digital_keypad(STATE);

        switch (screen_flag)
        {
            /* DASHBOARD SCREEN */

            case DASHBOARD_SCREEN:

                if (key == SW1)
                {
                    if (gr > 0)
                    {
                        gr--;
                    }

                    strcpy(event, gear[gr]);
                    log_car_event(event, speed);
                }
                else if (key == SW2)
                {
                    if (gr < 5)
                    {
                        gr++;
                    }

                    strcpy(event, gear[gr]);
                    log_car_event(event, speed);
                }
                else if (key == SW3)
                {
                    strcpy(event, "C ");
                    log_car_event(event, speed);
                }
                else if (key == SW4 || key == SW5)
                {
                    screen_flag = PASSWORD_SCREEN;

                    clear_display();

                    clcd_print(" Enter Password ", LINE1(0));

                    clcd_write(DISP_ON_AND_CURSOR_ON, INST_MODE);

                    reset_flag = RESET_PASSWORD;

                    break;
                }

                display_dashboard(event, speed);

                break;

            /* PASSWORD SCREEN */

            case PASSWORD_SCREEN:

                {
                    unsigned char password_status;

                    password_status = check_password(key, reset_flag);

                    reset_flag = RESET_NOTHING;

                    if (password_status == RETURN_BACK)
                    {
                        screen_flag = DASHBOARD_SCREEN;

                        clear_display();

                        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
                    }
                    else if (password_status == LOGIN_SUCCESS)
                    {
                        clear_display();

                        clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);

                        clcd_print(" LOGIN SUCCESS ", LINE1(0));

                        __delay_ms(2000);

                        screen_flag = MAIN_MENU_SCREEN;

                        menu_pos = 0;
                        menu_refresh = 1;

                        clear_display();
                    }
                }

                break;

            /* MAIN MENU SCREEN */

            case MAIN_MENU_SCREEN:

                if (menu_refresh)
                {
                    display_menu(menu_pos);
                    menu_refresh = 0;
                }

                /* Move up */

                if (key == SW1)
                {
                    if (menu_pos > 0)
                    {
                        menu_pos--;
                    }
                    else
                    {
                        menu_pos = 4;
                    }

                    menu_refresh = 1;
                }

                /* Move down */

                else if (key == SW2)
                {
                    menu_pos++;

                    if (menu_pos >= 5)
                    {
                        menu_pos = 0;
                    }

                    menu_refresh = 1;
                }

                /* Select */

                else if (key == SW4)
                {
                    clear_display();

                    switch (menu_pos)
                    {
                        case 0:

                            screen_flag = VIEW_LOG_SCREEN;
                            log_index = 0;

                            break;

                        case 1:

                            screen_flag = CLEAR_LOG_SCREEN;

                            break;

                        case 2:

                            screen_flag = DOWNLOAD_LOG_SCREEN;
                            download_flag = 0;

                            break;

                        case 3:

                            screen_flag = SET_TIME_SCREEN;
                            time_initialized = 0;

                            break;

                        case 4:

                            screen_flag = CHANGE_PASSWORD_SCREEN;

                            pwd_index = 0;
                            pwd_phase = 0;

                            break;
                    }
                }

                /* Back to dashboard */

                else if (key == SW5)
                {
                    screen_flag = DASHBOARD_SCREEN;

                    clear_display();
                }

                break;

            /* VIEW LOG SCREEN */

            case VIEW_LOG_SCREEN:

                log_count = get_log_count();

                if (log_count == 0)
                {
                    clcd_print(" NO LOGS FOUND ", LINE1(0));
                    clcd_print("                ", LINE2(0));
                }
                else
                {
                    if (log_index >= log_count)
                    {
                        log_index = 0;
                    }

                    display_log(log_index);
                }

                /* Previous log */

                if (key == SW1 && log_count > 0)
                {
                    if (log_index > 0)
                    {
                        log_index--;
                    }
                    else
                    {
                        log_index = log_count - 1;
                    }
                }

                /* Next log */

                else if (key == SW2 && log_count > 0)
                {
                    log_index++;

                    if (log_index >= log_count)
                    {
                        log_index = 0;
                    }
                }

                /* Back to menu */

                else if (key == SW4 || key == SW5)
                {
                    screen_flag = MAIN_MENU_SCREEN;

                    menu_refresh = 1;

                    clear_display();
                }

                break;

            /* CLEAR LOG SCREEN */

            case CLEAR_LOG_SCREEN:

                clcd_print("CLEAR ALL LOGS?", LINE1(0));
                clcd_print("SW4:YES SW5:BACK", LINE2(0));

                if (key == SW4)
                {
                    clear_logs();

                    clear_display();

                    clcd_print(" LOGS CLEARED ", LINE1(0));

                    __delay_ms(1500);

                    screen_flag = MAIN_MENU_SCREEN;

                    menu_refresh = 1;

                    clear_display();
                }
                else if (key == SW5)
                {
                    screen_flag = MAIN_MENU_SCREEN;

                    menu_refresh = 1;

                    clear_display();
                }

                break;

            /* DOWNLOAD LOG SCREEN */

            case DOWNLOAD_LOG_SCREEN:

                if (download_flag == 0)
                {
                    clear_display();

                    clcd_print("DOWNLOADING...", LINE1(0));
                    clcd_print("PLEASE WAIT", LINE2(0));

                    download_logs();

                    clear_display();

                    clcd_print("DOWNLOAD DONE", LINE1(0));
                    clcd_print("SW5: BACK", LINE2(0));

                    download_flag = 1;
                }

                if (key == SW5)
                {
                    screen_flag = MAIN_MENU_SCREEN;

                    menu_refresh = 1;

                    clear_display();
                }

                break;

            /* SET TIME SCREEN */

            case SET_TIME_SCREEN:

                if (time_initialized == 0)
                {
                    hour = bcd_to_decimal(
                        read_ds1307(HOUR_ADDR) & 0x3F);

                    minute = bcd_to_decimal(
                        read_ds1307(MIN_ADDR) & 0x7F);

                    second = bcd_to_decimal(
                        read_ds1307(SEC_ADDR) & 0x7F);

                    time_field = 0;

                    time_initialized = 1;

                    clear_display();
                }

                display_set_time(hour, minute, second, time_field);

                /* Increase */

                if (key == SW1)
                {
                    if (time_field == 0)
                    {
                        hour++;

                        if (hour >= 24)
                            hour = 0;
                    }
                    else if (time_field == 1)
                    {
                        minute++;

                        if (minute >= 60)
                            minute = 0;
                    }
                    else
                    {
                        second++;

                        if (second >= 60)
                            second = 0;
                    }
                }

                /* Decrease */

                else if (key == SW2)
                {
                    if (time_field == 0)
                    {
                        if (hour == 0)
                            hour = 23;
                        else
                            hour--;
                    }
                    else if (time_field == 1)
                    {
                        if (minute == 0)
                            minute = 59;
                        else
                            minute--;
                    }
                    else
                    {
                        if (second == 0)
                            second = 59;
                        else
                            second--;
                    }
                }

                /* Next field / Save */

                else if (key == SW4)
                {
                    time_field++;

                    if (time_field >= 3)
                    {
                        write_ds1307(HOUR_ADDR,
                                     decimal_to_bcd(hour));

                        write_ds1307(MIN_ADDR,
                                     decimal_to_bcd(minute));

                        write_ds1307(SEC_ADDR,
                                     decimal_to_bcd(second));

                        clear_display();

                        clcd_print(" TIME SAVED ", LINE1(0));

                        __delay_ms(1000);

                        screen_flag = MAIN_MENU_SCREEN;

                        menu_refresh = 1;

                        time_initialized = 0;

                        clear_display();
                    }
                }

                /* Cancel */

                else if (key == SW5)
                {
                    screen_flag = MAIN_MENU_SCREEN;

                    menu_refresh = 1;

                    time_initialized = 0;

                    clear_display();
                }

                break;

            /* CHANGE PASSWORD SCREEN */

            case CHANGE_PASSWORD_SCREEN:

                if (pwd_phase == 0)
                {
                    clcd_print(" NEW PASSWORD ", LINE1(0));
                }
                else
                {
                    clcd_print(" CONFIRM PASS ", LINE1(0));
                }

                /* Enter 0 using SW4 */

                if (key == SW4 && pwd_index < 4)
                {
                    if (pwd_phase == 0)
                    {
                        new_password[pwd_index] = '0';
                    }
                    else
                    {
                        confirm_password[pwd_index] = '0';
                    }

                    clcd_putch('*', LINE2(6 + pwd_index));

                    pwd_index++;
                }

                /* Enter 1 using SW5 */

                else if (key == SW5 && pwd_index < 4)
                {
                    if (pwd_phase == 0)
                    {
                        new_password[pwd_index] = '1';
                    }
                    else
                    {
                        confirm_password[pwd_index] = '1';
                    }

                    clcd_putch('*', LINE2(6 + pwd_index));

                    pwd_index++;
                }

                /* Four digits entered */

                if (pwd_index == 4)
                {
                    if (pwd_phase == 0)
                    {
                        new_password[4] = '\0';

                        pwd_phase = 1;
                        pwd_index = 0;

                        clear_display();
                    }
                    else
                    {
                        confirm_password[4] = '\0';

                        if (strcmp(new_password,
                                   confirm_password) == 0)
                        {
                            save_password(new_password);

                            clear_display();

                            clcd_print(" PASSWORD ", LINE1(0));
                            clcd_print(" CHANGED ", LINE2(0));

                            __delay_ms(1500);
                        }
                        else
                        {
                            clear_display();

                            clcd_print(" PASSWORD ", LINE1(0));
                            clcd_print(" MISMATCH ", LINE2(0));

                            __delay_ms(1500);
                        }

                        screen_flag = MAIN_MENU_SCREEN;

                        menu_refresh = 1;

                        pwd_index = 0;
                        pwd_phase = 0;

                        clear_display();
                    }
                }

                break;

            default:

                screen_flag = DASHBOARD_SCREEN;

                reset_flag = RESET_NOTHING;

                clear_display();

                break;
        }
    }
}
