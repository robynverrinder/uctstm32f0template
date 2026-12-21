/**
 * @file    lcd_ll.c
 * @brief   HD44780-compatible LCD driver (4-bit), register level.
 *
 * @details
 * How the LCD is driven:
 *  - Each byte goes as two 4-bit nibbles on D7..D4, high nibble first.
 *  - RS says what the byte is: 0 = command (clear, move cursor ...),
 *    1 = data (a character code).
 *  - The LCD reads D7..D4 and RS on the falling edge of EN, so the driver
 *    sets the data lines, raises EN, waits, then lowers it.
 *  - The R/W line is tied to GND on the board (write only), so the driver
 *    cannot read the busy flag and waits a fixed time after each byte instead.
 *
 * Pins are driven through BSRR, which sets or clears single pins in one write.
 * A read-modify-write of ODR could be interrupted by an interrupt handler
 * that changes another pin of the same port, and one of the two changes
 * would then be lost. BSRR cannot lose either: bits 15..0 set pins, bits
 * 31..16 clear them, and pins whose bits are 0 are left alone.
 *
 * @author  Robyn Verrinder
 * @date    December 2026
 * @version 2.0
 */

//------------------------------ Includes ------------------------------------//
#include <stddef.h>         // NULL
#include "stm32f0xx.h"
#include "lcd_ll.h"

//------------------------------ Pin helpers ---------------------------------//
/**
 * @brief Drive one pin high or low through BSRR.
 * @param port  GPIOA, GPIOB or GPIOC
 * @param pin   Pin number 0 to 15
 * @param level 0 = low, anything else = high
 */
static void lcd_pin_write(GPIO_TypeDef *port, uint32_t pin, uint32_t level)
{
    if (level != 0U)
    {
        port->BSRR = (1UL << pin);           // bits 15..0: set
    }
    else
    {
        port->BSRR = (1UL << (pin + 16U));   // bits 31..16: reset
    }
}

/**
 * @brief Make one pin a push-pull output, low speed, no pull-up or pull-down.
 * @details Each pin has two MODER bits (01 = output) and two PUPDR bits
 *          (00 = none) at 2 x pin, and one OTYPER bit (0 = push-pull).
 *          Only this pin's bits change.
 */
static void lcd_pin_output(GPIO_TypeDef *port, uint32_t pin)
{
    port->MODER   = (port->MODER   & ~(3UL << (2U * pin))) | (1UL << (2U * pin));
    port->OTYPER &= ~(1UL << pin);
    port->OSPEEDR &= ~(3UL << (2U * pin));
    port->PUPDR  &= ~(3UL << (2U * pin));
}

//------------------------------ Timebase (SysTick) --------------------------//
/** Core clock cycles per microsecond: 8 at 8 MHz, 48 at 48 MHz. */
static uint32_t s_cycles_per_us = 1U;

/**
 * @brief SysTick as a free-running 24-bit down-counter on the core clock.
 * @details No interrupt: lcd_delay_us() only reads VAL. The cycles per
 *          microsecond come from SystemCoreClock, which SystemClock_Config()
 *          sets, so the delays are right at 8 MHz or 48 MHz.
 */
void lcd_ll_timebase_init(void)
{
    SysTick->CTRL = 0U;                       // stop SysTick while changing it
    SysTick->LOAD = 0x00FFFFFFU;              // largest 24-bit reload
    SysTick->VAL  = 0U;                       // any write clears the counter
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    s_cycles_per_us = SystemCoreClock / 1000000U;
    if (s_cycles_per_us == 0U)
    {
        s_cycles_per_us = 1U;
    }
}

/**
 * @brief Wait at least @p us microseconds (blocking).
 * @details Adds up the cycles SysTick has counted down since the last read,
 *          allowing for the counter wrapping from 0 back to LOAD.
 */
static void lcd_delay_us(uint32_t us)
{
    uint32_t remaining = us * s_cycles_per_us;      // 40 ms at 48 MHz fits easily
    uint32_t reload    = SysTick->LOAD + 1U;
    uint32_t last      = SysTick->VAL;

    while (remaining > 0U)
    {
        uint32_t now     = SysTick->VAL;
        uint32_t elapsed = (last >= now) ? (last - now) : (last + reload - now);

        if (elapsed >= remaining)
        {
            break;
        }
        remaining -= elapsed;
        last = now;
    }
}

//------------------------------ Byte transfer -------------------------------//
/**
 * @brief Put a nibble on D7..D4 and latch it with a pulse on EN.
 * @param nibble Bits 3..0 go to D7..D4.
 * @details EN must be high for at least 450 ns; 1 us is used. Most commands
 *          take 37 us to run, so the driver then waits 50 us.
 */
