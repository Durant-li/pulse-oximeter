# STM32/CPLD Pulse Oximeter Project Snapshot

This repository preserves the useful, publishable artifacts from an academic
team project that built a pulse-oximeter signal chain around an STM32, an
RS-485 link, and a CPLD-driven display. It is a curated snapshot rather than a
complete buildable release.

The repository is organized to help a reviewer or AI agent understand what the
available artifacts actually demonstrate. Course handouts, assessment answers,
personal reports, duplicated vendor manuals, and documents containing student
identifiers are intentionally excluded.

## System at a glance

```mermaid
flowchart LR
    A[Red and IR LEDs] --> B[Photodiode and TIA]
    B --> C[Signal conditioning]
    C --> D[STM32 ADC: DC and AC+DC channels]
    D --> E[AC/DC ratio and SpO2 estimate]
    D --> F[IR sample buffer and FFT heart-rate module]
    E --> G[SSD1306 OLED]
    F --> G
    D --> H[UART / RS-485 path]
    H --> I[CPLD UART receiver]
    I --> J[External display logic]
```

The available firmware configures two PWM timers for the red/IR acquisition
windows, scans two ADC channels, separates red and IR samples, estimates SpO2,
passes an IR frame to an external heart-rate/FFT module, and updates an SSD1306
OLED. UART2 is configured at 115200 baud for serial output/debugging.

The available Verilog implements the receive-side UART state machine used in
the CPLD path. The stripboard layouts record three analog-board revisions and
one RS-485 board design.

## What the source code demonstrates

### STM32 firmware

[`stm32/Core/Src/main.c`](stm32/Core/Src/main.c) contains:

- STM32 HAL initialization for GPIO, ADC1, I2C1, TIM1, TIM2, and USART2;
- paired PWM timing windows for red and infrared LED acquisition;
- two-channel ADC scanning for a DC/TIA signal and an amplified PPG signal;
- separate 128-sample red and IR buffers;
- AC and DC extraction and the ratio-of-ratios calculation;
- the project calibration `SpO2 = 115 - 25R`, clamped to the display range;
- a 256-sample IR frame passed to `PPG_CalcHeartRate`;
- SSD1306 screens for initialization, finger guidance, SpO2, and heart rate;
- a UART-backed `_write` implementation for diagnostics.

### CPLD / UART receiver

[`cpld/rtl/aaa_uart_receiver.v`](cpld/rtl/aaa_uart_receiver.v) contains:

- a two-register RX synchronizer and falling-edge start detection;
- `IDLE`, `START_CHK`, `WAIT_MID`, `SAMPLE`, `STOP_BIT`, and `DONE` states;
- start-bit confirmation, eight data-bit samples, and stop-bit timing;
- LSB-first reconstruction in an 8-bit shift register;
- one-cycle `shift_en` and `data_valid` output pulses.

The module is preserved with its original name, `aaa`, because no complete
Quartus project or top-level integration file was available to validate a safe
interface rename.

### Hardware layouts

[`hardware/diylc`](hardware/diylc) contains source files for DIY Layout Creator:

- `analog-board-rev1.diy`, `analog-board-rev2.diy`, and
  `analog-board-rev3.diy` - progressive stripboard layouts for the analog/LED
  circuitry;
- `rs485-board.diy` - the RS-485 interface stripboard layout.

These are editable design sources, not merely screenshots.

## Repository map

```text
pulse-oximeter/
|-- README.md
|-- docs/
|   |-- architecture.md
|   `-- ai-agent-context.md
|-- stm32/
|   |-- README.md
|   `-- Core/Src/main.c
|-- cpld/
|   |-- README.md
|   `-- rtl/aaa_uart_receiver.v
`-- hardware/
    |-- README.md
    `-- diylc/*.diy
```

## Build status and missing dependencies

This snapshot cannot be rebuilt as-is. The original complete STM32CubeIDE and
Quartus projects were not present in the supplied archive.

For an STM32 build, the repository still needs:

- the CubeMX `.ioc` file and generated project metadata;
- `Core/Inc/main.h`, startup code, linker script, and HAL/CMSIS drivers;
- the `ppg_hr` FFT implementation;
- the SSD1306 and font headers/sources;
- an exact MCU/board selection and pin map.

For a CPLD build, it still needs:

- the system top level and clock divider/baud-tick source;
- the downstream BCD/seven-segment logic;
- pin assignments and Quartus project files;
- a self-checking testbench and known clock/baud configuration.

See [`docs/ai-agent-context.md`](docs/ai-agent-context.md) for evidence and
attribution boundaries, and [`docs/architecture.md`](docs/architecture.md) for
the detailed data flow.

## Important limitations

- This is an educational prototype, not a medically validated device.
- The OLED trace in `OLED_ShowSpO2` is a synthetic demonstration waveform; it
  is not the measured PPG trace.
- `HR_FS` is set to 80 Hz in code while its nearby comment says "about 100 Hz";
  the effective sample rate must be measured before interpreting FFT output.
- The SpO2 equation is a project calibration and is not a substitute for
  device-specific calibration against reference measurements.
- No license is granted by this snapshot. Reuse requires permission from the
  relevant project contributors and third-party library owners.
