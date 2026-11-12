# Homework 5 · Stop the Counter!

## Project overview

*Stop the Counter!* is a reaction game built with an ESP32, a 74HC595 shift register, a four-digit seven-segment display, and a joystick. The display shows a target before each round. The player starts the countdown at `10.00` and presses the joystick button to stop as close to the target as possible. A perfect stop has an error of `0.00` and earns 1000 points.

## Tasks

### Required tasks

- **Initial target.** Show a target between 0 and 9999 at startup so the player can read it before starting a round.
- **Countdown.** Start above the target and use a speed that gives the player time to react. The assignment suggests roughly 3–10 seconds to reach the target. End the countdown automatically at zero.
- **Stopping and scoring.** Let the player stop the countdown during a round and retain the stopped value on the display. Compute the absolute difference from the target and report the target, stopped value, and error in the Serial Monitor.
- **Reset and replay.** Provide documented joystick controls for starting, stopping, and returning to the initial state. Use dead zones, input transition detection, and debouncing as appropriate to prevent unintended repeats.
- **Numeric formatting.** Suppress unnecessary leading zeros while keeping zero visible when it is the value being displayed.
- **Bitwise display control.** Encode segment patterns as bytes and manipulate them with bitwise operations. Drive the 74HC595 directly from the firmware.
- **Non-blocking timing.** Schedule the countdown, input handling, and display refresh independently using elapsed-time checks. Keep the display refreshed during play and joystick interaction.
- **Video demonstration.** Show the assembled circuit, the initial target, a complete round with the stopped value and calculated error, a reset and replay, and leading-zero suppression. Use the same wiring throughout and include the video or a working link in the README.

### Implemented bonus tasks

- **Decimal display.** Display the counter to two decimal places and set the decimal point using a segment bit mask.
- **Random targets.** Generate a target at startup and after each completed round.
- **Difficulty levels.** Provide three joystick-selectable countdown speeds.
- **RGB feedback.** Indicate stopping accuracy with green, yellow, or red based on the absolute error.
- **High score.** Retain the highest score in memory across rounds.
- **Display effects.** Blink the stopped value on the display after the round ends.

## Hardware and wiring

| Component | Signal | ESP32 GPIO |
| --- | --- | --- |
| 74HC595 | Data (DS) | 23 |
| 74HC595 | Shift clock (SHCP) | 18 |
| 74HC595 | Latch clock (STCP) | 22 |
| Seven-segment display | Digit select D1–D4 | 25, 26, 27, 33 |
| Joystick | X-axis (VRx) | 34 |
| Joystick | Y-axis (VRy) | 35 |
| Joystick | Push button (SW) | 32 |
| RGB LED | Red, green, blue | 5, 17, 16 |

The sketch is configured for a common-cathode display. Use a shared ground and power the 74HC595 and joystick from 3.3 V. The assignment recommends a 1 kΩ current-limiting resistor per display segment.

## Controls and game states

| State | Action | Result |
| --- | --- | --- |
| Standby | Move the joystick up | Start the countdown at `10.00`. |
| Standby | Move the joystick sideways | Open the difficulty menu. |
| Difficulty menu | Return to center, then move sideways | Cycle through Easy (`E`), Medium (shown as `n`), and Hard (`H`). |
| Difficulty menu | Move the joystick down | Return to standby with the selected difficulty. |
| Countdown | Press the joystick button | Stop the counter and evaluate the result. Reaching zero also ends the round. |
| Countdown or result | Move the joystick down | Return to standby. Canceling a countdown keeps the same target and leaves the score unchanged. |

Both axes are read at 12-bit resolution. On X, a reading of at least 3600 starts the countdown in standby, and a reading of 500 or below returns the game to standby from an active state. On the smoothed Y axis, readings of 500 or below select the previous difficulty and readings of at least 3600 select the next one while the menu is active. The menu re-arms when Y returns between those thresholds. The button uses `INPUT_PULLUP` and is active low. Its input must remain stable for 20 ms before the debounced state changes.

## Countdown, scoring, and feedback

The counter starts at 1000 internally. Each decrement reduces the displayed value by `0.01`. At startup and after each completed round, the sketch draws a random target from 0 to 699, displayed as `0.00` to `6.99`. The next target appears on return to standby. The table gives nominal times based on the number of decrements and the configured interval.

| Difficulty | Time per decrement | Nominal time from start to target |
| --- | ---: | ---: |
| Easy (default) | 10 ms | 3.01–10.00 s |
| Medium | 5 ms | 1.505–5.000 s |
| Hard | 1 ms | 0.301–1.000 s |

In the result state, the stopped value blinks with a nominal interval of 300 ms between visibility changes. The firmware computes the absolute difference between the stopped value and the target in internal units, then calculates the score as `1000 - error`. Scores range from 0 to 1000. A stop at `5.25` with a target of `5.20` gives an internal error of 5, displayed as `0.05` in the Serial Monitor, and a score of 995.

| Absolute error | RGB LED |
| --- | --- |
| 0.00–0.04 | Green |
| 0.05–1.00 | Yellow |
| Above 1.00 | Red |

The Serial Monitor runs at **115200 baud** and prints the target, stopped value, error, current score, high score, and next target. It prints the two scores as integers and the other values with two decimal places. The high score is kept in RAM across rounds and resets when the ESP32 restarts.

## Display and non-blocking timing

Each digit or letter is encoded as a `uint8_t` mask in segment order A–G and DP. The firmware uses a right shift and a bit mask to send each pattern to the 74HC595, most significant bit first. It sets the decimal point by combining the digit mask with the DP bit using bitwise OR.

The firmware multiplexes the numeric display by selecting one digit at a time, with a 2 ms refresh interval per position. For values below `10.00`, the scan starts subsequent cycles at the units position and keeps both fractional digits visible. For example, it displays `9.13` and `0.00`. The difficulty menu lights a single digit.

The main loop schedules display refresh with `millis()` and uses separate `micros()` timestamps for the countdown, button debounce, and result blinking. When the countdown interval elapses, the loop performs one decrement and records the current timestamp. These updates use elapsed-time checks instead of `delay()`.

## Running the project

Open the project in PlatformIO, build and upload it to the ESP32, then open the Serial Monitor at 115200 baud. Verify that the target appears before starting the first round.

## Project photos



<img width="2048" height="1536" alt="image" src="https://github.com/user-attachments/assets/7ed5b165-c881-43a9-844b-3973fe4d47a0" />


<img width="2048" height="1536" alt="image" src="https://github.com/user-attachments/assets/840c4373-7bc6-43a5-ac06-8285b9ee9254" />


<img width="2048" height="1536" alt="image" src="https://github.com/user-attachments/assets/be160111-d633-440f-85a6-a2fdff4b5bae" />




## Circuit schematic

<img width="1536" height="2048" alt="image" src="https://github.com/user-attachments/assets/a049514d-e726-4009-900c-727deeff45df" />


## Video demonstration

https://youtu.be/vdiYciFW5hE?si=98qhmdJftLCMsJNV
