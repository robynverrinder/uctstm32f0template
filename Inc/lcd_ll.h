/**
 * @file    lcd_ll.h
 * @brief   HD44780‑compatible LCD driver (4‑bit) for STM32F051 using STM32 **LL**.
 *
 * @details
 * Drives a standard character LCD (HD44780/KS0066 or equivalent) in **4‑bit mode**
 * using STM32 LL GPIO. Time‑critical delays use SysTick and adjust automatically
 * to @ref SystemCoreClock. The module is intentionally explicit and easy to read.
 *
 * @par Default pin mapping (UCT STM32 Dev Board)
 *   RS → PC14  \n
 *   EN → PC15  \n
 *   D4 → PB8   \n
 *   D5 → PB9   \n
 *   D6 → PA12  \n
 *   D7 → PA15
 *
 * Override these by defining the LCD_* macros **before** including this header.
 *
 * @note PA15 may clash with debug on some parts. If PA15 cannot toggle, disable the
 *       conflicting function or move D7 and update the macros below.
 *
 * @par LCD DDRAM Address Map (typical)
 * | Line | Base | Example (Col 0) |
 * |------|------|------------------|
 * | 0    | 0x00 | 0x80             |
 * | 1    | 0x40 | 0xC0             |
 * | 2    | 0x14 | 0x94             |
 * | 3    | 0x54 | 0xD4             |
 *
 * The final address sent is: @c LCD_CMD_SET_DDRAM_ADDR | (base + col).
 *
 * @author   Robyn Verrinder
 * @date     October 2025
 * @version  1.0
 */

#ifndef LCD_LL_H_
#define LCD_LL_H_

