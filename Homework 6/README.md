# Homework 6 – Three-Floor Elevator Controller

## Objective

Simulate a three-floor elevator on an ESP32 using native ESP-IDF and FreeRTOS. The controller starts at floor 1 with its doors open. A passenger can request a floor at any time during normal operation, including while the elevator is moving or opening its doors.

## Tasks

- Read three floor buttons and register one request per press.
- Remember pending requests and light the corresponding LEDs until the doors finish opening at each requested floor.
- Simulate closing, travel and opening. Update the displayed floor at each intermediate stop or passing floor.
- Blink a separate LED during movement and produce distinct buzzer signals for closing and arrival.
- Keep the controls responsive and report requests, destinations, state changes and completed stops in the serial monitor.

**Bonus features implemented in the firmware** include a 74HC595 display driver, direction-based scheduling, timed door hold and reopening, a simulated emergency stop, decimal-point status feedback, custom sound patterns, and two FreeRTOS tasks running on separate cores.

## Circuit and GPIO connections

The four buttons each connect a GPIO to ground when pressed. Internal pull-ups keep the inputs high while the buttons are released. The three request LEDs and the movement LED have separate GPIO outputs. Each LED connects from its GPIO through a series resistor to its anode, with its cathode connected to ground. The intended circuit uses 330 Ω for each indicator LED.

| Component | ESP32 GPIO | Function |
|---|---:|---|
| Floor 1, 2 and 3 buttons | 32, 33, 4 | Request floors 1, 2 and 3, respectively |
| Door and emergency button | 16 | Short press for the doors, long press for emergency control |
| Floor 1, 2 and 3 LEDs | 13, 14, 25 | Indicate the corresponding pending requests |
| Movement LED | 26 | Blinks only during travel |
| Two-pin passive buzzer | 17 | Receives a PWM signal through a 1 kΩ series resistor, with the other terminal connected to ground |
| 74HC595 data, clock and latch | 23, 18, 22 | Transfer a segment pattern to the display |

### Seven-segment display

The 74HC595 drives one digit. The following pin numbers refer to the **shift register**. The segment letters identify the connections on the display.

| 74HC595 connection | Wiring |
|---|---|
| Pin 16 (VCC), pin 10 (reset, active low) | ESP32 3V3 |
| Pin 8 (GND), pin 13 (output enable, active low) | ESP32 GND |
| Pin 14 (data), pin 11 (shift clock), pin 12 (latch clock) | GPIO 23, 18 and 22, respectively |
| Outputs QA through QH, pins 15, 1, 2, 3, 4, 5, 6, 7 | Segments A, B, C, D, E, F, G and DP, respectively, each through a 1 kΩ resistor |
| Pin 9 (serial output) | Unused |

The default configuration in `src/hardware.c` assumes a common-cathode display with COM connected to ground. A common-anode display requires COM at 3.3 V and `common_anode = true`. The firmware stores A in bit 7 and the decimal point in bit 0. It shifts the least significant bit first and pulses the latch after all eight bits have been sent. For example, floor 1 uses `0x60` before the decimal point is added, lighting the two right-hand segments B and C.

## Code logic

### Button handling and floor requests

In `src/main.c`, the input task on core 0 accepts a button transition after the input has been stable for 35 ms. It sends a press event through a FreeRTOS queue. Holding a floor button generates a single request. The controller task on core 1 owns the elevator state, so input scanning can continue while a journey or sound is in progress.

In `src/elevator.c`, three bits record the requested floors. A press sets the corresponding bit and turns on its LED. Repeated presses leave the same bit set. A request for the current floor is already satisfied when its doors are open. The controller serves the nearest requested floor ahead and reverses direction when there are no requests ahead.

For example, if floor 3 is requested at startup and floor 2 is requested before the elevator reaches it, both request LEDs light. The elevator stops at floor 2 first. Its LED turns off once the doors finish opening, while the floor 3 LED stays on until that stop is served.

### States and timing

| State | Controller behavior |
|---|---|
| Doors open | Wait for a request. After an arrival, keep the doors open for at least 1.5 s before closing. |
| Doors closing | Play the closing signal and allow 1.4 s for the doors to close. |
| Moving | Advance one floor every 2 s, update the displayed floor and toggle the movement LED every 250 ms. |
| Doors opening | Play the arrival sequence on reaching a requested floor. After 1.2 s, clear that floor’s request and enter the open state. |
| Fault | Pause the current operation, preserve pending requests and repeat the alarm until the user resumes operation. |

A short press on button 4 holds open doors for 4 s or reopens closing doors. A 1.5 s press enters the fault state. Releasing the button and holding it again resumes the interrupted operation with its remaining time. Floor presses during a fault are ignored.

The controller checks elapsed time for each action. The LEDC peripheral generates each buzzer tone while the controller continues processing events. The default firmware also uses the decimal point for door and fault status. It is steady with the doors open, off during travel, blinking during door movement and blinking faster during a fault.

### Running the project

Open the folder containing `platformio.ini` in VS Code with PlatformIO. Select the `esp32dev` environment, choose **Upload**, then open **Monitor** at **115200 baud**. Reset the board and request floor 3. The log should report floor 2 before arrival at floor 3.

## Photos and circuit schematic

| Item | Material to include |
|---|---|
| Assembled circuit | A photo showing the ESP32, floor controls, indicators, display and buzzer |
| Circuit schematic | A labeled wiring diagram showing the GPIOs, resistors, supply, common ground and display polarity |
| Demonstration video | A recording of startup and a journey, including a second request made during travel and the corresponding serial logs |

**Hardware test status.** The buttons, indicator LEDs and buzzer operated during testing. The digit responded to floor changes, but all segments sometimes remained lit after arrival. Correct floor indication after arrival still requires verification.

## Acknowledgment

ChatGPT assisted with firmware development, circuit troubleshooting and preparation of this README.
