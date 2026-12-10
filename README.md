# Car Black Box System – Embedded C

## Overview

The Car Black Box is an embedded system developed using the PIC16F877A microcontroller. It monitors vehicle events, displays speed information, and records event logs with timestamps.

The system uses Embedded C and various microcontroller peripherals to provide event monitoring, password authentication, and log management.

## Features

- Displays vehicle speed on a Character LCD.
- Monitors gear changes and collision events.
- Records vehicle events with RTC timestamps.
- Stores event logs in external EEPROM.
- Provides password-based authentication.
- Supports viewing and clearing stored logs.
- Allows users to set RTC time.
- Downloads event logs through UART.
- Provides temporary access lockout after repeated incorrect password attempts.

## Technologies Used

- **Programming Language:** Embedded C
- **Microcontroller:** PIC16F877A
- **IDE:** MPLAB X IDE
- **Compiler:** XC8
- **Simulation Tool:** PICSimLab
- **Peripherals:** CLCD, ADC, Digital Keypad, Timer2, UART, I2C, DS1307 RTC, External EEPROM

## Project Structure

```text
Car-Black-Box/
│
├── main.c
├── cbb.c
├── cbb.h
├── adc.c
├── adc.h
├── clcd.c
├── clcd.h
├── digital_keypad.c
├── digital_keypad.h
├── i2c.c
├── i2c.h
├── ds1307.c
├── ds1307.h
├── external_eeprom.c
├── external_eeprom.h
├── timers.c
├── timers.h
├── uart.c
├── uart.h
└── README.md
```

*Adjust the filenames to match your actual MPLAB X project.*

## Working Principle

1. The dashboard displays the current time, vehicle event, and speed.
2. ADC reads the analog input and provides the speed value.
3. Keypad inputs are used to change gears and register events.
4. The DS1307 RTC provides the timestamp.
5. Event details are stored in external EEPROM.
6. Password authentication provides access to the main menu.
7. Users can view, clear, and download stored event logs.
8. UART transfers the event records to a serial terminal.

## Building the Project

1. Open MPLAB X IDE.
2. Open the Car Black Box project.
3. Select the PIC16F877A device.
4. Select the XC8 compiler.
5. Build the project using **Clean and Build Project**.
6. Locate the generated HEX file in:

```text
dist/default/production/
```

## Running in PICSimLab

1. Open PICSimLab.
2. Select the **PICGenios** board with the PIC16F877A configuration, if available in your installed version.
3. Load the generated `.hex` file into the simulator.
4. Start the simulation.
5. Interact with the digital switches to test gear changes, event logging, and password entry.
6. Change the analog input to test speed display.
7. Test the LCD dashboard and menu navigation.
8. Test RTC and EEPROM functionality using the supported simulated peripherals.
9. Use the serial terminal to check UART log downloading at 9600 baud.

**Note:** The exact peripheral setup depends on your PICSimLab version and board configuration. Make sure the RTC, EEPROM, and serial interface are available and configured before testing those features.

## Key Concepts Implemented

- ADC configuration and analog input reading.
- LCD and digital keypad interfacing.
- I2C communication.
- DS1307 RTC interfacing.
- External EEPROM read and write operations.
- Timer2 interrupt handling.
- UART serial communication.
- Password authentication and state-based programming.

## Key Challenges and Learnings

- Configuring ADC to read and display speed values.
- Integrating RTC and EEPROM for timestamped event storage.
- Managing password attempts and temporary access lockout.
- Implementing timer interrupts for countdown operations.
- Debugging I2C communication and peripheral interactions.
- Developing UART functionality to download stored logs.

## Author

Shivaraj Yechhi
