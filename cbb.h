#ifndef CBB_H
#define CBB_H

#define DASHBOARD_SCREEN        0x01
#define PASSWORD_SCREEN         0x02
#define MAIN_MENU_SCREEN        0x03
#define VIEW_LOG_SCREEN         0x04
#define SET_TIME_SCREEN         0x05
#define CLEAR_LOG_SCREEN        0x06
#define DOWNLOAD_LOG_SCREEN      0x07
#define CHANGE_PASSWORD_SCREEN    0x08

#define RESET_NOTHING            0x00
#define RESET_PASSWORD           0xF1

#define RETURN_BACK              0xAA
#define LOGIN_SUCCESS            0xFF

#define MAX_LOGS               10U
#define LOG_SIZE               10U

/* EEPROM password storage */
#define PASSWORD_ADDRESS          0xF0

void display_dashboard(char event[], unsigned int speed);

void log_car_event(char event[], unsigned int speed);

unsigned char check_password(unsigned char key,unsigned char reset_flag);

unsigned char get_log_count(void);

unsigned char get_log_record(unsigned char index,char *record);

void clear_logs(void);

void save_password(const char *password);

#endif