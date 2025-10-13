/**
 * @file    lcd_ll.c
 * @brief   Implementation for HD44780‑compatible LCD driver using STM32 LL (4‑bit).
 *
 * @details
 * Minimal, readable 4‑bit interface. Focuses on clarity over micro‑optimisation.
 * The timing base uses SysTick as a free‑running downcounter to provide µs delays
 * that automatically adapt to the current @ref SystemCoreClock.
 *
 * @author  Robyn Verrinder
 * @date    October 2025
 * @version 1.0
 */

//------------------------------ Includes ------------------------------------//
#include "stm32f0xx.h"           // SysTick, SystemCoreClock
#include "stm32f0xx_ll_bus.h"    // GPIO clocks
#include "stm32f0xx_ll_gpio.h"   // GPIO control
#include "lcd_ll.h"

//------------------------------ Timebase (SysTick) --------------------------//
/**
 * @brief Number of core cycles per microsecond.
 * @details
 * Computed at runtime from @ref SystemCoreClock inside @ref lcd_ll_timebase_init.
 * For example, at 8 MHz this is 8; at 48 MHz this is 48.
 */
static uint32_t s_cycles_per_us = 0u;

//----------------------------------------------------------------------------//
/**
 * @brief Initialise SysTick as a free‑running downcounter using AHB (HCLK).
 *
 * @details
 * - No interrupt is enabled; only the VAL register is read for elapsed time.
 * - LOAD is set to its 24‑bit maximum, so the counter wraps roughly every
 *   (2^24 / HCLK) seconds.
 * - The cycles‑per‑microsecond scale factor is derived from @ref SystemCoreClock,
 *   which makes delays accurate at 8 MHz, 48 MHz, or any supported clock rate.
 *
 * @pre SystemCoreClock must reflect the current core clock. If you change the
 *      clock at runtime (e.g., enable PLL), call this function again.
 *
 * @post SysTick counts down continuously with CLKSOURCE = AHB; no IRQs enabled.
 *
 * @note This function does not affect HAL/RTOS ticks because the SysTick IRQ
 *       remains disabled.
 */
void lcd_ll_timebase_init(void)
{
    SysTick->CTRL = 0;           // disable SysTick
    SysTick->LOAD = 0xFFFFFFu;   // 24‑bit max
    SysTick->VAL  = 0u;          // any write clears current counter
    SysTick->CTRL = (SysTick_CTRL_CLKSOURCE_Msk|SysTick_CTRL_ENABLE_Msk); 	// AHB, no IRQ

    s_cycles_per_us = (uint32_t)(SystemCoreClock / 1000000u);
    if (s_cycles_per_us == 0u) { s_cycles_per_us = 1u; } 					// safety
}

//----------------------------------------------------------------------------//
/**
 * @brief Busy‑wait delay using the SysTick free‑running counter (microseconds).
 *
 * @param us Number of microseconds to delay (blocking).
 *
 * @details
 * The function computes the total number of core cycles required, then polls
 * the SysTick VAL register to accumulate elapsed cycles. It handles the
 * 24‑bit counter wrap using standard downcounter arithmetic:
 *
 * @code
 * elapsed = (start >= now) ? (start - now) : (start + reload - now);
 * @endcode
 *
 * where @c reload = LOAD + 1.
 *
 * @warning This is a blocking delay. For long delays, consider a timer or RTOS.
 */
static void lcd_delay_us(uint32_t us)
{
    uint64_t ticks_remaining = (uint64_t)us * (uint64_t)s_cycles_per_us;
    if (ticks_remaining == 0u) { return; }

    uint32_t start = SysTick->VAL; // Downcounter current value
    const uint32_t reload = SysTick->LOAD + 1u;

    while (ticks_remaining > 0u)
    {
        uint32_t now = SysTick->VAL;

        // If no wrap: elapsed = start - now.
        // If wrap happened: elapsed = start + reload - now.
        uint32_t elapsed_cycles = (start >= now) ? (start - now)
                                                 : (start + reload - now);

        if (elapsed_cycles > 0u)
        {
            if (elapsed_cycles >= ticks_remaining)
            {
                // Enough time has passed for the requested delay.
                break;
            }
            ticks_remaining -= elapsed_cycles;
            start = now;
        }
    }
}

//------------------------------ Local helpers -------------------------------//
//----------------------------------------------------------------------------//
/**
 * @brief Pulse the EN pin to latch the current D4..D7 nibble into the LCD.
 *
 * @details
 * The method sets EN high, waits for the minimum high time, sets EN low, and
 * waits for command settle time before returning.
 *
 * @note HD44780 timing requires EN high time ≥ 450 ns.
 */
static void lcd_pulse_enable(void)
{
    LL_GPIO_SetOutputPin(LCD_EN_PORT, LCD_EN_PIN);
    lcd_delay_us(1);   // EN high time ≥ 450 ns
    LL_GPIO_ResetOutputPin(LCD_EN_PORT, LCD_EN_PIN);
    lcd_delay_us(50);  // Command settle time
}

