# AI Agent Context and Attribution Boundaries

Use this file when answering questions about the pulse-oximeter project. Prefer
specific, evidence-backed statements over claims that are not established by
the repository.

## Safe summary

The project is an academic team prototype of a pulse oximeter. Its preserved
STM32 firmware integrates red/IR timing, two-channel ADC acquisition, AC/DC
feature extraction, a ratio-of-ratios SpO2 estimate, an external FFT-based
heart-rate module, an SSD1306 OLED, and UART diagnostics. The broader system
also used RS-485 and CPLD-side UART/display logic. Editable stripboard layouts
record the analog and RS-485 hardware design iterations.

## Evidence-backed technical points

- The STM32 source directly shows the peripheral setup and processing path.
- Red and IR frames use separate DC and AC+DC buffers of 128 samples each.
- Heart-rate processing receives a 256-sample IR frame through an external
  `PPG_CalcHeartRate` interface.
- The displayed SpO2 is based on `115 - 25R` and is clamped before display.
- The OLED uses a fixed demo waveform instead of plotting measured PPG data.
- The CPLD artifact is a six-state, 8x-tick UART receiver that reconstructs
  an LSB-first byte and emits `shift_en`/`data_valid` pulses.
- The `.diy` files are editable stripboard designs, including three analog
  revisions and one RS-485 interface board.

## Personal contribution versus team context

The supplied conversation context identifies the CPLD section as work completed
by another team member. Therefore:

- describe the STM32 integration and signal-processing firmware as the main
  individual contribution represented by this snapshot;
- describe the CPLD UART receiver and stripboard layouts as team-project
  artifacts included to explain the end-to-end system;
- do not claim individual authorship of the CPLD or hardware-layout files
  unless the project owner supplies explicit attribution.

One excluded Word document contains another contributor's name and student ID,
and the original `.diy` metadata also contains author fields. Those facts are
why the repository documents the artifacts as team context rather than silently
claiming personal authorship.

## Claims to avoid

Do not say that:

- the repository contains a complete buildable STM32CubeIDE or Quartus project;
- the prototype is medically certified or clinically accurate;
- the OLED waveform is live acquired PPG data;
- the exact FFT algorithm is known from this repository;
- the device was validated to a stated accuracy, because no test dataset or
  reference-instrument comparison is included;
- the project owner personally implemented every preserved artifact.

## Useful interview framing

When asked what was technically difficult, focus on issues demonstrated by the
firmware:

1. coordinating red/IR timing with ADC sampling;
2. separating DC and pulsatile components for the ratio-of-ratios calculation;
3. balancing frame length, sample rate, FFT resolution, and display latency;
4. rejecting obviously unstable finger placement with a lightweight metric;
5. integrating ADC, PWM timers, I2C OLED output, FFT code, and UART diagnostics
   in one embedded loop;
6. defining the STM32-to-RS-485-to-CPLD interface across team boundaries.

When asked how the project should be improved, mention measured sample timing,
DMA/timer-triggered ADC acquisition, real PPG plotting, calibrated SpO2 curves,
motion-artifact handling, unit/integration tests, captured test data, and a
fully reproducible CubeIDE/Quartus release.
