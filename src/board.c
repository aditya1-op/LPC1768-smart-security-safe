#include <LPC17xx.h>
#include "board.h"
#include "safe_config.h"

#define LCD_DATA       (15u << 4)
#define LCD_RS         (1u << 8)
#define LCD_EN         (1u << 9)
#define ECHO_PIN       (1u << 15)
#define TRIG_PIN       (1u << 16)
#define SERVO_PIN      (1u << 17)
#define BUZZER_PIN     (1u << 13) /* Port 2 */
#define COLS           (15u << 23)
#define ROWS0          ((1u << 27) | (1u << 28))
#define ROWS2          ((1u << 0) | (1u << 1))

static volatile uint32_t milliseconds;
static volatile uint32_t servo_requested_us = SERVO_LOCK_US;
static uint32_t servo_active_us = SERVO_LOCK_US;
static int servo_high;
static volatile uint32_t echo_start, echo_width;
static volatile unsigned int echo_armed, echo_wait_fall, echo_done, echo_bad;

uint32_t board_millis(void) { return milliseconds; }
void SysTick_Handler(void) { milliseconds++; }

static void delay_us(uint32_t us)
{
    uint32_t started = LPC_TIM0->TC;
    while ((uint32_t)(LPC_TIM0->TC - started) < us) { }
}

void board_servo(unsigned int pulse_us)
{
    if (pulse_us < 900) pulse_us = 900;
    if (pulse_us > 2100) pulse_us = 2100;
    servo_requested_us = pulse_us; /* Aligned Cortex-M3 word store. */
}

void board_buzzer(int on)
{
    if (on) LPC_GPIO2->FIOSET = BUZZER_PIN;
    else LPC_GPIO2->FIOCLR = BUZZER_PIN;
}

void TIMER0_IRQHandler(void)
{
    uint32_t interval;
    if (LPC_TIM0->IR & 1u) {
        LPC_TIM0->IR = 1u; /* Write-one-to-clear; not read/modify/write. */
        if (servo_high) {
            LPC_GPIO0->FIOCLR = SERVO_PIN;
            servo_high = 0;
            interval = SERVO_PERIOD_US - servo_active_us;
        } else {
            servo_active_us = servo_requested_us;
            LPC_GPIO0->FIOSET = SERVO_PIN;
            servo_high = 1;
            interval = servo_active_us;
        }
        LPC_TIM0->MR0 += interval;
        /* Recover if an unusually delayed interrupt missed its next deadline. */
        if ((int32_t)(LPC_TIM0->MR0 - LPC_TIM0->TC) <= 0) {
            LPC_GPIO0->FIOCLR = SERVO_PIN;
            servo_high = 0;
            LPC_TIM0->MR0 = LPC_TIM0->TC + SERVO_PERIOD_US;
        }
    }
}

void EINT3_IRQHandler(void)
{
    uint32_t rise = LPC_GPIOINT->IO0IntStatR & ECHO_PIN;
    uint32_t fall = LPC_GPIOINT->IO0IntStatF & ECHO_PIN;
    uint32_t now = LPC_TIM0->TC;
    LPC_GPIOINT->IO0IntClr = rise | fall;
    if (!echo_armed || echo_done) return;
    if (rise && fall) {
        echo_bad = 1;
        echo_done = 1;
    } else if (rise && !echo_wait_fall) {
        echo_start = now;
        echo_wait_fall = 1;
    } else if (fall && echo_wait_fall) {
        echo_width = now - echo_start;
        echo_done = 1;
    }
}

