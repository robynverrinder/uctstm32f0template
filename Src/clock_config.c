/**
 * @file    clock_config.c
 * @brief   STM32F051 system clock configuration helper (8 MHz or 48 MHz).
 *
 * @details
 * This module provides a clear, minimal configuration path for two common modes:
 *  - 8 MHz  (HSI direct)  — no PLL.
 *  - 48 MHz (HSI via PLL) — HSI/2 (4 MHz) × 12 = 48 MHz.
 *
 * Change the compile‑time selector @c SYSCLK_USE_PLL below to switch modes.
 * Both paths configure AHB/APB1 prescalers = /1, set SysTick to 1 ms, and call
 * @ref LL_SetSystemCoreClock so dependent code (e.g., lcd_ll delays) remains correct.
 *
 * @author   Robyn Verrinder
 * @date     October 2025
 * @version  1.0
 */

//------------------------------ Includes ------------------------------------//
#include "stm32f0xx.h"             // Core device + register definitions
#include "stm32f0xx_ll_system.h"   // LL_FLASH_* inline helpers (F0 family)
#include "stm32f0xx_ll_rcc.h"      // RCC configuration helpers
#include "stm32f0xx_ll_utils.h"    // LL_Init1msTick, LL_SetSystemCoreClock
#include "clock_config.h"          // public prototype

//-------------------------- Mode selection macros ---------------------------//
/**
 * @brief Build‑time selection: 1 = 48 MHz via PLL, 0 = 8 MHz HSI.
 * @details
 * Single macro so students can toggle performance without touching registers.
 * EEE2046F practicals 3 and 4 assume 8 MHz, so the default is 0.
 */
#define SYSCLK_USE_PLL   0

/**
 * @brief Target system clock in Hz (used for SysTick calibration/update).
 */
#if SYSCLK_USE_PLL
  #define SYSCLK_FREQ_HZ   48000000UL
#else
  #define SYSCLK_FREQ_HZ   8000000UL
#endif

//--------------------------- SystemClock_Config -----------------------------//
//----------------------------------------------------------------------------//
/**
 * @brief Configure the system clock based on @ref SYSCLK_USE_PLL.
 *
 * @details
 * The function does not assume the chip has just come out of a power-on reset.
 * A debugger can restart a program without resetting the clock, so the PLL may
 * still be running from the last program. It therefore starts from a known state
 * every time:
 *  (1) Turn on the HSI (8 MHz internal oscillator) and wait until it is stable.
 *  (2) Run from the HSI, turn the PLL off and set the AHB/APB1 prescalers to /1.
 *  (3) 48 MHz only: one flash wait state, then HSI/2 (4 MHz) x 12 on the PLL,
 *      and switch to it. 8 MHz: zero wait states (safe now we run at 8 MHz).
 *  (4) Set up a 1 ms SysTick and update @ref SystemCoreClock, which the LCD
 *      driver reads for its delays.
 */
void SystemClock_Config(void)
{
    // (1) HSI on and stable, factory trim
    LL_RCC_HSI_Enable();
    while (LL_RCC_HSI_IsReady() != 1) {}
    LL_RCC_HSI_SetCalibTrimming(16);

    // (2) Known state: run from HSI, PLL off, prescalers /1
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI) {}
    LL_RCC_PLL_Disable();
    while (LL_RCC_PLL_IsReady() != 0) {}
    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);

#if SYSCLK_USE_PLL
    // (3a) Flash needs one wait state above 24 MHz: set it before speeding up
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_1);
    while (LL_FLASH_GetLatency() != LL_FLASH_LATENCY_1) {}

    // PLL: HSI/2 (4 MHz) x 12 = 48 MHz (it can only be configured while off)
    LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI_DIV_2, LL_RCC_PLL_MUL_12);
    LL_RCC_PLL_Enable();
    while (LL_RCC_PLL_IsReady() != 1) {}

    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL) {}
#else
    // (3b) 8 MHz straight from the HSI: no wait states needed
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);
    while (LL_FLASH_GetLatency() != LL_FLASH_LATENCY_0) {}
#endif

    // (4) 1 ms tick + SystemCoreClock update
    LL_Init1msTick(SYSCLK_FREQ_HZ);
    LL_SetSystemCoreClock(SYSCLK_FREQ_HZ);
}

//--------------------------------- End of file ------------------------------//