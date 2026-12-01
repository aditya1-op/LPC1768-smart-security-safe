# Validation record and hardware acceptance

## Checks completed for this revision

Date: 1 December 2026.

| Check | Result | What it establishes |
|---|---|---|
| GCC C99 build of portable state machine with `-Wall -Wextra -Werror -pedantic` | Passed | Logic and test source compile without warnings |
| Native state-machine test execution | Passed | Assertions listed below hold for tested inputs |
| AddressSanitizer and UndefinedBehaviorSanitizer execution | Passed with leak detection disabled | No reported address/undefined-behavior errors in these test paths; leak detection is incompatible with this execution environment |
| Host GCC syntax check of `board.c` and `main.c` against NXP LPC17xx/CMSIS headers | Passed | Peripheral register names and C types resolve; this is not an ARM build |
| Arm GNU Cortex-M3 compile and link | Passed in GitHub Actions | Builds all application sources with LPC1768 device support and checks the linked interrupt vectors |
| Keil target compile and link | Pending | Requires the intended Keil device support and compiler |
| Revised firmware flashed onto physical LPC1768 | Pending | Requires the actual trainer and peripherals |

Native tests cover initial locked state, rejection of invalid presence samples, consecutive close detection, valid and wrong PINs, partial and overlong submissions, ignored non-numeric keys, input clearing, fixed entry timeout, exact deadline precedence, five-second relock, persistent failures across move-away/timeouts, alarm and cooldown, lockout bypass attempts, distance hysteresis, missing-echo re-arming, and millisecond wraparound.

The driver syntax check used `LPC17xx.h` and `system_LPC17xx.h` from ARMmbed/mbed-os `targets/TARGET_NXP/TARGET_LPC176X/device/`, and its `cmsis/CMSIS_5/CMSIS/TARGET_CORTEX_M/Include/` headers. GCC was run with `-fsyntax-only`; host-pointer-width warnings in vendor headers were suppressed. The separate Arm GNU job assembles the vendor startup and links the firmware using the LPC1768 memory map. That validation build uses bare-metal Newlib stubs and emits warnings for unused file I/O syscalls. Vendor files are downloaded at a pinned revision for CI.

The original project is described as implemented on the kit in the supplied material and by the team. No fresh measurements or live observations of this revised code are claimed. No percentage improvement or measured reliability figure is available.

## Hardware acceptance checklist

Perform these checks before describing the revised firmware as hardware-tested. Record actual readings, board revision, compiler version, firmware commit, and any mapping changes.

| Step | Procedure | Expected result |
|---|---|---|
| 1 | Check supply, common ground and Echo level before connecting signal pins | Correct rails; Echo safely interfaced; no short circuits |
| 2 | Build target, inspect vectors and flash with servo linkage detached | No build errors; correct interrupt handlers; no reset loop |
| 3 | Measure P0.17 with a scope or logic analyzer | Approximately 20 ms frame; lock and unlock pulses match calibration |
| 4 | Test every keypad button, held keys, bouncing and two-key chords | Correct characters; one event per press; chords rejected |
| 5 | Power on with nobody nearby | Standby; lock command; buzzer off |
| 6 | Approach with a target in the 2–20 cm region | Prompt after two valid close readings |
| 7 | Enter `1234#` | Unlock command, then relock command after approximately five seconds |
| 8 | Enter `12345#` and a partial PIN followed by `#` | Both rejected; no accidental unlock |
| 9 | Try clearing and typing repeatedly for fifteen seconds | Entry expires from the original prompt time |
| 10 | Submit a wrong PIN; time out; move away and retry twice incorrectly | Third failure still activates alarm |
| 11 | Enter the correct PIN during alarm and cooldown | Access remains blocked; alarm about ten seconds, then cooldown about twenty seconds |
| 12 | Stay near after relock, then move beyond 25 cm | No immediate retrigger; re-arm after three away readings |
| 13 | Disconnect Echo, then hold it high through a suitable source/interface | No indefinite wait or false unlock; normal processing continues |
| 14 | Reconnect the calibrated latch; observe supply voltage during movement | No stall, brownout or unexpected reset; travel matches the mechanism |
| 15 | Reset/power-cycle while latched and while open | Document physical behavior; firmware resets attempt history and commands lock on restart |

Relock is based on time, not a door-closed input. Keep the mechanism clear during tests. If the door is open, the firmware still issues its lock pulse. A door switch and position feedback are future changes, not features of this release.

## Demo recording

Use a short continuous clip showing the real kit, approach detection, masked input, valid unlock/relock, then failed attempts and alarm. If the clip shows the original firmware, label it as the original kit demonstration. Keep personal PINs and unrelated student information out of the frame. Do not use a software animation as evidence of hardware testing.