int sonar_poll(unsigned int *distance_cm, int *valid)
{
    static uint32_t last_trigger_ms, trigger_us;
    static int busy;
    uint32_t now = board_millis(), mask, width = 0;
    int finished = 0, bad = 0;
    if (busy) {
        mask = __get_PRIMASK();
        __disable_irq();
        if (echo_done) {
            width = echo_width;
            bad = (int)echo_bad;
            finished = 1;
        } else if ((uint32_t)(LPC_TIM0->TC - trigger_us) >= SONAR_TIMEOUT_US) {
            finished = bad = 1;
        }
        if (finished) {
            echo_armed = echo_done = echo_wait_fall = 0;
            busy = 0;
        }
        __set_PRIMASK(mask);
        if (finished) {
            *valid = !bad && width >= 116 && width <= 23200;
            *distance_cm = *valid ? (unsigned int)(width / 58) : 0;
            return 1;
        }
    }
    if (!busy && (uint32_t)(now - last_trigger_ms) >= SONAR_INTERVAL_MS) {
        last_trigger_ms = now;
        if (LPC_GPIO0->FIOPIN & ECHO_PIN) {
            *valid = 0; *distance_cm = 0; /* Stuck-high input, no new trigger. */
            return 1;
        }
        mask = __get_PRIMASK();
        __disable_irq();
        LPC_GPIOINT->IO0IntClr = ECHO_PIN;
        echo_done = echo_bad = echo_wait_fall = 0;
        echo_armed = 1;
        trigger_us = LPC_TIM0->TC;
        busy = 1;
        __set_PRIMASK(mask);
        LPC_GPIO0->FIOSET = TRIG_PIN;
        delay_us(12);
        LPC_GPIO0->FIOCLR = TRIG_PIN;
    }
    return 0;
}

static void rows_release(void)
{
    LPC_GPIO0->FIODIR &= ~ROWS0;
    LPC_GPIO2->FIODIR &= ~ROWS2;
}

static char keypad_raw(void)
{
    static const char keys[4][4] = {
        {'1','2','3','A'}, {'4','5','6','B'},
        {'7','8','9','C'}, {'*','0','#','D'}
    };
    unsigned int row, column, pressed, count = 0;
    char found = 0;
    for (row = 0; row < 4; row++) {
        rows_release();
        /* Output latches stay LOW. Other rows are inputs, avoiding contention.
           P0.27/P0.28 are permanently open-drain: never assume a driven HIGH. */
        if (row < 2) LPC_GPIO0->FIODIR |= 1u << (27 + row);
        else LPC_GPIO2->FIODIR |= 1u << (row - 2);
        delay_us(5);
        pressed = ((~LPC_GPIO0->FIOPIN) >> 23) & 15u;
        for (column = 0; column < 4; column++) {
            if (pressed & (1u << column)) {
                found = keys[row][column];
                count++;
            }
        }
    }
    rows_release();
    if (count > 1) return '!'; /* Reject ambiguous chords/ghost patterns. */
    return found;
}

char keypad_event(void)
{
    static uint32_t last_scan, changed_at;
    static char candidate;
    static int held;
    uint32_t now = board_millis();
    char raw;
    if ((uint32_t)(now - last_scan) < 5) return 0;
    last_scan = now;
    raw = keypad_raw();
    if (raw == '!') held = 1; /* Require a clean release after any chord. */
    if (raw != candidate) { candidate = raw; changed_at = now; }
    if ((uint32_t)(now - changed_at) < KEY_DEBOUNCE_MS) return 0;
    if (!candidate) held = 0;
    else if (candidate != '!' && !held) { held = 1; return candidate; }
    return 0;
}

static void lcd_nibble(unsigned int value)
{
    LPC_GPIO0->FIOCLR = LCD_DATA;
    LPC_GPIO0->FIOSET = (value & 15u) << 4;
    delay_us(1); /* LCD data setup time before EN rises. */
    LPC_GPIO0->FIOSET = LCD_EN;
    delay_us(2);
    LPC_GPIO0->FIOCLR = LCD_EN;
    delay_us(2);
}

static void lcd_write(unsigned int value, int data)
{
    if (data) LPC_GPIO0->FIOSET = LCD_RS;
    else LPC_GPIO0->FIOCLR = LCD_RS;
    lcd_nibble(value >> 4);
    lcd_nibble(value);
    delay_us(!data && (value == 1 || value == 2) ? 2000 : 50);
}

