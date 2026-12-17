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
| INT1 | D2 | PA10 | Data-ready interrupt (EXTI, rising edge) |

The IMU's own 3V3 pin is left unconnected, and power goes in through VIN.

PA5 is also the on-board LD2 LED. SPI1 owns PA5 as the clock line, so the LED code is disabled in this project.

## Configuration

- System clock: 84 MHz from HSI via PLL
- SPI1: full-duplex master, 8-bit, MSB first, mode 0 (CPOL low, CPHA 1st edge), software NSS, prescaler 256 (about 330 kbit/s)
- USART2: 115200 baud, 8N1, ST-LINK virtual COM port
- TIM2: periodic interrupt
- PA10: external interrupt, rising edge, connected to the IMU's INT1
- IMU: accelerometer and gyro at 104 Hz output rate, 2 g and 245 dps full scale

## Status

- [x] Toolchain set up, project builds with 0 errors
- [x] LED blink on the Nucleo, flashed and debugged over SWD
- [x] UART output to the PC through the ST-LINK virtual COM port
- [x] SPI1 configured and driver skeleton written (register read/write, init, burst read)
- [x] SPI peripheral verified with a MOSI-to-MISO loopback
- [x] SPI driver for the LSM6DS3: WHO_AM_I check, then accelerometer and gyro data
- [x] Data-ready interrupt on INT1
- [x] Logic analyzer capture of an SPI transaction, compared with the code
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

**WHO_AM_I.** With the IMU wired, writing `0x40` to CTRL1_XL and reading it back returns `0x40`, and WHO_AM_I (`0x0F`) reads a steady `0x69`, the expected ID for the LSM6DS3.

The first WHO_AM_I read after a Nucleo reset can return `0x00`, and the next read succeeds. Startup retries up to 5 times and prints the result:

```
WHO_AM_I = 0x69 after 2 tries
```

**Live readings, board flat and stationary.** Streaming over UART, one line per 10 samples:

```
t=116 n=10 A 49 8 -978 G 1820 -4200 -358
```

- Accelerometer Z is about -978 mg, which is gravity. The sign is negative because the IMU is mounted with its Z axis pointing down. X and Y are small and match a slight tilt of the breadboard.
- Gyro readings are steady at about 1.9, -4.3, and -0.3 degrees per second. That is the zero-rate offset of the sensor while it is stationary.

**Data-ready interrupt (INT1 on PA10).** The sample counter `n` advances by exactly 10 on every printed line, and the timestamp `t` advances by about 99 ms per line. That is about 100 samples per second with no missed samples.

**Logic analyzer (Saleae Logic, PulseView, 4 MHz, SPI decoder in mode 0).** SCK idles low, and the clock runs at about 330 kbit/s, matching the firmware configuration.

- WHO_AM_I read: MOSI `8F 00`, MISO `FF 69`.
- Burst read: MOSI `A2` followed by twelve `00` bytes, MISO `FF CE 00 16 FE E5 FF 00 03 A3 00 A8 C1`. The six little-endian 16-bit values decode as follows, and they match the UART output:

| Value | Bytes | Raw count | Converted |
|---|---|---|---|
| Gyro X | `CE 00` | 206 | about 1802 mdps |
| Gyro Y | `16 FE` | -490 | about -4287 mdps |
| Gyro Z | `E5 FF` | -27 | about -236 mdps |
| Accel X | `00 03` | 768 | about 47 mg |
| Accel Y | `A3 00` | 163 | about 10 mg |
| Accel Z | `A8 C1` | -15960 | about -974 mg |

INT1 goes high before CS falls and drops again when the output registers have been read.

![WHO_AM_I capture](docs/whoami_capture.png)
![Burst read capture](docs/burstread_capture.png)

## Driver overview

- `imu_read_reg(reg)`: sets the top address bit (`reg | 0x80`) and clocks out one data byte.
- `imu_write_reg(reg, val)`: clears the top address bit and writes one byte.
- `imu_init()`: sets accelerometer and gyro to 104 Hz output rate, lowest full-scale range.
- `imu_read_raw(&data)`: reads all 12 output bytes in one burst starting at the gyro registers (`0x22`) and assembles six signed 16-bit values.

Chip select is a GPIO held low for the whole transaction.

In main.c, the INT1 interrupt only sets a flag, and the main loop does the SPI read. Raw counts are converted with integer math (0.061 mg per count for the accelerometer and 8.75 mdps per count for the gyro), which avoids floating-point printf with the nano C library.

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

- The first IMU read after a reset can fail, so startup retries the WHO_AM_I check up to 5 times before continuing.
- The board's LED2 setting is turned off in CubeMX (Bsp settings). If regenerating restores BSP_LED_Init(LED2), comment it out so it does not reconfigure PA5.
- Custom code lives inside USER CODE blocks or in separate files so regeneration does not overwrite it.
- Check register values (output data rate, full-scale bits, and sensitivities) against the LSM6DS3 datasheet.
