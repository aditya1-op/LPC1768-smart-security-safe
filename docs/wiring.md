# Wiring: ALS-SDA-ARMCTXM3-01 LPC1768 trainer

This mapping follows the later viva guide supplied for the original kit project. Confirm connector orientation, pin 1 and board revision before power-on. Header names are board-specific, not LPC1768 package pin names.

## Controller and peripheral connections

| Peripheral | Trainer cable / header | LPC1768 GPIO | Signal |
|---|---|---|---|
| LCD | CNA → CNAD | P0.4 | D4 |
| LCD | Same cable | P0.5 | D5 |
| LCD | Same cable | P0.6 | D6 |
| LCD | Same cable | P0.7 | D7 |
| LCD | Same cable | P0.8 | RS |
| LCD | Same cable | P0.9 | EN |
| Buzzer | CNB → CNA5; controller signal pin 8 | P2.13 | Active-high enable assumed |
| Keypad | CND → CNB3; CND pins 1–4 | P0.23–P0.26 | Columns 1–4, inputs with pull-ups |
| Keypad | Same cable; CND pins 5–6 | P0.27–P0.28 | Rows 1–2 |
| Keypad | Same cable; CND pins 7–8 | P2.0–P2.1 | Rows 3–4 |
| HC-SR04 | CNC pin 1 | P0.15 | Echo, through level conversion |
| HC-SR04 | CNC pin 2 | P0.16 | Trigger |
| MG90S | CNC pin 3 | P0.17 | Servo signal |
| Sensor and servo | CNC pin 10 | GND | Common signal ground |

LCD data is four-bit mode; **R/W must be grounded**. The project guide identifies LCD jumper JP16 and buzzer jumper JP4 at pins 1–2; confirm those settings against the trainer schematic. A bare passive buzzer needs an audio-frequency drive and will not work like the assumed active buzzer module.

## Power and signal levels

- Power the trainer through its intended power input. The guide identifies CN8 as the board 5 V input and CN9 as UART, not a second power input; verify the labels on your board.
- Supply the servo and HC-SR04 from an appropriately rated regulated 5 V source. Connect that source's ground to trainer ground. Do not connect an external 5 V rail to the trainer 3.3 V rail.
- Keep the servo's supply current out of GPIO pins and the MCU's 3.3 V output. Add local decoupling appropriate to the servo supply and check for resets during motion.
- Reduce HC-SR04 Echo to about 3.3 V before P0.15, using a suitable level shifter or a divider: Echo → 1 kΩ → P0.15 node → 2 kΩ → GND. Confirm the node voltage with the sensor powered.
- Confirm the sensor accepts the trainer's 3.3 V Trigger level; use a suitable buffer if the actual module needs one.
- Verify the LCD module's input-level compatibility with the trainer interface. Grounded R/W prevents the LCD from driving its data lines back into the MCU.

## Why the keypad scan is active-low

P0.27 and P0.28 are fixed open-drain pins. The firmware sets the selected row's output latch low and makes that row an output. All other rows are inputs. Column pull-ups hold unpressed columns high; a pressed key pulls its column low. No row has to source a high level. The scanner rejects multiple simultaneously detected keys and waits for release before accepting another press.

The logical layout is:

| Row | Column 1 | Column 2 | Column 3 | Column 4 |
|---|---|---|---|---|
| 1 | 1 | 2 | 3 | A |
| 2 | 4 | 5 | 6 | B |
| 3 | 7 | 8 | 9 | C |
| 4 | * | 0 | # | D |

If your physical keypad is rotated or wired in a different order, correct the mapping in `keypad_raw()` after testing each key.

## Servo calibration

Defaults preserve the guide's 1000 µs lock and 1500 µs unlock commands with a 20 ms frame. These values are pulse widths, not guaranteed angles. Test with the latch disconnected first. Adjust `SERVO_LOCK_US` and `SERVO_UNLOCK_US` to reach the required positions without forcing the mechanism against its stops. The driver clamps requested pulses to 900–2100 µs.

P0.17 is used as a GPIO with Timer0 interrupts; this implementation does not configure that pin as a PWM1 output. Do not enable another Timer0, SysTick, or EINT3 handler in the same project.