void lcd_show(const char *line1, const char *line2)
{
    unsigned int row, column;
    const char *text;
    for (row = 0; row < 2; row++) {
        text = row == 0 ? line1 : line2;
        lcd_write(row == 0 ? 0x80 : 0xC0, 0);
        for (column = 0; column < 16; column++) {
            if (*text) lcd_write((unsigned char)*text++, 1);
            else lcd_write(' ', 1);
        }
    }
}

static void lcd_init(void)
{
    delay_us(20000);
    lcd_nibble(3); delay_us(5000);
    lcd_nibble(3); delay_us(200);
    lcd_nibble(3); delay_us(200);
    lcd_nibble(2); delay_us(200);
    lcd_write(0x28, 0); /* Four-bit, two-line. LCD R/W must be grounded. */
    lcd_write(0x0C, 0);
    lcd_write(0x06, 0);
    lcd_write(0x01, 0);
}

void board_init(void)
{
    SystemCoreClockUpdate();
    LPC_SC->PCONP |= (1u << 15) | (1u << 1);
    /* All selected pins are GPIO. No pin is shared between peripherals. */
    LPC_PINCON->PINSEL0 &= ~((0xFFFu << 8) | (3u << 30));
    LPC_PINCON->PINSEL1 &= ~(15u | (0xFFFu << 14));
    LPC_PINCON->PINSEL4 &= ~(15u | (3u << 26));
    LPC_PINCON->PINMODE1 &= ~(255u << 14); /* Column inputs P0.23..26: pull-up. */
    LPC_PINCON->PINMODE0 = (LPC_PINCON->PINMODE0 & ~(3u << 30)) | (3u << 30);
    LPC_PINCON->PINMODE4 = (LPC_PINCON->PINMODE4 & ~15u) | 10u; /* Rows P2.0/1: no pull. */
    LPC_PINCON->PINMODE_OD0 &= ~(LCD_DATA | LCD_RS | LCD_EN | TRIG_PIN | SERVO_PIN);
    LPC_PINCON->PINMODE_OD2 &= ~(ROWS2 | BUZZER_PIN);
    LPC_GPIO0->FIOCLR = LCD_DATA | LCD_RS | LCD_EN | TRIG_PIN | SERVO_PIN | ROWS0;
    LPC_GPIO2->FIOCLR = ROWS2 | BUZZER_PIN;
    LPC_GPIO0->FIODIR &= ~(ECHO_PIN | COLS | ROWS0);
    LPC_GPIO0->FIODIR |= LCD_DATA | LCD_RS | LCD_EN | TRIG_PIN | SERVO_PIN;
    LPC_GPIO2->FIODIR = (LPC_GPIO2->FIODIR & ~ROWS2) | BUZZER_PIN;

    /* Timer0 is a free-running 1 MHz clock; MR0 interrupts create servo pulses. */
    LPC_SC->PCLKSEL0 = (LPC_SC->PCLKSEL0 & ~(3u << 2)) | (1u << 2);
    LPC_TIM0->TCR = 2;
    LPC_TIM0->CTCR = 0;
    if (SystemCoreClock < 1000000 || SystemCoreClock % 1000000 != 0) {
        while (1) { } /* Unsupported clock: stop without emitting servo pulses. */
    }
    LPC_TIM0->PR = SystemCoreClock / 1000000 - 1;
    LPC_TIM0->MCR = 1; /* Interrupt only: never reset TC on a match. */
    LPC_TIM0->IR = 0x3F;
    LPC_TIM0->MR0 = 1000;
    NVIC_SetPriority(TIMER0_IRQn, 1);
    NVIC_EnableIRQ(TIMER0_IRQn);
    LPC_TIM0->TCR = 1;

    LPC_GPIOINT->IO0IntClr = ECHO_PIN;
    LPC_GPIOINT->IO0IntEnR |= ECHO_PIN;
    LPC_GPIOINT->IO0IntEnF |= ECHO_PIN;
    NVIC_SetPriority(EINT3_IRQn, 2);
    NVIC_EnableIRQ(EINT3_IRQn);
    if (SysTick_Config(SystemCoreClock / 1000)) while (1) { }
    NVIC_SetPriority(SysTick_IRQn, 3);
    lcd_init();
}
