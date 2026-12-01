# LPC1768 Smart Security Safe

A proximity-triggered PIN-access prototype built around the **LPC1768 ARM Cortex-M3** training kit, an HC-SR04 ultrasonic sensor, a 4×4 keypad, a 16×2 LCD, an MG90S servo, and a buzzer.

**Project status:** our original group project was implemented on the embedded kit. This repository provides a revised, reconstructed firmware implementation based on the project synopsis and viva guide. The control logic passes host tests, and GitHub Actions compiles and links the full firmware for Cortex-M3 with Arm GNU. The revised firmware still needs a Keil target build and validation on the actual kit. The original complete source was not available for a line-by-line comparison.

## Operation

1. Start with the servo commanded to its lock position.
2. Two consecutive valid distance readings at 2–20 cm enable PIN entry.
3. Enter the demo PIN `1234`, then press `#`. `*` clears the current input; A–D are ignored.
4. A correct PIN commands unlock for five seconds, then commands relock.
5. Three incorrect submissions trigger a ten-second alarm, followed by a twenty-second cooldown. A correct PIN cannot bypass these states.
6. After unlocking, timeout, or cooldown, three away/no-echo readings re-arm proximity detection. A new valid close detection is required before another entry session.

The entry window is fifteen seconds from the prompt. Key presses and incorrect submissions do not restart it. Incomplete or overlong PIN submissions count as incorrect attempts. Failures survive an entry timeout and moving away; successful entry or completion of cooldown clears them. Power cycling clears RAM, including the failure count.

## Improvements in this revision

| Area | Revised behavior |
|---|---|
| Timing | State-based deadlines; no multi-second delay loops in application logic |
| Keypad | Active-low scanning compatible with open-drain P0.27/P0.28; debounce and release detection |
| Input validation | Extra digits cannot silently reduce to a correct four-digit PIN; ambiguous multi-key input is rejected |
| Proximity | Consecutive readings and separate 20 cm entry / 25 cm re-arm thresholds |
| Echo measurement | GPIO edge interrupts and a 30 ms timeout instead of waiting indefinitely for a sensor |
| Actuator | Timer interrupt produces a continuous servo pulse train on the existing P0.17 connection |
| Maintainability | Separate board drivers, control logic, configuration, and repeatable tests |

These are software changes, not measured claims of improved security, reliability, or power consumption.

## Files and quick start

- `src/main.c`: application loop and LCD status.
- `src/board.c`: GPIO, keypad, LCD, ultrasonic measurement, servo timing and buzzer.
- `src/safe_logic.c`: independent state machine.
- `include/safe_config.h`: PIN, pulse widths, thresholds and timings.
- [Wiring](docs/wiring.md): controller pins, FRC cable routing and power connections.
- [Keil setup](docs/keil_setup.md): files, startup requirements and flashing checklist.
- [Validation](docs/testing.md): completed checks and hardware acceptance procedure.

Start with the wiring document and Keil setup. The repository intentionally does not bundle vendor startup files, CMSIS headers, or an unverified `.uvprojx`; use the LPC1768 device support installed in your Keil environment.

Run the portable tests on a computer with GCC:

```sh
make test
```

Or compile directly:

```sh
gcc -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude src/safe_logic.c tests/test_logic.c -o test_logic
./test_logic
```

## Timing and design

SysTick provides a one-millisecond application clock. Timer0 runs continuously at 1 MHz; match interrupts schedule servo edges, and GPIO interrupts timestamp ultrasonic echo edges. The main loop scans the keypad, processes distance results and advances the state machine. Short LCD and trigger delays remain; the firmware is cooperative, not an RTOS or a hard real-time guarantee. The highest-priority servo interrupt can add some echo timestamp jitter.

```mermaid
stateDiagram-v2
    [*] --> Standby
    Standby --> Entry: Two close readings
    Entry --> Unlocked: Correct PIN
    Entry --> Alarm: Third failure
    Entry --> Rearm: Entry timeout
    Unlocked --> Rearm: Five seconds
    Alarm --> Cooldown: Ten seconds
    Cooldown --> Rearm: Twenty seconds
    Rearm --> Standby: Three away or invalid readings
```

A no-echo result may mean an absent target or a disconnected sensor. It can re-arm detection but cannot enable PIN entry or unlock the safe.

## Limits and next steps

This is an educational access-control prototype. The PIN is stored in firmware, attempts are not retained across reset, and there is no door-position or latch-position feedback. LCD text describes the commanded state; it does not prove the mechanism is physically secured. Automatic relock is time-based, including if the door remains open. Servo travel and buzzer polarity must be checked on the actual hardware.

Practical future extensions are a door switch, latch feedback, persistent attempt tracking with flash-wear handling, and a deliberate PIN-change workflow. They are not implemented here. The proposed early PIR/LED design is not presented as part of the later HC-SR04 hardware build.

## Team and sources

Original project team: **Aditya Shenoy B, Krithi S Kulal, and Aditi Jindal**. This revision does not assign individual roles that were not documented.

Project behavior and trainer wiring were reconstructed from the supplied *Smart Security Safe Synopsis With Algorithm* and *LPC1768 ESDL Complete Viva Study Guide*. The later guide was used when the hardware descriptions differed. These documents are not redistributed here.

Device reference: NXP **UM10360, LPC17xx User Manual**, particularly pin configuration, GPIO interrupts, Timer0 and system clock chapters. See the [NXP LPC1768 product page](https://www.nxp.com/products/LPC1768FBD100) for manufacturer documentation. Verify the exact trainer revision against its manual before connecting cables.
