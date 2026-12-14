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

## Wiring (IMU over SPI1)

| IMU pin | Nucleo pin | MCU pin | Function |
|---|---|---|---|
| 3V3 | 3V3 | n/a | Power |
| GND | GND | n/a | Ground |
| SCL | D13 | PA5 | SPI1 SCK |
| SDA | D11 | PA7 | SPI1 MOSI |
| SAO | D12 | PA6 | SPI1 MISO |
| CS | D10 | PB6 | Chip select (GPIO, `IMU_CS`) |
| INT1 | D2 | PA10 | Data-ready interrupt (EXTI, planned) |

PA5 is also the on-board LD2 LED. SPI1 owns PA5 as the clock line, so the LED code is disabled in this project.

## Configuration

- System clock: 84 MHz from HSI via PLL
- SPI1: full-duplex master, 8-bit, MSB first, mode 3 (CPOL high, CPHA 2nd edge), software NSS, prescaler 64 (about 1.3 Mbit/s)
- USART2: 115200 baud, 8N1, ST-LINK virtual COM port
- TIM2: periodic interrupt

## Status

- [x] Toolchain set up, project builds with 0 errors
- [x] LED blink on the Nucleo, flashed and debugged over SWD
- [x] UART output to the PC through the ST-LINK virtual COM port
- [x] SPI1 configured and driver skeleton written (register read/write, init, burst read)
- [x] SPI peripheral verified with a MOSI-to-MISO loopback
- [ ] SPI driver for the LSM6DS3: WHO_AM_I check, then accelerometer and gyro data
- [ ] Data-ready interrupt on INT1
- [ ] Logic analyzer capture of an SPI transaction, compared with the code
- [ ] Hardware-independent driver library with unit tests
- [ ] FreeRTOS tasks for sensor reading and reporting
- [ ] CAN communication between the F446's two CAN controllers
- [ ] Custom board designed in KiCad

## Testing log

**SPI loopback (no IMU attached).** With a jumper between MOSI (D11) and MISO (D12), the board prints:

```
loopback tx=0xA5 rx=0xA5
```

With the jumper removed, MISO floats and the received byte is `0x00`, so the match comes from the wire and not from the code.

## Driver overview

- `imu_read_reg(reg)`: sets the top address bit (`reg | 0x80`) and clocks out one data byte.
- `imu_write_reg(reg, val)`: clears the top address bit and writes one byte.
- `imu_init()`: sets accelerometer and gyro to 104 Hz output rate, lowest full-scale range.
- `imu_read_raw(&data)`: reads all 12 output bytes in one burst starting at the gyro registers (`0x22`) and assembles six signed 16-bit values.

Chip select is a GPIO held low for the whole transaction.

## Project layout

- `Core/` - application code (`main.c`, generated peripheral setup, `imu.c` / `imu.h` driver)
- `Drivers/` - ST HAL, CMSIS, and board support package code
- `*.ioc` - CubeMX configuration for the Nucleo-F446RE

## Building and flashing

1. Install STM32CubeIDE and import this folder as an existing project.
2. Build with the hammer icon.
3. Connect the Nucleo with a USB cable and use Run or Debug As, STM32 C/C++ Application.
4. Open the ST-LINK virtual COM port at 115200 baud and press reset to see startup output.

## Notes

- Regenerating from CubeMX can restore `BSP_LED_Init(LED2)`. Keep it commented out so it does not reconfigure PA5.
- Custom code lives inside `USER CODE` blocks or in separate files so regeneration does not overwrite it.
- Check register values (output data rate and full-scale bits) against the LSM6DS3 datasheet.
