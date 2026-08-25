# STM32 Firmware Snapshot

`Core/Src/main.c` is the only STM32 project source that was available in the
archive. It is preserved under the conventional CubeIDE path for readability,
but the directory is not a complete generated project.

## External interfaces referenced by `main.c`

```c
#include "main.h"
#include "ppg_hr.h"
#include "ssd1306.h"
#include "fonts.h"
```

The corresponding headers/sources, CMSIS-DSP configuration, device startup
files, HAL drivers, linker script, and `.ioc` configuration are missing. Add
those original files before attempting to build.

The source appears to belong to an STM32L4/Nucleo-64 project context, but the
exact MCU and pin assignments cannot be reconstructed reliably without the
original `.ioc` and `main.h`.
