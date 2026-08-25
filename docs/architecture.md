# Architecture and Processing Notes

This note describes only behavior supported by the preserved source files. It
separates the implemented data path from the intended but unavailable project
components.

## 1. Acquisition path

The hardware concept uses alternating red and infrared illumination. A
photodiode current is converted by a transimpedance amplifier (TIA) and then
conditioned before entering the STM32 ADC.

The firmware configures ADC1 as a two-rank scan:

1. ADC channel 1 is treated as the TIA/DC measurement (`ADC_A`).
2. ADC channel 2 is treated as the amplified PPG AC+DC measurement (`ADC_B`).

TIM1 and TIM2 generate 50% PWM waveforms. The main loop reads the TIM1 counter
and treats the two halves of its period as the IR and red acquisition windows.
This mapping is explicitly described as hardware-dependent in the source.

## 2. Red/IR buffering and SpO2 estimate

Each optical channel has a 128-sample DC buffer and a 128-sample AC+DC buffer.
After both channels have accumulated a frame, the firmware computes:

```text
DC = mean(samples)
AC = (maximum(samples) - minimum(samples)) / 2
R  = (red_AC / red_DC) / (ir_AC / ir_DC)
SpO2 = 115 - 25R
```

The displayed value is clamped to 0-99.9%. A separate `ir_AC / ir_DC`
threshold is used as a simple finger-stability indicator.

This peak-to-peak estimator is computationally small, but it is sensitive to
motion and outliers. The available source does not implement a calibrated
medical algorithm, motion-artifact rejection, or quality scoring beyond the
single stability threshold.

## 3. Heart-rate path

IR PPG samples are copied into a 256-element floating-point frame. When full,
the frame is sent to:

```c
PPG_CalcHeartRate(ir_hr_buf, &hr_smooth, &snr_db)
```

The external `ppg_hr` implementation is not present, so the exact detrending,
windowing, FFT-bin search, interpolation, smoothing, and SNR method cannot be
verified from this snapshot. The returned smoothed heart rate is accepted only
within 40-180 bpm.

## 4. OLED and diagnostics

An SSD1306 display connected through I2C shows the SpO2 and heart-rate values.
The screen refresh is limited to once every 200 ms after a new SpO2 frame is
ready. The code displays a finger-position prompt when the stability threshold
is not met.

The lower OLED trace is intentionally generated from a fixed 40-point demo
array. It visually animates when a signal is considered valid but does not plot
the acquired PPG samples.

USART2 is configured for 115200 baud, 8 data bits, no parity, and one stop bit.
`_write` forwards standard output to UART2 for optional debug logging.

## 5. RS-485 and CPLD path

The intended system uses the STM32 serial stream through an RS-485 transceiver
to a CPLD/display board. The preserved Verilog is a UART receiver driven by an
external oversampling clock:

1. synchronize the asynchronous RX input;
2. detect the idle-high to start-low transition;
3. confirm the low start bit;
4. align sampling near the bit center;
5. sample eight data bits at eight clock ticks per bit;
6. wait one stop-bit interval;
7. publish `data_out` and pulse `data_valid`.

The shift operation `{rx_d1, shift_reg[7:1]}` reconstructs an LSB-first UART
byte after eight samples.

No clock divider, RS-485 direction-control logic, top-level integration,
BCD conversion, seven-segment driver, or CPLD pin constraints are present.

## 6. Parameters requiring verification

| Parameter | Value in source | Verification needed |
|---|---:|---|
| Red/IR buffer length | 128 samples | Confirm frame time and update rate |
| Heart-rate frame | 256 samples | Confirm latency and FFT resolution |
| `HR_FS` | 80 Hz | Measure effective IR sample rate |
| OLED refresh interval | 200 ms | Confirm acceptable UI response |
| Finger threshold | `ir_AC / ir_DC >= 0.01` | Tune with recorded data |
| UART2 | 115200, 8N1 | Confirm RS-485/CPLD baud chain |
| UART receiver tick rate | 8 ticks/bit in RTL | Provide matching clock divider |

## 7. Evidence boundaries

The complete schematic, CubeMX configuration, FFT source, display libraries,
Quartus project, test results, oscilloscope captures, and final-device photos
were not present in the source archive. They should not be described as
available repository evidence.
