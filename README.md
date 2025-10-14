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

1. Select your system clock (in `clock_config.h` or `.c`):  
```c
#define SYSCLK_USE_PLL   1   // 1 = 48 MHz via PLL, 0 = 8 MHz HSI
```

2. Build and flash.  
Expected LCD output:  
- Row 0 → `EEE2046F`  
- Row 1 → `Hello world!`

---

## Building and Flashing in VS Code  
*(Windows · Linux · macOS)*  

This project targets **VS Code** with the **STM32CubeIDE Extension** and **CMake**.  
It compiles using the **GNU Arm Embedded Toolchain** (`arm-none-eabi-gcc`).

### Prerequisites
| Tool | Windows | Linux | macOS |
|:--|:--|:--|:--|
| **VS Code + STM32CubeIDE Extension** | [VS Code Marketplace](https://marketplace.visualstudio.com/items?itemName=stmicroelectronics.stm32-vscode-extension) | [VS Code Marketplace](https://marketplace.visualstudio.com/items?itemName=stmicroelectronics.stm32-vscode-extension) | [VS Code Marketplace](https://marketplace.visualstudio.com/items?itemName=stmicroelectronics.stm32-vscode-extension) |
| **GNU Arm Toolchain** | [Arm Developer Downloads](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads) | Available via `apt` or `dnf` | [`brew install arm-none-eabi-gcc`](https://formulae.brew.sh/formula/arm-none-eabi-gcc) |
| **OpenOCD / ST-Link Utility** | [STSW-LINK009 (ST-LINK Drivers)](https://www.st.com/en/development-tools/stsw-link009.html) / [STSW-LINK007 (ST-LINK Utility GUI)](https://www.st.com/en/development-tools/stsw-link007.html) | Install via `apt install openocd` or `dnf install openocd` / [`stlink-tools`](https://github.com/stlink-org/stlink) | [`brew install openocd`](https://formulae.brew.sh/formula/open-ocd) / [`brew install stlink`](https://formulae.brew.sh/formula/stlink) |
| **Git** | [git-scm.com](https://git-scm.com/download/win) | Usually preinstalled or via `apt install git` | [`brew install git`](https://formulae.brew.sh/formula/git) |
| **Doxygen** | [Doxygen Downloads](https://www.doxygen.nl/download.html) | Install via `apt install doxygen` or `dnf install doxygen` | [`brew install doxygen`](https://formulae.brew.sh/formula/doxygen) |

> On Linux, ensure your user has access to the ST-LINK USB device (udev rules). See Troubleshooting below.

---

### Steps to Build and Flash

1. **Clone this repository:**
   ```bash
   git clone https://github.com/<yourusername>/uctstm32f0template.git
   cd uctstm32f0template
   ```

2. **Open in VS Code:**  
   *File → Open Folder* → select `uctstm32f0template`.

3. **Configure the project:**  
   The STM32Cube extension will detect `CMakeLists.txt`.  
   Select your toolchain preset:
   ```
   gcc-arm-none-eabi.cmake
   ```

4. **Build the firmware:**
   - From VS Code:
     ```
     Ctrl + Shift + P → CMake: Build
     ```
   - Or from terminal:
     ```bash
     cmake -B build -G "Unix Makefiles"
     cmake --build build
     ```

   Output files (in `/build`):
   ```
   uctstm32f0template.elf
   uctstm32f0template.hex
   ```

5. **Flash the board:**
   - Via VS Code:
     ```
     Ctrl + Shift + P → STM32: Flash and Run
     ```
   - Or manually with ST-LINK CLI:
     ```bash
     st-flash write build/uctstm32f0template.hex 0x8000000
     ```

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

## Troubleshooting (Windows · Linux · macOS)

| Symptom | Cause | Fix |
|:--|:--|:--|
| PA15 won’t toggle | Debug/JTAG on PA15 | Disable the conflicting function or remap D7 in `lcd_ll.h` |
| **Windows:** ST-LINK not detected | Missing ST-LINK driver | Install STSW-LINK009 and reconnect |
| **Linux:** Permission error with ST-LINK | Missing udev rule | Create `/etc/udev/rules.d/49-stlinkv2.rules` with the vendor/product IDs, then run `sudo udevadm control --reload-rules && sudo udevadm trigger` |
| Toolchain not found | PATH not updated in VS Code | Restart VS Code; ensure `arm-none-eabi-gcc` is in PATH (`arm-none-eabi-gcc --version`) |
| OpenOCD cannot halt target | Wrong board or reset sequence | Try `openocd -f interface/stlink.cfg -f target/stm32f0x.cfg` and verify connections |
| Garbage text shown on the LCD briefly after reset | LCD retained RAM across debug sessions | Our init sequence clears it; brief artefacts may show before `main()` runs |
| Display is blank | VO contrast not set; RW floating | Adjust VO; tie RW to GND |

Minimal udev rule example (Linux):
```udev
# ST-LINK/V2 and clones
SUBSYSTEM=="usb", ATTR{idVendor}=="0483", ATTR{idProduct}=="3748", MODE="0666"
```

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

| Time (min) | D7..D4 | Meaning |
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
