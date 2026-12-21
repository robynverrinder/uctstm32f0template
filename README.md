# UCT STM32F0 Template – STM32F051 LL LCD Driver (HD44780, 4-bit)
### Version 1.0 — October 2025  
Author: Robyn Verrinder  

---
This template has been designed for the University of Cape Town's STM32F0 Development Board and contains a compact driver for **HD44780-compatible character LCDs** on the **STM32F051**, using the **STM32 Low-Layer (LL)** APIs.  
This repository combines a reusable LL driver with a minimal `main.c` that uses **register-level programming** (`stm32f0xx.h`) in line with the **introductory course on embedded systems** at the University of Cape Town.

---

## Contents

- `lcd_ll.h/.c` — 4-bit LCD driver using LL GPIO with precise timing (SysTick based).  
- `clock_config.h/.c` — Configurable 8 MHz HSI or 48 MHz PLL clock setup plus 1 ms SysTick.  
- `main.c` — Minimal demonstration that selects the clock, initialises the LCD, and prints two lines.  
- `main.h` — Small top-level header for register-level work.  

All source files are **Doxygen-ready** and clearly commented so students can follow the timing logic and control flow.

---

## UCT STM32F0 Development Board Hardware notes (default mapping)
Default LCD pin mapping for the UCT STM32F0 Development board. If your wiring differs, please update the macros in `lcd_ll.h`.
| LCD | STM32 Pin | Purpose |
|:--:|:--:|:--|
| RS | PC14 | Register Select |
| EN | PC15 | Enable (latch) |
| D4 | PB8 | Data bit 4 |
| D5 | PB9 | Data bit 5 |
| D6 | PA12 | Data bit 6 |
| D7 | PA15 | Data bit 7 |

> **Heads-up:** PA15 is sometimes shared with JTAG/SWD.  
> If it does not toggle, disable the conflicting function or remap D7 in `lcd_ll.h`.

---

## Quick start

1. Select your system clock (in `clock_config.h` or `clock_config.c`):  
```c
#define SYSCLK_USE_PLL   1   // 1 = 48 MHz via PLL (default, EEE2046F from practical 3 on), 0 = 8 MHz HSI
```

2. Build and flash.  
Expected LCD output:  
- Row 0 → `EEE2046F`  
- Row 1 → `Hello world!`

---

## Building and Flashing in VS Code  
*(Windows · Linux · macOS)*  

This project targets **VS Code** with ST's **STM32Cube for Visual Studio Code** extension and **CMake**.  
It compiles with the GNU Arm toolchain (`arm-none-eabi-gcc`) that ships with **STM32CubeCLT**, the same tools as the lab PCs.

### Prerequisites
| Tool | Where to get it |
|:--|:--|
| **VS Code** | [code.visualstudio.com](https://code.visualstudio.com) |
| **STM32Cube for VS Code** extension | VS Code Extensions view (publisher: STMicroelectronics) |
| **STM32CubeCLT** (GCC, GDB, CMake, Ninja, ST-LINK GDB server) | [st.com/stm32cubeclt](https://www.st.com/en/development-tools/stm32cubeclt.html) |
| **Git** | [git-scm.com](https://git-scm.com) |
| **Doxygen** (optional, for the documentation) | [doxygen.nl](https://www.doxygen.nl/download.html) |

> On Linux, your user needs access to the ST-LINK USB device. STM32CubeCLT installs the udev rules.

---

### To use this repo

1. **Clone this repository:**
   ```bash
   git clone https://github.com/robynverrinder/uctstm32f0template.git
   cd uctstm32f0template
   ```

2. **Open in VS Code:**  
   *File → Open Folder* → select `uctstm32f0template`.

---

## Generating Documentation (Doxygen)

A tuned configuration is provided as `Doxyfile`.  
To generate HTML documentation:

```bash
doxygen Doxyfile
```

Then open:
```
docs/html/index.html
```

This includes annotated documentation for:
- `lcd_ll.c/h` — 4-bit LCD driver  
- `clock_config.c/h` — 8 MHz / 48 MHz configuration  
- `main.c` — demonstration entry point  

---
## Timing Model Summary

The driver uses the **SysTick** free-running downcounter to generate microsecond delays.  
`SystemCoreClock` determines “cycles per microsecond,” ensuring accurate timing at both 8 MHz and 48 MHz.  
If you change the system clock dynamically, call:
```c
lcd_ll_timebase_init();   // recalibrate microsecond delays
```

---

## 4-bit Initialisation Handshake

At power-up, the LCD expects 8-bit transfers.  
To switch to 4-bit mode, the MCU sends these **nibbles (D7..D4)** with EN pulses:

| Time | D7..D4 | Meaning |
|:--|:--|:--|
| >15 ms | 0x3 | Wake-up #1 |
| >4.1 ms | 0x3 | Wake-up #2 |
| >100 µs | 0x3 | Wake-up #3 |
| >100 µs | 0x2 | Enter 4-bit mode |

Afterward, send each instruction in two halves:
1. Upper nibble (bits 7..4), pulse EN  
2. Lower nibble (bits 3..0), pulse EN  

Then issue the standard startup commands:
1. Function Set  
2. Display OFF  
3. Clear Display  
4. Entry Mode Set  
5. Display ON  

---

## License

MIT License — see `LICENSE` file for details.  
© 2025 Robyn Verrinder — University of Cape Town

---

## Repository Metadata

Created for **UCT EEE2046F / EEE2050F** (Introductory Embedded Systems).  
Repository: **uctstm32f0template** — Last updated **October 2025**.