static void lcd_write_nibble(uint8_t nibble)
{
    lcd_pin_write(LCD_D4_PORT, LCD_D4_PIN, nibble & 0x01U);
    lcd_pin_write(LCD_D5_PORT, LCD_D5_PIN, nibble & 0x02U);
    lcd_pin_write(LCD_D6_PORT, LCD_D6_PIN, nibble & 0x04U);
    lcd_pin_write(LCD_D7_PORT, LCD_D7_PIN, nibble & 0x08U);

    lcd_pin_write(LCD_EN_PORT, LCD_EN_PIN, 1U);
    lcd_delay_us(1U);                               // EN high >= 450 ns
    lcd_pin_write(LCD_EN_PORT, LCD_EN_PIN, 0U);     // falling edge latches
    lcd_delay_us(80U);                              // command runs (37 to 53 us)
}

/**
 * @brief Send a byte as two nibbles, high nibble first.
 * @param value The byte.
 * @param rs    0 = command, 1 = character data.
 */
static void lcd_write_byte(uint8_t value, uint8_t rs)
{
    lcd_pin_write(LCD_RS_PORT, LCD_RS_PIN, rs);
    lcd_write_nibble((uint8_t)(value >> 4));        // high nibble
    lcd_write_nibble((uint8_t)(value & 0x0FU));     // low nibble
}

/**
 * @brief Put the LCD back into 4-bit mode from any state, then set it to
 *        2 lines and 5x8 dots.
 * @details The LCD may be in 8-bit mode, or in 4-bit mode with half a byte
 *          already taken in. Sending 0x3 three times leaves it in 8-bit mode
 *          whichever state it was in; 0x2 then switches it to 4-bit mode with
 *          the next nibble as the high half of a byte. The first 0x3 may
 *          complete a stray byte (even "clear", 2.2 ms), so 5 ms follow it.
 *          RS = 0: these are commands. Takes about 5.5 ms.
 */
static void lcd_resync(void)
{
    lcd_pin_write(LCD_RS_PORT, LCD_RS_PIN, 0U);
    lcd_write_nibble(0x03U);  lcd_delay_us(5000U);
    lcd_write_nibble(0x03U);  lcd_delay_us(150U);
    lcd_write_nibble(0x03U);  lcd_delay_us(150U);
    lcd_write_nibble(0x02U);
    lcd_ll_command(LCD_CMD_FUNCTION_SET | LCD_4BIT | LCD_2LINE | LCD_5x8DOTS);
}

//------------------------------ Public API ----------------------------------//
/**
 * @brief Pins, timebase and the HD44780 power-on sequence.
 * @details
 *  (1) Clocks for ports A, B and C (RCC->AHBENR).
 *  (2) The six pins as outputs, all low.
 *  (3) SysTick timebase from SystemCoreClock.
 *  (4) Wait LCD_POWER_UP_MS (500 ms). The datasheet needs only 40 ms, but on
 *      the UCT board the ST-LINK connects to the chip shortly after USB is
 *      plugged in and disturbs a start-up sequence sent any earlier: the LCD
 *      then shows rubbish until reset. Black blocks on line 1 during this
 *      wait are normal: that is the LCD before it has been initialised.
 *  (5) The LCD may start in 8-bit mode or be half-way through a byte (after
 *      a debugger reset), so send 0x3 three times to force 8-bit mode, then
 *      0x2 to switch to 4-bit mode. From here every byte is two nibbles.
 *  (6) Function set, display off, clear, entry mode, display on.
 */
