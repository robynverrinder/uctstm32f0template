/**
 * @file    lcd_ll.h
 * @brief   HD44780-compatible 16x2 LCD driver (4-bit) for the STM32F051,
 *          written at register level (stm32f0xx.h only, no HAL or LL).
 *
 * @details
 * Drives a standard character LCD (HD44780/KS0066 or equivalent) in 4-bit
 * mode. Every pin is driven with the GPIO registers (MODER, BSRR) that the
 * practicals teach, so students can read the driver as a worked example.
 * Delays use SysTick and follow @ref SystemCoreClock, so call
 * SystemClock_Config() before lcd_ll_init().
 *
 * @par Pin mapping (UCT STM32F0 development board)
 * | LCD | Pin  | Purpose                          |
 * |-----|------|----------------------------------|
 * | RS  | PC14 | Register select: 0 command, 1 data |
 * | EN  | PC15 | Enable: a falling edge latches   |
 * | D4  | PB8  | Data bit 4 (bit 0 of a nibble)   |
 * | D5  | PB9  | Data bit 5                       |
 * | D6  | PA12 | Data bit 6                       |
 * | D7  | PA15 | Data bit 7 (bit 3 of a nibble)   |
 *
 * The driver changes only these six pins. Code that writes a whole ODR
 * (for example GPIOB->ODR = count;) clears PB8 and PB9 and corrupts the
 * display, so mask your writes: GPIOB->ODR = (GPIOB->ODR & ~0xFF) | count;
 *
 * Override the mapping by defining the LCD_* macros before including this
 * header. A pin is a port (GPIOx) and a pin number (0 to 15).
 *
 * @par DDRAM address of the first column of each line
 * | Line | Address | Command (0x80 + address) |
 * |------|---------|--------------------------|
 * | 0    | 0x00    | 0x80                     |
 * | 1    | 0x40    | 0xC0                     |
 *
 * @author   Robyn Verrinder
 * @date     December 2026
 * @version  2.0 (register level; same API as version 1.0)
 */

#ifndef LCD_LL_H_
#define LCD_LL_H_

