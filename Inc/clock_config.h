/**
 * @file    clock_config.h
 * @brief   STM32F051 system clock configuration helper (8 MHz or 48 MHz).
 *
 * @details
 * This module exposes a single function, @ref SystemClock_Config, which configures
 * the STM32F0 core clock for two common modes used in our introductory course:
 *  - 8 MHz  (HSI direct, no PLL) — simple, lower power, predictable.
 *  - 48 MHz (HSI via PLL)       — higher performance for timing‑sensitive work.
 *
 * The selection is made inside @ref clock_config.c via the @c SYSCLK_USE_PLL macro.
 * The function also configures a **1 ms SysTick** and updates @ref SystemCoreClock
 * so any timing code (e.g., in lcd_ll) remains correct without further changes.
 *
 * @note We keep this API tiny on purpose. All register/LL details live in the .c file.
 *
 * @author   Robyn Verrinder
 * @date     October 2025
 * @version  1.0
 */

#ifndef CLOCK_CONFIG_H_
#define CLOCK_CONFIG_H_

#ifdef __cplusplus
extern "C" {
#endif

//------------------------------ Includes ------------------------------------//
#include "stm32f0xx.h"   /**< Core types and @ref SystemCoreClock. */

//------------------------------ API -----------------------------------------//
//----------------------------------------------------------------------------//
/**
 * @brief Configure the system clock (8 MHz HSI or 48 MHz via PLL).
 *
 * @details
 * See @c SYSCLK_USE_PLL in @ref clock_config.c to switch modes. The function
 * sets Flash latency appropriately, selects the clock source, configures AHB/APB1
 * prescalers to /1, sets SysTick to 1 ms, and updates @ref SystemCoreClock.
 */
void SystemClock_Config(void);

#ifdef __cplusplus
}
#endif

#endif /* CLOCK_CONFIG_H_ */

//--------------------------------- End of file ------------------------------//