void lcd_ll_init(void)
{
    // (1) GPIO clocks: IOPAEN, IOPBEN, IOPCEN
    RCC->AHBENR |= RCC_AHBENR_GPIOAEN | RCC_AHBENR_GPIOBEN | RCC_AHBENR_GPIOCEN;

    // (2) Outputs, driven low first so EN never pulses by accident
    lcd_pin_write(LCD_RS_PORT, LCD_RS_PIN, 0U);
    lcd_pin_write(LCD_EN_PORT, LCD_EN_PIN, 0U);
    lcd_pin_write(LCD_D4_PORT, LCD_D4_PIN, 0U);
    lcd_pin_write(LCD_D5_PORT, LCD_D5_PIN, 0U);
    lcd_pin_write(LCD_D6_PORT, LCD_D6_PIN, 0U);
    lcd_pin_write(LCD_D7_PORT, LCD_D7_PIN, 0U);
    lcd_pin_output(LCD_RS_PORT, LCD_RS_PIN);
    lcd_pin_output(LCD_EN_PORT, LCD_EN_PIN);
    lcd_pin_output(LCD_D4_PORT, LCD_D4_PIN);
    lcd_pin_output(LCD_D5_PORT, LCD_D5_PIN);
    lcd_pin_output(LCD_D6_PORT, LCD_D6_PIN);
    lcd_pin_output(LCD_D7_PORT, LCD_D7_PIN);

    // (3) Delays follow the core clock
    lcd_ll_timebase_init();

    // (4) Start-up wait (see LCD_POWER_UP_MS in lcd_ll.h)
    for (uint32_t ms = 0U; ms < LCD_POWER_UP_MS; ms++)
    {
        lcd_delay_us(1000U);
    }

    // (5) Force a known state, then 4-bit mode, 2 lines, 5x8 dots
    lcd_resync();

    // (6) Display off; clear; cursor moves right;
    //     display on with no cursor and no blink
    lcd_ll_command(LCD_CMD_DISPLAY_CONTROL);
    lcd_ll_command(LCD_CMD_CLEAR_DISPLAY);
    lcd_ll_command(LCD_CMD_ENTRY_MODE_SET | LCD_ENTRY_INCREMENT);
    lcd_ll_command(LCD_CMD_DISPLAY_CONTROL | LCD_DISPLAY_ON);
}

/**
 * @brief Clear the display and put the cursor at line 1, column 0 (slow).
 * @details
 * Before clearing, the LCD is put back in step with lcd_resync(). The LCD
 * takes each byte as two nibbles and cannot tell which nibble is which, so
 * one stray or missed pulse on EN leaves it a nibble out: every character
 * after that is the low half of one byte joined to the high half of the next
 * ("EEE2" shows as "TTS#"). On the UCT board this happens when the ST-LINK
 * starts up on USB about 1 s after plug-in, after lcd_ll_init() has run.
 * Start each new screen with a clear, so resyncing here mends the
 * display at the next screen change. It costs about 6 ms per clear.
 */
void lcd_ll_clear(void)
{
    lcd_resync();
    lcd_ll_command(LCD_CMD_DISPLAY_CONTROL | LCD_DISPLAY_ON);
    lcd_ll_command(LCD_CMD_ENTRY_MODE_SET | LCD_ENTRY_INCREMENT);
    lcd_ll_command(LCD_CMD_CLEAR_DISPLAY);
}

/**
 * @brief Send a command; clear and home need 1.52 ms on paper, but about
 *        2.2 ms on a slow LCD (190 kHz oscillator), so 5 ms is used.
 *        The rest take 37 us.
 */
void lcd_ll_command(uint8_t cmd)
{
    lcd_write_byte(cmd, 0U);
    if ((cmd == LCD_CMD_CLEAR_DISPLAY) || (cmd == LCD_CMD_RETURN_HOME))
    {
        lcd_delay_us(5000U);
    }
}

void lcd_ll_write_char(char ch)
{
    lcd_write_byte((uint8_t)ch, 1U);
}

void lcd_ll_write_string(const char *s)
{
    if (s == NULL)
    {
        return;
    }
    while (*s != '\0')
    {
        lcd_ll_write_char(*s);
        s++;
    }
}

/**
 * @brief Line 0 starts at DDRAM address 0x00 and line 1 at 0x40, so the
 *        command is 0x80 | (line start + column).
 */
void lcd_ll_set_cursor(uint8_t row, uint8_t col)
{
    uint8_t address = (row == 0U) ? 0x00U : 0x40U;
    lcd_ll_command((uint8_t)(LCD_CMD_SET_DDRAM_ADDR | (address + (col & 0x3FU))));
}

void lcd_ll_print_at(uint8_t row, uint8_t col, const char *s)
{
    lcd_ll_set_cursor(row, col);
    lcd_ll_write_string(s);
}

/**
 * @brief Each slot is 8 bytes of CGRAM, so slot n starts at address 8n.
 *        After writing, the cursor is put back at line 1, column 0, because
 *        the LCD is still addressing CGRAM.
 */
void lcd_ll_create_char(uint8_t index, const uint8_t pattern[8])
{
    index &= 0x07U;
    lcd_ll_command((uint8_t)(LCD_CMD_SET_CGRAM_ADDR | (index << 3)));
    for (uint8_t i = 0U; i < 8U; i++)
    {
        lcd_write_byte((uint8_t)(pattern[i] & 0x1FU), 1U);
    }
    lcd_ll_command(LCD_LINE_ONE);
}

//--------------------------------- End of file ------------------------------//
