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
 */
#define SYSCLK_USE_PLL   1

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
 * Steps (both modes):
 *  (1) Set Flash latency appropriate to the final frequency.
 *  (2) Enable and stabilise HSI (8 MHz internal oscillator).
 *  (3) Either configure and enable PLL (→ 48 MHz) or select HSI directly (→ 8 MHz).
 *  (4) Set AHB/APB1 prescalers to /1.
 *  (5) Switch SYSCLK source and confirm.
 *  (6) Initialise 1 ms SysTick and update @ref SystemCoreClock.
 */
void SystemClock_Config(void)
{
#if SYSCLK_USE_PLL
    // (1) Flash latency for ≥ 24 MHz
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_1);
    while (LL_FLASH_GetLatency() != LL_FLASH_LATENCY_1) {}
#else
    // (1) 8 MHz → 0 wait‑states
    LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);
#endif

    // (2) HSI on and stable
    LL_RCC_HSI_Enable();
    while (LL_RCC_HSI_IsReady() != 1) {}

    // Optional: default HSI trimming (factory = 16)
    LL_RCC_HSI_SetCalibTrimming(16);

#if SYSCLK_USE_PLL
    // (3a) PLL path: HSI/2 (4 MHz) ×12 → 48 MHz
    LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI_DIV_2, LL_RCC_PLL_MUL_12);
    LL_RCC_PLL_Enable();
    while (LL_RCC_PLL_IsReady() != 1) {}

    // (4) Prescalers: /1
    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);

    // (5) Switch SYSCLK to PLL
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL) {}
#else
    // (3b) Non‑PLL path: HSI direct
    LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
    LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
    LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);
    while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI) {}
#endif

    // (6) 1 ms tick + SystemCoreClock update
    LL_Init1msTick(SYSCLK_FREQ_HZ);
    LL_SetSystemCoreClock(SYSCLK_FREQ_HZ);
}

//--------------------------------- End of file ------------------------------//