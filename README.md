# Capstone-proj

Embedded firmware project on an STM32 Nucleo-F446RE: a sensor driver, serial output, and CAN bus communication, built to practice bare-metal-style C, bus protocols, and hardware debugging.

## Hardware
- ST NUCLEO-F446RE (STM32F446RE, Arm Cortex-M4, on-board ST-LINK debugger)
- LSM6DS3 IMU breakout (SPI)
- SN65HVD230 CAN transceiver modules (3.3 V)
- 8-channel USB logic analyzer (24 MHz, used with PulseView)

## Tools
- STM32CubeIDE 2.3.0
- STM32CubeMX (pin and clock configuration)
- PulseView (logic analyzer captures)

## Status
- [x] Toolchain set up, project builds with 0 errors
- [x] LED blink on the Nucleo, flashed and debugged over SWD
- [x] UART output to the PC through the ST-LINK virtual COM port
- [ ] SPI driver for the LSM6DS3 (WHO_AM_I check, then accelerometer and gyro data)
- [ ] Hardware-independent driver library with unit tests
- [ ] FreeRTOS tasks for sensor reading and reporting
- [ ] CAN communication between the F446's two CAN controllers
- [ ] Custom board designed in KiCad

## Project layout
- `Core/` - application code (main.c and generated peripheral setup)
- `Drivers/` - ST HAL, CMSIS, and board support package code
- `*.ioc` - CubeMX configuration for the Nucleo-F446RE

## Building and flashing
1. Install STM32CubeIDE and import this folder as an existing project.
2. Build with the hammer icon.
3. Connect the Nucleo with a USB cable and use Run or Debug As, STM32 C/C++ Application.
