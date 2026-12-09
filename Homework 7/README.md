# Firefly Catcher — ESP32 Embedded Game

## Description

**Firefly Catcher** is an interactive embedded game built on an **ESP32** using the **ESP-IDF** framework (PlatformIO). Players control a virtual net on a 16x2 LCD to catch fireflies spawning across a 2x10 playfield. Instead of standard directional buttons, the net is controlled through physical sensors: an **ultrasonic distance sensor** moves the net horizontally based on hand distance, and a **photoresistor (LDR)** switches the net vertically between the top and bottom rows based on light level. A **joystick** handles menu navigation, and a **passive buzzer** provides real-time, non-blocking audio feedback.

**Gameplay.** Multiple fireflies spawn at random unoccupied tiles across a 2×10 playfield (columns 1–10, rows 0–1). Each catch earns one point and clears that firefly from the board. In **Timed** mode, the goal is to catch as many fireflies as possible in 30 seconds; fireflies spawn every 1.5 seconds and disappear if not caught within 5 seconds on **Easy** or 2.5 seconds on **Hard**. In **Endless** mode, fireflies never disappear on their own—they spawn every 1.1 seconds on **Easy** or every 0.7 seconds on **Hard**, and the round ends when all 20 playfield tiles are full. The ESP32 stores a separate best score for each mode in non-volatile storage (NVS) so both records survive a power cycle.

**Controls.** Moving a hand closer to or farther from the HC-SR04 ultrasonic sensor (2–12 cm) moves the net horizontally across columns 1 through 10, smoothed with a 3-sample median filter and a 0.4 cm hysteresis deadband to prevent jitter. Uncovering the photoresistor selects the top row (row 0), and shading it selects the bottom row (row 1). Holding the net over a firefly for 500 ms completes a catch; moving off the tile resets the catch timer. Menu navigation uses the joystick: pressing the button on the Home screen opens mode selection, pushing Up/Down highlights an option, a short press confirms the mode and advances to difficulty selection (Easy/Hard) followed by a 3-second countdown, and a long press (≥ 1 second) on the mode selection screen opens the High Scores screen (press again to return). After a round, pressing the button on the Game Over screen returns to the Home screen.

**Feedback.** The LCD uses three custom 5×8 characters: a firefly, an empty net, and a solid block when the net overlaps a firefly while catching. The buzzer plays non-blocking LEDC audio feedback: a short blip when moving through menus, a two-note chime on button presses, a three-note rising arpeggio on each catch, and a high warning beep during the final 3 seconds of Timed mode or repeating every 600 ms when 17 or more fireflies are on the board in Endless mode. No external seven-segment display is used—the right side of the 16×2 LCD serves as the live HUD, showing the current score at `(14, 0)` and either seconds remaining (Timed) or active firefly count (Endless) at `(14, 1)`.

**Screen layout.** Each line inside the border represents 16 LCD cells. Columns 1–10 form the playfield, and columns 14–15 display the HUD. Below, the net (`U`) is in column 1 of the bottom row, fireflies (`*`) are in columns 3, 6, and 10, the score (`12`) is at `(14, 0)`, and the timer or firefly count (`24`) is at `(14, 1)`.

```text
+----------------+
|   *      *   12|
| U    *       24|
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

<img width="768" height="1024" alt="image" src="https://github.com/user-attachments/assets/523dcee4-3668-46e8-b999-b58002541460" />

<img width="768" height="1024" alt="image" src="https://github.com/user-attachments/assets/ee37fc07-30d7-4e04-bdb1-f2df8f0cfffb" />

<img width="768" height="1024" alt="image" src="https://github.com/user-attachments/assets/982557b4-ac20-43ac-981a-df094c572ed7" />

---

## Schematic

<img width="1190" height="856" alt="image" src="https://github.com/user-attachments/assets/16082da8-137d-4e0e-b5e5-a6f277eee33a" />


---

## Video Demo

<!-- Replace with your YouTube / Google Drive demo link -->
[Watch the Demo Video](https://youtube.com/your-demo-link-here)# Homework 7 – Firefly Catcher