//----------------------------------------------------------------------------//
/**
 * @brief Write one 4‑bit nibble on D4..D7, MSB on D7 and LSB on D4.
 *
 * @param nibble Lower 4 bits of @p nibble are transmitted (bits 3..0).
 *
 * @details
 * The function writes the D4..D7 lines then pulses EN to store the nibble
 * inside the LCD’s input latch.
 */
static void lcd_write_nibble(uint8_t nibble)
{
    (nibble & 0x01u) ? LL_GPIO_SetOutputPin(LCD_D4_PORT, LCD_D4_PIN)
                     : LL_GPIO_ResetOutputPin(LCD_D4_PORT, LCD_D4_PIN);
    (nibble & 0x02u) ? LL_GPIO_SetOutputPin(LCD_D5_PORT, LCD_D5_PIN)
                     : LL_GPIO_ResetOutputPin(LCD_D5_PORT, LCD_D5_PIN);
    (nibble & 0x04u) ? LL_GPIO_SetOutputPin(LCD_D6_PORT, LCD_D6_PIN)
                     : LL_GPIO_ResetOutputPin(LCD_D6_PORT, LCD_D6_PIN);
    (nibble & 0x08u) ? LL_GPIO_SetOutputPin(LCD_D7_PORT, LCD_D7_PIN)
                     : LL_GPIO_ResetOutputPin(LCD_D7_PORT, LCD_D7_PIN);

    lcd_pulse_enable();
}

//----------------------------------------------------------------------------//
/**
 * @brief Send a full 8‑bit value to the LCD by splitting into two 4‑bit writes.
 *
 * @param value  8‑bit data/command value to transmit.
 * @param rs     Register Select: 0 = command, 1 = data (character).
 *
 * @details
 * The function sets the RS line appropriately, then writes the upper nibble
 * followed by the lower nibble, pulsing EN after each nibble.
 */
static void lcd_write_byte(uint8_t value, uint8_t rs)
{
    if (rs) { LL_GPIO_SetOutputPin(LCD_RS_PORT, LCD_RS_PIN); }
    else    { LL_GPIO_ResetOutputPin(LCD_RS_PORT, LCD_RS_PIN); }

    lcd_write_nibble((uint8_t)((value >> 4) & 0x0Fu)); // upper nibble
    lcd_write_nibble((uint8_t)(value & 0x0Fu));        // lower nibble
}

//------------------------------ Public API ----------------------------------//
//----------------------------------------------------------------------------//
/**
 * @brief Initialise GPIO pins, SysTick timebase, and the LCD controller.
 *
 * @details
 * - Enables GPIO A/B/C clocks per default pin map.
 * - Configures LCD pins as push‑pull outputs (no pull).
 * - Initialises the SysTick‑based microsecond timebase.
 * - Executes the standard HD44780 4‑bit power‑on sequence (0x3 ×3, then 0x2).
 * - Applies function set (4‑bit, 2‑line, 5x8), clears the display, sets entry mode,
 *   and finally enables the display (no cursor, no blink).
 *
 * @note If you change the MCU clock at runtime, call @ref lcd_ll_timebase_init
 *       again so that delays stay accurate.
 */
void lcd_ll_init(void)
{
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);

    LL_GPIO_InitTypeDef cfg = {0};
    cfg.Mode = LL_GPIO_MODE_OUTPUT;
    cfg.Speed = LL_GPIO_SPEED_FREQ_LOW;
    cfg.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
    cfg.Pull = LL_GPIO_PULL_NO;

    cfg.Pin = LCD_RS_PIN; LL_GPIO_Init(LCD_RS_PORT, &cfg);
    cfg.Pin = LCD_EN_PIN; LL_GPIO_Init(LCD_EN_PORT, &cfg);
    cfg.Pin = LCD_D4_PIN; LL_GPIO_Init(LCD_D4_PORT, &cfg);
    cfg.Pin = LCD_D5_PIN; LL_GPIO_Init(LCD_D5_PORT, &cfg);
    cfg.Pin = LCD_D6_PIN; LL_GPIO_Init(LCD_D6_PORT, &cfg);
    cfg.Pin = LCD_D7_PIN; LL_GPIO_Init(LCD_D7_PORT, &cfg);

    LL_GPIO_ResetOutputPin(LCD_RS_PORT, LCD_RS_PIN);
    LL_GPIO_ResetOutputPin(LCD_EN_PORT, LCD_EN_PIN);
    LL_GPIO_ResetOutputPin(LCD_D4_PORT, LCD_D4_PIN);
    LL_GPIO_ResetOutputPin(LCD_D5_PORT, LCD_D5_PIN);
    LL_GPIO_ResetOutputPin(LCD_D6_PORT, LCD_D6_PIN);
    LL_GPIO_ResetOutputPin(LCD_D7_PORT, LCD_D7_PIN);

    lcd_ll_timebase_init();

    // Power‑on delay: datasheet >15 ms; many real modules prefer ~40 ms.
    lcd_delay_us(40000);

    // 4‑bit initialisation sequence (send 0x3 three times, then 0x2)
    lcd_write_nibble(0x03u); lcd_delay_us(5000);
    lcd_write_nibble(0x03u); lcd_delay_us(150);
    lcd_write_nibble(0x03u); lcd_delay_us(150);
    lcd_write_nibble(0x02u); // enter 4‑bit mode

    // Function set: 4‑bit, 2 lines, 5x8 dots
    lcd_ll_command(LCD_CMD_FUNCTION_SET | LCD_4BIT | LCD_2LINE | LCD_5x8DOTS);
    // Display off
    lcd_ll_command(LCD_CMD_DISPLAY_CONTROL);
    // Clear display
    lcd_ll_command(LCD_CMD_CLEAR_DISPLAY);
    lcd_delay_us(2000); // Clear needs >1.52 ms
    // Entry mode: increment, no shift
    lcd_ll_command(LCD_CMD_ENTRY_MODE_SET | LCD_ENTRY_INCREMENT);
    // Display on (no cursor, no blink by default)
    lcd_ll_command(LCD_CMD_DISPLAY_CONTROL | LCD_DISPLAY_ON);
}

