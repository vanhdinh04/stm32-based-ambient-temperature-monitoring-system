# STM32-Based Ambient Temperature Monitoring System

An STM32F103C8T6 prototype that measures ambient temperature with an LM35 sensor, displays temperature and time on an LCD, and indicates temperature thresholds with an RGB LED. A serial terminal can set the clock and request the current system status.

The firmware was developed with STM32CubeMX, the STM32 HAL, FreeRTOS, and Keil µVision. The project uses USART3 for its PC connection and an internal STM32 RTC for timekeeping.

## Project Overview

- Reads the LM35 output on ADC1 channel 4 (PA4) and converts it using the sensor's nominal output of 10 mV/°C.
- Shows the current temperature and RTC time on a 16×2 LCD connected through a PCF8574 I²C adapter.
- Uses FreeRTOS tasks for sensor sampling, display updates, threshold checks, and UART command handling.
- Drives a common-cathode RGB LED and sends a UART warning when the high-temperature threshold is reached.

## System Architecture

```mermaid
flowchart LR
    LM35[LM35 sensor] -->|PA4 / ADC1| Measure[MeasureTemp task]
    Measure --> Shared[(g_temperature)]
    Shared --> Display[DisplayLCD task]
    Display --> LCD[LCD1602 / PCF8574]
    Display --> UARTOut[USART3 temperature output]
    Shared --> Warning[WarningTask]
    Warning --> RGB[RGB LED]
    PC[Serial terminal] <--> USART[USART3 / 115200 baud]
    USART --> ISR[UART receive interrupt and buffer]
    ISR --> Setup[SetupTimeTask]
    Setup --> RTC[Internal RTC]
```

## Firmware

The application code is included in the repository. These files provide the main entry points for understanding the firmware:

| File | Responsibility |
| --- | --- |
| [`Core/Src/main.c`](Core/Src/main.c) | Initializes the MCU and peripherals, converts the LM35 ADC reading, and collects UART command bytes in the receive interrupt. |
| [`Core/Src/freertos.c`](Core/Src/freertos.c) | Defines the FreeRTOS tasks for measurement, display and serial output, temperature warnings, and command processing. |
| [`Core/Src/lcd_i2c.c`](Core/Src/lcd_i2c.c) | Sends display commands and data to the LCD through the PCF8574 adapter. |
| [`MDK-ARM/global_vars.c`](MDK-ARM/global_vars.c) | Defines shared temperature and UART receive-buffer variables. |
| [`DoAn2.ioc`](DoAn2.ioc) | Stores the STM32CubeMX pin and peripheral configuration. |

The three periodic application tasks run at these intervals:

| Task | Interval | Function |
| --- | ---: | --- |
| `Measure_Temp` | 400 ms | Reads and updates the shared temperature value. |
| `Display_LCD` | 50 ms | Refreshes the LCD and sends temperature readings over UART. |
| `Warning_Task` | 200 ms | Updates the RGB LED and checks the high-temperature threshold. |

`Setup_Time_Task` waits for a complete UART command and then processes it.

### Temperature thresholds

| Temperature | LED indication | UART warning behavior |
| --- | --- | --- |
| Below 30 °C | Green | No warning |
| 30 °C to below 40 °C | Yellow | No warning |
| 40 °C or above | Red | One warning attempt; re-armed after the reading falls below 38 °C |

These ranges follow the active FreeRTOS implementation in `Core/Src/freertos.c`. The supplied RGB flowchart uses `30 < T < 40`, which differs from the firmware at exactly 30 °C.

## Hardware

- STM32F103C8T6 development board (Blue Pill)
- LM35 temperature sensor
- 16×2 LCD with PCF8574 I²C backpack
- Common-cathode RGB LED and three 220 Ω current-limiting resistors
- CP2102 USB-to-TTL serial adapter
- ST-LINK V2 for programming and debugging over SWD

### Wiring

| Peripheral | Connection | Notes |
| --- | --- | --- |
| LM35 | VCC → 5 V; OUT → PA4 / ADC1_IN4; GND → GND | The firmware assumes the nominal LM35 scale of 10 mV/°C. |
| LCD1602 / PCF8574 | VCC → 5 V; GND → GND; SCL → PB6; SDA → PB7 | The I²C address is configured in `Core/Src/lcd_i2c.c`. |
| RGB LED | Red → PA5; Green → PA6; Blue → PA7 | Use one 220 Ω resistor in series with each color. Connect the common cathode to GND. |
| CP2102 UART | Adapter TX → PB11 / USART3_RX; adapter RX → PB10 / USART3_TX; GND → GND | Configure 115200 baud, 8 data bits, no parity, 1 stop bit, and no flow control. Use 3.3 V UART logic. |
| ST-LINK V2 | SWDIO → PA13; SWCLK → PA14; GND → GND | Connect the target-voltage reference as required by the programmer. |

