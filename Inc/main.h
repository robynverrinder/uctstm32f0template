/**
 * @file    main.h
 * @brief   Top-level header for STM32F051 + HD44780 LCD demo (intro course).
 *
 * @details
 * Minimal header to pair with @ref main.c. We keep application includes lean,
 * pushing reusable logic into `clock_config` and `lcd_ll`. Students work with
 * register-level code in main using @ref stm32f0xx.h as their primary reference.
 *
 * @author   Robyn Verrinder
 * @date     October 2025
 * @version  1.0
 */

#ifndef MAIN_H_
#define MAIN_H_

#ifdef __cplusplus
extern "C" {
#endif

//------------------------------ Includes ------------------------------------//
#include "stm32f0xx.h"  // core device + register definitions

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H_ */

//--------------------------------- End of file ------------------------------//