#ifdef __cplusplus
extern "C" {
#endif

//------------------------------ Includes ------------------------------------//
#include "stm32f0xx_ll_gpio.h"   // public API needs LL pin types for macros

//------------------------------ Pin mapping ---------------------------------//
#ifndef LCD_RS_PORT
  #define LCD_RS_PORT   GPIOC
  #define LCD_RS_PIN    LL_GPIO_PIN_14
#endif
#ifndef LCD_EN_PORT
  #define LCD_EN_PORT   GPIOC
  #define LCD_EN_PIN    LL_GPIO_PIN_15
#endif
#ifndef LCD_D4_PORT
  #define LCD_D4_PORT   GPIOB
  #define LCD_D4_PIN    LL_GPIO_PIN_8
#endif
#ifndef LCD_D5_PORT
  #define LCD_D5_PORT   GPIOB
  #define LCD_D5_PIN    LL_GPIO_PIN_9
#endif
#ifndef LCD_D6_PORT
  #define LCD_D6_PORT   GPIOA
  #define LCD_D6_PIN    LL_GPIO_PIN_12
#endif
#ifndef LCD_D7_PORT
  #define LCD_D7_PORT   GPIOA
  #define LCD_D7_PIN    LL_GPIO_PIN_15
#endif

//------------------------------ Commands ------------------------------------//
#define LCD_CMD_CLEAR_DISPLAY      0x01u
#define LCD_CMD_RETURN_HOME        0x02u

#define LCD_CMD_ENTRY_MODE_SET     0x04u
  #define LCD_ENTRY_INCREMENT      0x02u  /**< Cursor moves right after write */
  #define LCD_ENTRY_DECREMENT      0x00u  /**< Cursor moves left after write  */
  #define LCD_ENTRY_SHIFT_ON       0x01u  /**< Shift entire display on write  */
  #define LCD_ENTRY_SHIFT_OFF      0x00u

#define LCD_CMD_DISPLAY_CONTROL    0x08u
  #define LCD_DISPLAY_ON           0x04u
  #define LCD_CURSOR_ON            0x02u
  #define LCD_BLINK_ON             0x01u

#define LCD_CMD_CURSOR_SHIFT       0x10u
  #define LCD_MOVE_CURSOR_LEFT     (LCD_CMD_CURSOR_SHIFT | 0x00u)
  #define LCD_MOVE_CURSOR_RIGHT    (LCD_CMD_CURSOR_SHIFT | 0x04u)
  #define LCD_SHIFT_DISPLAY_LEFT   (LCD_CMD_CURSOR_SHIFT | 0x08u)
  #define LCD_SHIFT_DISPLAY_RIGHT  (LCD_CMD_CURSOR_SHIFT | 0x0Cu)

#define LCD_CMD_FUNCTION_SET       0x20u
  #define LCD_8BIT                 0x10u
  #define LCD_4BIT                 0x00u
  #define LCD_2LINE                0x08u
  #define LCD_1LINE                0x00u
  #define LCD_5x10DOTS             0x04u
  #define LCD_5x8DOTS              0x00u

#define LCD_CMD_SET_CGRAM_ADDR     0x40u
#define LCD_CMD_SET_DDRAM_ADDR     0x80u

//------------------------------ API -----------------------------------------//
//----------------------------------------------------------------------------//
/**
 * @brief Re‑(initialise) the microsecond timebase.
 *
 * @details
 * Sets up SysTick as a free‑running downcounter clocked by AHB (HCLK) and
 * derives a cycles‑per‑microsecond scale from @ref SystemCoreClock. Call once
 * during @ref lcd_ll_init and again if you change the core clock at runtime.
 */
void lcd_ll_timebase_init(void);

//----------------------------------------------------------------------------//
/**
 * @brief Initialise GPIO, SysTick timebase, and the LCD in 4‑bit mode.
 *
 * @details
 * Sequence (datasheet compliant): 0x03 ×3 → 0x02, function set (4‑bit/2‑line),
 * display off, clear display, entry mode set (increment), display on.
 * Safe to call after a debugger attach even if the LCD retained RAM.
 */
void lcd_ll_init(void);

//----------------------------------------------------------------------------//
/**
 * @brief Send a raw command byte to the controller.
 * @param cmd Command byte (see `LCD_CMD_*`).
 *
 * @details
 * Inserts the longer delays required by **Clear** and **Home**; short settle
 * delays are used for all other commands.
 */
void lcd_ll_command(uint8_t cmd);

//----------------------------------------------------------------------------//
/**
 * @brief Write a single ASCII character at the current cursor position.
 * @param ch Character to write.
 */
void lcd_ll_write_char(char ch);

//----------------------------------------------------------------------------//
/**
 * @brief Write a nul‑terminated string to the display.
 * @param s Pointer to the string (NULL safe: ignored).
 */
void lcd_ll_write_string(const char *s);

//----------------------------------------------------------------------------//
/**
 * @brief Set the cursor to @p row, @p col.
 * @param row Row index (0..3 typical; 0..1 on 16x2).
 * @param col Column index (0..19 typical; 0..15 on 16x2).
 */
void lcd_ll_set_cursor(uint8_t row, uint8_t col);

//----------------------------------------------------------------------------//
/**
 * @brief Convenience: set the cursor and print a string.
 * @param row Row index (0‑based).
 * @param col Column index (0‑based).
 * @param s   Nul‑terminated string.
 */
void lcd_ll_print_at(uint8_t row, uint8_t col, const char *s);

//----------------------------------------------------------------------------//
/**
 * @brief Create a custom 5×8 character in CGRAM slot 0..7.
 * @param index   CGRAM index (0..7).
 * @param pattern Pointer to 8 bytes; 5 LSBs of each byte form a row.
 */
void lcd_ll_create_char(uint8_t index, const uint8_t pattern[8]);

//----------------------------------------------------------------------------//
/**
 * @brief Clear the display (slow op, ~1.52 ms).
 */
static inline void lcd_ll_clear(void)
{
    lcd_ll_command(LCD_CMD_CLEAR_DISPLAY);
}

//----------------------------------------------------------------------------//
/**
 * @brief Return the cursor to home.
 */
static inline void lcd_ll_home(void)
{
    lcd_ll_command(LCD_CMD_RETURN_HOME);
}

#ifdef __cplusplus
}
#endif

#endif /* LCD_LL_H_ */

//--------------------------------- End of file ------------------------------//