The following diagrams are from the supplied project materials. Confirm board and module pin labels before applying power.

![Peripheral wiring diagram](docs/images/peripheral_wiring.jpg)

![Circuit schematic](docs/images/circuit_schematic.jpg)

![STM32F103C8T6 pin configuration](docs/images/stm32f103c8t6_pinout.jpg)

## Build and Flash

### Requirements

- Keil MDK-ARM / µVision 5 with STM32F1 device support installed
- STM32CubeMX, if you need to inspect or change the `.ioc` configuration
- ST-LINK V2 or a compatible SWD programmer

### Keil µVision

1. Open [`MDK-ARM/DoAn2.uvprojx`](MDK-ARM/DoAn2.uvprojx) in Keil µVision.
2. Select ST-LINK as the debugger and use the SWD interface.
3. Build the project, connect the programmer to the board, and download the firmware.

To inspect the MCU pin and peripheral configuration, open [`DoAn2.ioc`](DoAn2.ioc) in STM32CubeMX. Generated build output and local Keil user settings are excluded from the repository.

## UART Interface

Open the CP2102 serial port using **115200 baud, 8-N-1**, with flow control disabled. Commands may end with either CR or LF; pressing Enter in a terminal is sufficient.

| Command | Description |
| --- | --- |
| `T:HH:MM:SS` | Sets the RTC time. Example: `T:23:37:00`. |
| `STATUS` | Returns the current temperature and RTC time. |

Example response to the time-setting command:

```text
OK: Da cai gio 23:37:00
```

The firmware initializes the RTC to `00:00:00` and 1 January 2000 during startup. The `T:HH:MM:SS` command changes the time only, so the clock must be set again after restarting the board. The RTC uses the MCU's internal low-speed clock; the project report notes limited timekeeping accuracy. Some UART response text remains Vietnamese in this firmware version.

## Demonstration Results

The supplied captures document the system's operation:

- One UART capture shows readings around 24.4–24.7 °C.
- An LCD capture displays 26.0 °C and the current RTC time.
- A terminal capture shows the `T:23:37:00` command being accepted and acknowledged.
- The project report describes the sensor, LCD, UART connection, and threshold LED behavior as operating during the demonstration.

These are example observations from separate captures. They do not establish calibrated temperature accuracy or results from a repeated statistical test. The report also records temperature fluctuation, limited RTC accuracy, occasional unexpected LCD characters, and loose wiring as issues observed during testing.

![Prototype demonstration](docs/images/system_prototype.jpg)

![LCD temperature display](docs/images/lcd_temperature_display.jpg)

![UART temperature output](docs/images/uart_temperature_output.jpg)

![UART time-setting command](docs/images/uart_set_time_command.jpg)

## Repository Contents

- `Core/` — application code, peripheral configuration, and project headers
- `Drivers/` — STM32 HAL and CMSIS files used by the project
- `Middlewares/Third_Party/FreeRTOS/Source/` — FreeRTOS kernel and CMSIS-RTOS wrapper
- `MDK-ARM/` — Keil µVision project and startup files
- `DoAn2.ioc` and `.mxproject` — STM32CubeMX project configuration
- `docs/images/` — wiring, schematic, flowchart, and demonstration images

The academic report is not included. Existing firmware comments and diagram labels retain much of their original Vietnamese wording.

### Reference Diagrams

![FreeRTOS task model](docs/images/freertos_task_model.jpg)

<details>
<summary>Peripheral flowcharts</summary>

![LM35 measurement flowchart](docs/images/lm35_flowchart.jpg)

![LCD1602 flowchart](docs/images/lcd1602_flowchart.jpg)

![RGB LED threshold flowchart](docs/images/rgb_led_flowchart.jpg)

![UART flowchart](docs/images/uart_flowchart.jpg)

</details>

## License

No project-level license was supplied. Add a license if you intend to grant others permission to reuse the project. Original third-party notices are retained with the STM32 HAL, CMSIS, and FreeRTOS source files.
