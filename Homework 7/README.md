# Homework 7 – Firefly Catcher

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

