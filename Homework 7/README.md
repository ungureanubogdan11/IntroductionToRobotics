# Firefly Catcher — ESP32 Embedded Game

## Description

**Firefly Catcher** is an interactive embedded game built on an **ESP32** using the **ESP-IDF** framework (PlatformIO). Players control a virtual net on a 16x2 LCD to catch fireflies spawning across a 2x10 playfield. Instead of standard directional buttons, the net is controlled through physical sensors: an **ultrasonic distance sensor** moves the net horizontally based on hand distance, and a **photoresistor (LDR)** switches the net vertically between the top and bottom rows based on light level. A **joystick** handles menu navigation, and a **passive buzzer** provides real-time, non-blocking audio feedback.

## Game Design

**Concept.** Firefly Catcher grew out of the idea of putting a sensor on each side of the LCD and using both hands to reach a particular square. The player will steer a net across a field of eight spots to catch a blinking firefly.

**Gameplay.** Each catch earns one point and moves the firefly to a different spot. In **Timed** mode, the goal is to catch as many as possible in 30 seconds. In **Endless** mode, each firefly stays visible for a limited time. A missed firefly costs one of three lives. Every five catches, the next fireflies get a little quicker, down to a minimum time set during playtesting. The round ends when time runs out or the last life is lost. The ESP32 will keep a separate best score for each mode in non-volatile storage so both records survive a power cycle.

**Controls.** Moving the left palm away from the HC-SR04 moves the net from left to right through columns 2, 6, 10, and 14. Shading the photoresistor with the right hand selects the bottom row, and uncovering it selects the top row. Holding the net over the firefly for about a quarter of a second completes a catch. On the start screen, a short button press switches modes and a long press starts the selected mode. After a round, a press returns to mode selection.

**Feedback.** The firefly will alternate between bright and dim custom characters. On a catch, the net snaps shut and the buzzer plays a rising chirp. In Endless mode, an escaping firefly triggers a low buzz and a brief lives-remaining message. The ending screen shows the round score and the best score for that mode. An optional four-digit seven-segment display could show seconds remaining in Timed mode and lives remaining in Endless mode, so the player can check either at a glance. Without it, the start screen will explain the time limit, and a short sound will mark the final five seconds.

**Screen layout.** Each line inside the border represents 16 LCD cells. Here the net (`U`) is in column 2 of the bottom row and the firefly (`*`) is in column 14 of the top row. Both symbols will use custom characters on the LCD.

```text
+----------------+
|             *  |
| U              |
+----------------+
```


---

## Completed Tasks & Bonus Features

### Core Requirements
* **16x2 LCD Display (4-bit mode):** Renders menus, banners, countdowns, real-time HUD (score, timer / firefly counter), and custom 5x8 pixel sprites (firefly, net, and catching state).
* **Meaningful Sensor Integration:**
  * **HC-SR04 Ultrasonic Sensor:** Maps hand distance (2–12 cm) to horizontal columns (`1–10`) using a 3-sample median filter and hysteresis deadband to eliminate jitter and echo spikes.
  * **Photoresistor (LDR):** Reads ambient light via ADC to toggle the net between row `0` (bright) and row `1` (covered/dark).
  * **Joystick:** Navigates menus (Up/Down) and confirms selections (short press / long press).
* **Buzzer Integration:** Uses ESP32 LEDC PWM for non-blocking audio feedback without stalling the gameplay loop.

### Bonus Features
* **Persistent High Scores (NVS):** Stores the best scores for both **Timed** and **Endless** modes in the ESP32's Non-Volatile Storage (`nvs_flash`) so they survive resets and power cycles.
* **Multiple Game Modes & Difficulties:**
  * **Timed Mode (30s):** Easy (fireflies last 5s) and Hard (fireflies last 2.5s).
  * **Endless Mode:** Fireflies never disappear on their own; Easy (spawn every 1.1s) and Hard (spawn every 0.7s). The game ends when all 20 cells are full.
* **Advanced Non-Blocking Sounds:** Context-dependent sound effects and short melodies for menu movement, button confirmation, catching a firefly (3-note arpeggio), and urgent warning beeps during the last 3 seconds of Timed mode or when 17+ fireflies fill the board in Endless mode.

---

## How to Play

### Controls
* **Menu Navigation:** Push the **joystick** Up/Down to highlight an option, and press the joystick button to select.
* **View High Scores:** From the **Select Gamemode** screen, **long-press (≥ 1 second)** the joystick button to open the High Scores screen. Press again to return.
* **Move Net Horizontally:** Move your hand closer to or farther from the **ultrasonic sensor** (columns `1–10`).
* **Move Net Vertically:** Leave the **photoresistor** uncovered for the top row (`row 0`), or cover/shade it to drop to the bottom row (`row 1`).
* **Catch Fireflies:** Hold the net over a firefly for **500 ms** (`catchDuration`) until it is caught. Moving away resets the catch timer.