#ifdef __cplusplus
extern "C" {
#endif

//------------------------------ Includes ------------------------------------//
#include <stdint.h>
#include "stm32f0xx.h"   // GPIO_TypeDef, GPIOA..GPIOC, SysTick, SystemCoreClock

//------------------------------ Pin mapping ---------------------------------//
#ifndef LCD_RS_PORT
  #define LCD_RS_PORT   GPIOC
  #define LCD_RS_PIN    14U
#endif
#ifndef LCD_EN_PORT
  #define LCD_EN_PORT   GPIOC
  #define LCD_EN_PIN    15U
#endif
#ifndef LCD_D4_PORT
  #define LCD_D4_PORT   GPIOB
  #define LCD_D4_PIN    8U
#endif
#ifndef LCD_D5_PORT
  #define LCD_D5_PORT   GPIOB
  #define LCD_D5_PIN    9U
#endif
#ifndef LCD_D6_PORT
  #define LCD_D6_PORT   GPIOA
  #define LCD_D6_PIN    12U
#endif
#ifndef LCD_D7_PORT
  #define LCD_D7_PORT   GPIOA
  #define LCD_D7_PIN    15U
#endif

//------------------------------ Start-up wait -------------------------------//
/**
 * @brief Time lcd_ll_init() waits before talking to the LCD, in ms.
 * @details The HD44780 datasheet asks for 40 ms after power-up, but that is
 *          not enough on the UCT board when it is plugged into USB: the
 *          ST-LINK connects to the chip during the first few hundred ms,
 *          and an LCD start-up sequence that it interrupts leaves the
 *          display showing rubbish until the reset button is pressed.
 *          200 ms failed and 1 s worked in board tests; 500 ms is the
 *          compromise. If rubbish still appears on plug-in, raise it.
 */
#ifndef LCD_POWER_UP_MS
  #define LCD_POWER_UP_MS   500U
#endif

//------------------------------ Commands ------------------------------------//
#define LCD_CMD_CLEAR_DISPLAY      0x01U   /**< Clear, cursor home (slow, >1.52 ms) */
#define LCD_CMD_RETURN_HOME        0x02U   /**< Cursor home (slow, >1.52 ms) */

#define LCD_CMD_ENTRY_MODE_SET     0x04U
  #define LCD_ENTRY_INCREMENT      0x02U   /**< Cursor moves right after a write */
  #define LCD_ENTRY_DECREMENT      0x00U   /**< Cursor moves left after a write */
  #define LCD_ENTRY_SHIFT_ON       0x01U   /**< Shift the whole display on a write */
  #define LCD_ENTRY_SHIFT_OFF      0x00U

#define LCD_CMD_DISPLAY_CONTROL    0x08U
  #define LCD_DISPLAY_ON           0x04U
  #define LCD_CURSOR_ON            0x02U
  #define LCD_BLINK_ON             0x01U

#define LCD_CMD_CURSOR_SHIFT       0x10U
  #define LCD_MOVE_CURSOR_LEFT     (LCD_CMD_CURSOR_SHIFT | 0x00U)
  #define LCD_MOVE_CURSOR_RIGHT    (LCD_CMD_CURSOR_SHIFT | 0x04U)
  #define LCD_SHIFT_DISPLAY_LEFT   (LCD_CMD_CURSOR_SHIFT | 0x08U)
  #define LCD_SHIFT_DISPLAY_RIGHT  (LCD_CMD_CURSOR_SHIFT | 0x0CU)

#define LCD_CMD_FUNCTION_SET       0x20U
  #define LCD_8BIT                 0x10U
  #define LCD_4BIT                 0x00U
  #define LCD_2LINE                0x08U
  #define LCD_1LINE                0x00U
  #define LCD_5x10DOTS             0x04U
  #define LCD_5x8DOTS              0x00U

#define LCD_CMD_SET_CGRAM_ADDR     0x40U
#define LCD_CMD_SET_DDRAM_ADDR     0x80U

#define LCD_LINE_ONE               0x80U   /**< Cursor to line 1, column 0 */
#define LCD_LINE_TWO               0xC0U   /**< Cursor to line 2, column 0 */

//------------------------------ API -----------------------------------------//
/**
 * @brief Set up SysTick as a free-running counter for the microsecond delays.
 * @details Called by lcd_ll_init(). Call it again only if the core clock
 *          changes after the LCD has been initialised.
 */
void lcd_ll_timebase_init(void);

/**
 * @brief Set up the six LCD pins, the delay timebase and the LCD (4-bit,
 *        2 lines, 5x8 dots, display on, cursor off, display cleared).
 * @pre   SystemClock_Config() has run, so SystemCoreClock is correct.
 */
void lcd_ll_init(void);

/**
 * @brief Send a command byte (see LCD_CMD_*), with the wait it needs.
 * @param cmd Command byte, for example LCD_CMD_CLEAR_DISPLAY or LCD_LINE_TWO.
 */
void lcd_ll_command(uint8_t cmd);

/**
 * @brief Write one character at the cursor; the cursor then moves right.
 * @param ch Character (its ASCII code is sent).
 */
void lcd_ll_write_char(char ch);

/**
 * @brief Write a NUL-terminated string from the cursor onwards.
 * @param s The string; NULL is ignored.
 */
void lcd_ll_write_string(const char *s);

/**
 * @brief Move the cursor.
 * @param row Line, 0 or 1.
 * @param col Column, 0 to 15.
 */
void lcd_ll_set_cursor(uint8_t row, uint8_t col);

/**
 * @brief Move the cursor, then write a string: the call used most often.
 * @param row Line, 0 or 1.
 * @param col Column, 0 to 15.
 * @param s   NUL-terminated string.
 */
void lcd_ll_print_at(uint8_t row, uint8_t col, const char *s);

/**
 * @brief Define a custom 5x8 character in CGRAM slot 0 to 7.
 * @param index   Slot 0 to 7; show it later with lcd_ll_write_char((char)index).
 * @param pattern 8 rows, top first; bits 4..0 of each byte are the pixels.
 */
void lcd_ll_create_char(uint8_t index, const uint8_t pattern[8]);

/**
 * @brief Clear the display and put the cursor at line 1, column 0 (slow).
 * @details Also puts the LCD back in step first (about 6 ms in all), so a
 *          display knocked a nibble out by a glitch mends itself at the next
 *          clear. See lcd_ll.c.
 */
void lcd_ll_clear(void);

/**
 * @brief Put the cursor at line 1, column 0 without clearing (slow).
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
