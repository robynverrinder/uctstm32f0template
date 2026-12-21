/**
 * @file    main.c
 * @brief   STM32F051 + HD44780 LCD demo (LL driver, no HAL).
 *
 * @details
 * Application layer for an introductory course on embedded systems.
 * In this file we keep things close to the metal using @ref stm32f0xx.h
 * register definitions. The LCD driver (`lcd_ll`) is register level too;
 * `clock_config` uses ST's LL helpers for the clock tree.
 *
 * Boot sequence:
 *  (1) Configure the core clock (8 MHz HSI or 48 MHz via PLL) with @ref SystemClock_Config.
 *  (2) Initialise the LCD using the 4-bit driver in @ref lcd_ll.h / lcd_ll.c.
 *  (3) Print two example lines to confirm everything is working.
 *
 * @note Default LCD pin mapping lives in @ref lcd_ll.h:
 *       RS=PC14, EN=PC15, D4=PB8, D5=PB9, D6=PA12, D7=PA15.
 *       If your wiring differs, update those macros in lcd_ll.h (not here).
 *
 * @author   Robyn Verrinder
 * @date     October 2025
 * @version  1.0
 */

//------------------------------ Includes ------------------------------------//
#include "main.h"     	   // General project includes
#include "clock_config.h"  // SystemClock_Config(): mode switch in clock_config.c
#include "lcd_ll.h"        // HD44780 driver (register level, 4-bit)

//------------------------------ Macros --------------------------------------//
// (Place all project-wide constant macros here; keep names UPPER_SNAKE_CASE)
// Example: #define LED_PORT GPIOA
// Example: #define LED_PIN  GPIO_ODR_0

//------------------------------ Globals -------------------------------------//
// (Place global variables here. Prefer 'static' for internal linkage.)
// Example: static volatile uint32_t g_ticks = 0;

//------------------------------ Prototypes ----------------------------------//
/**
 * @brief  Short description of function
 * @param  Paramter of function
 * @retval Return value
 */


//----------------------------------------------------------------------------//
// main()
//----------------------------------------------------------------------------//
/**
 * @brief Application entry point.
 *
 * @details
 * We keep the steps explicit and in plain view:
 *  - Configure the system clock first so timing is correct from the start.
 *  - Initialise the LCD (this sets 4-bit mode and clears the display).
 *  - Print two short messages to verify everything is working.
 * @retval int Standard C signature; does not return.
 */
int main(void)
{
    //-------------------------------------------------------------------------
    // System clock configuration: always the first line of main.
    // 48 MHz from the HSI through the PLL (SYSCLK_USE_PLL 1 in clock_config.c),
    // set from a known state even if a debugger restarts without a reset.
    // It also sets SystemCoreClock, so the lcd_ll delays are calibrated.
    //-------------------------------------------------------------------------
    SystemClock_Config();

    //-------------------------------------------------------------------------
    // LCD initialisation (GPIO, SysTick timebase, 4-bit HD44780 sequence)
    //-------------------------------------------------------------------------
    lcd_ll_init();

    //-------------------------------------------------------------------------
    // Demo: write two lines.
    // lcd_ll_print_at(row, col, "text");
    // Row/Col are zero-based; typical 16x2 has rows {0,1} and cols {0..15}.
    //-------------------------------------------------------------------------
    lcd_ll_print_at(0, 0, "EEE2046F");
    lcd_ll_print_at(1, 0, "Hello world!");

    //-------------------------------------------------------------------------
    // Main loop
    // Students extend from here (register-level GPIO experiments, timing, etc.).
    //-------------------------------------------------------------------------
    for (;;)
    {
        // Idle. Add your own code here.
    }
}
//------------------------------ Functions -----------------------------------//
/**
 * @brief  Short description of function
 * @param  Paramter of function
 * @retval Return value
 */



//--------------------------------- End of file ------------------------------//