### HUD Layout (16x2 LCD)
* **Columns `1–10` (Rows `0–1`):** Playfield (20 tiles total).
  * Custom char `0`: Firefly
  * Custom char `1`: Empty net
  * Custom char `2`: Net overlapping/catching a firefly
* **Position `(14, 0)`:** Current score.
* **Position `(14, 1)`:** Seconds remaining (in **Timed** mode) or active firefly count (in **Endless** mode).

---

## Game States

The game is structured as a finite state machine inside `updateGame()`:

1. **`Home`:** Displays `"FIREFLY CATCHER / PRESS TO START"`. Pressing the joystick button transitions to `ModeBanner`.
2. **`ModeBanner`:** Displays `"SELECT GAMEMODE"` for 2 seconds, then transitions to `SelectMode`.
3. **`SelectMode`:** Lets the player choose between `timed` and `endless`.
   * Short press confirms the mode and moves to `DifficultyBanner`.
   * Long press (≥ 1 second) opens `HighScores`.
4. **`HighScores`:** Displays the saved NVS high scores for both Timed (`TIMED HI`) and Endless (`ENDLESS HI`) modes. Pressing the button returns to `SelectMode`.
5. **`DifficultyBanner`:** Displays `"SELECT / DIFFICULTY"` for 2 seconds, then transitions to `SelectDifficulty`.
6. **`SelectDifficulty`:** Lets the player choose between `easy` and `hard`. Confirming transitions to `Countdown`.
7. **`Countdown`:** Displays `"GET READY... / STARTING IN 3..2..1"`. At `0`, resets the board, score, and mode/difficulty timers, then enters `InGame`.
8. **`InGame`:** Runs the main gameplay loop:
   * Spawns fireflies at random unoccupied tiles.
   * Expires fireflies in Timed mode after `fireflyDuration`.
   * Polls ultrasonic + LDR sensors every 300 ms, updates net position, and processes hold-to-catch logic.
   * Updates the HUD and triggers warning beeps when time ≤ 3s (Timed) or fireflies ≥ 17 (Endless).
   * Transitions to `GameOver` (and saves any new high score to NVS) when 30 seconds elapse (Timed) or all 20 tiles are occupied (Endless).
9. **`GameOver`:** Displays `"GAME OVER / PRESS TO GO HOME"`. Pressing the button returns to `Home`.

---

## Circuit Description & GPIO Configuration

The circuit connects an ESP32 development board to a 16x2 HD44780 LCD (in 4-bit mode), an HC-SR04 ultrasonic sensor, a photoresistor voltage divider, a 2-axis analog joystick with push button, and a passive buzzer.

> **Hardware Note:** The HC-SR04 `ECHO` pin outputs a 5V signal. A resistor voltage divider is used on `ECHO` to step the signal down to 3.3V for safe ESP32 GPIO input. All analog sensors (`LDR`, Joystick `X`/`Y`) are placed on **ADC1** pins to avoid ADC2 conflicts.

### GPIO Pinout

| Component | Pin / Signal | ESP32 GPIO | Mode / Peripheral |
| :--- | :--- | :--- | :--- |
| **16x2 LCD** | `RS` | `GPIO 23` | Digital Output |
| **16x2 LCD** | `E` | `GPIO 22` | Digital Output |
| **16x2 LCD** | `D4` | `GPIO 21` | Digital Output |
| **16x2 LCD** | `D5` | `GPIO 19` | Digital Output |
| **16x2 LCD** | `D6` | `GPIO 18` | Digital Output |
| **16x2 LCD** | `D7` | `GPIO 17` | Digital Output |
| **Ultrasonic (HC-SR04)** | `TRIG` | `GPIO 14` | Digital Output |
| **Ultrasonic (HC-SR04)** | `ECHO` | `GPIO 27` | Digital Input (via 5V→3.3V divider) |
| **Photoresistor (LDR)** | `ADC` | `GPIO 34` | `ADC1_CHANNEL_6` (12-bit, 12 dB atten) |
| **Passive Buzzer** | `PWM` | `GPIO 25` | `LEDC_CHANNEL_0` (`LEDC_TIMER_0`, 10-bit) |
| **Joystick** | `VRx` | `GPIO 32` | `ADC1_CHANNEL_4` |
| **Joystick** | `VRy` | `GPIO 33` | `ADC1_CHANNEL_5` |
| **Joystick** | `SW` | `GPIO 26` | Digital Input (Internal Pull-Up) |

---

## Photos

<!-- Replace with actual photos of your breadboard setup and LCD screens -->
![Setup Photo 1](./media/setup_1.jpg)
![Gameplay Photo](./media/gameplay.jpg)

---

## Schematic

<!-- Replace with your Fritzing / KiCad / Tinkercad schematic image -->
![Circuit Schematic](./media/schematic.png)

---

## Video Demo

<!-- Replace with your YouTube / Google Drive demo link -->
[Watch the Demo Video](https://youtube.com/your-demo-link-here)# Homework 7 – Firefly Catcher