//----------------------------------------------------------------------------//
/**
 * @brief Send a raw command byte to the LCD.
 *
 * @param cmd Command byte (see @ref LCD_CMD_*).
 *
 * @details
 * For timing compliance, the function inserts the longer delay required after
 * @ref LCD_CMD_CLEAR_DISPLAY and @ref LCD_CMD_RETURN_HOME; otherwise a short
 * settle delay is used.
 */
void lcd_ll_command(uint8_t cmd)
{
    lcd_write_byte(cmd, 0u);
    if (cmd == LCD_CMD_CLEAR_DISPLAY || cmd == LCD_CMD_RETURN_HOME)
    {
        lcd_delay_us(2000); // slow ops >1.52 ms
    }
    else
    {
        lcd_delay_us(50);   // short settle
    }
}

//----------------------------------------------------------------------------//
/**
 * @brief Write a single ASCII character at the current cursor position.
 * @param ch Character to write.
 */
void lcd_ll_write_char(char ch)
{
    lcd_write_byte((uint8_t)ch, 1u);
}

//----------------------------------------------------------------------------//
/**
 * @brief Write a nul‑terminated C string to the LCD.
 * @param s Pointer to the string (may be NULL).
 * @note If @p s is NULL, the function returns immediately.
 */
void lcd_ll_write_string(const char *s)
{
    if (!s) { return; }
    while (*s) { lcd_ll_write_char(*s++); }
}

//----------------------------------------------------------------------------//
/**
 * @brief Set the cursor to (@p row, @p col).
 *
 * @param row Row index (0‑based). For 16x2 displays, valid rows are 0..1.
 * @param col Column index (0‑based). For 16x2 displays, valid columns are 0..15.
 *
 * @details
 * The HD44780 controller uses non‑linear DDRAM addressing for multi‑line displays.
 * This function maps @p row to the base address and adds @p col before issuing
 * @ref LCD_CMD_SET_DDRAM_ADDR.
 *
 * @note For 4‑line variants, rows 2 and 3 use addresses 0x14 and 0x54.
 */
void lcd_ll_set_cursor(uint8_t row, uint8_t col)
{
    static const uint8_t row_addr[] = { 0x00u, 0x40u, 0x14u, 0x54u };
    if (row > 3u) { row = 0u; }
    lcd_ll_command((uint8_t)(LCD_CMD_SET_DDRAM_ADDR | (row_addr[row] + col)));
}

//----------------------------------------------------------------------------//
/**
 * @brief Convenience helper: set the cursor then print a string.
 *
 * @param row Row index (0‑based).
 * @param col Column index (0‑based).
 * @param s   Nul‑terminated string to print.
 */
void lcd_ll_print_at(uint8_t row, uint8_t col, const char *s)
{
    lcd_ll_set_cursor(row, col);
    lcd_ll_write_string(s);
}

//----------------------------------------------------------------------------//
/**
 * @brief Create a custom 5x8 character in CGRAM.
 *
 * @param index   CGRAM slot index 0..7.
 * @param pattern Pointer to 8 bytes; only the 5 LSBs of each byte are used.
 *
 * @details
 * Each byte of @p pattern corresponds to one row of the 5x8 glyph, where bit0
 * is the left‑most pixel and bit4 is the right‑most pixel.
 *
 * @note After creating a character in slot @p index, write it by sending the
 *       character code @c index (0..7) via @ref lcd_ll_write_char.
 */
void lcd_ll_create_char(uint8_t index, const uint8_t pattern[8])
{
    index &= 0x07u; // Only 0..7 valid
    lcd_ll_command((uint8_t)(LCD_CMD_SET_CGRAM_ADDR | (index << 3)));
    for (uint8_t i = 0; i < 8u; ++i)
    {
        lcd_ll_write_char((char)pattern[i]);
    }
}

//--------------------------------- End of file ------------------------------//