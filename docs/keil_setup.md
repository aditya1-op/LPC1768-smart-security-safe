# Build and run with Keil µVision

The deliverable is complete application C source. A target executable additionally requires Keil's LPC1768 device/startup support. No target binary is supplied, because this revised firmware has not been built with the user's Keil installation or flashed onto the board.

1. Create a new µVision project and select **NXP LPC1768**. Install the matching device support if it is not listed.
2. Add the device startup and system support. Depending on your Keil version these may be selected through Run-Time Environment or added as `startup_LPC17xx.s` and `system_LPC17xx.c`. Use the startup variant for your compiler. Do not add duplicate copies.
3. Add exactly these application sources: `src/main.c`, `src/board.c`, and `src/safe_logic.c`. Do not add `tests/test_logic.c` to the embedded target because it has its own host-test `main()`.
4. Add `include/` and the device/CMSIS header directories to the C include paths. Use matching `LPC17xx.h`, `system_LPC17xx.h`, and Cortex-M3 CMSIS headers from the device support. Enable C99 or later.
5. Check the system source's oscillator and PLL settings against your trainer. Startup must call `SystemInit()` before `main()`. `SystemCoreClockUpdate()` must report the true core clock. Timer0 uses CCLK directly and derives a 1 MHz tick; this implementation requires a core clock that is an integer multiple of 1 MHz.
6. Check the interrupt vector names resolve to `SysTick_Handler`, `TIMER0_IRQHandler`, and `EINT3_IRQHandler` in `board.c`. Remove conflicting handlers from other lab examples. This standalone program owns those peripherals.
7. Build and inspect errors/warnings. Select the programmer/debug adapter you actually use and the matching LPC1768 flash algorithm. If your lab uses UART ISP instead, enable HEX generation and follow its established ISP/Flash Magic procedure and boot jumper sequence.
8. Check [wiring](wiring.md) with power off, then follow the [hardware acceptance checklist](testing.md). Start with the servo disconnected from the latch.

## Useful configuration

Edit `include/safe_config.h` before building:

| Setting | Default | Meaning |
|---|---|---|
| `SAFE_PIN` | `"1234"` | Four-digit demonstration PIN |
| `ENTRY_TIMEOUT_MS` | 15000 | Fixed total entry window |
| `MAX_FAILURES` | 3 | Incorrect submissions before alarm |
| `UNLOCK_TIME_MS` | 5000 | Time commanded unlocked |
| `ALARM_TIME_MS` | 10000 | Buzzer-on interval |
| `COOLDOWN_TIME_MS` | 20000 | Additional blocked interval |
| `PRESENCE_CM` / `REARM_CM` | 20 / 25 | Detection and re-arm thresholds |
| `SERVO_LOCK_US` / `SERVO_UNLOCK_US` | 1000 / 1500 | Calibrate for your mechanism |

Keep the PIN length at four and `MAX_FAILURES` between one and nine for this LCD layout. Use only digits in the configured PIN. Servo pulse values must stay inside the driver's 900–2100 µs clamp. If you alter timing or PIN defaults, update the corresponding test expectations and documentation.

A GPIO-only simulator cannot establish that an ultrasonic sensor, LCD, keypad, or servo works electrically. Host tests verify the state machine; on-kit tests are required for the complete system.
