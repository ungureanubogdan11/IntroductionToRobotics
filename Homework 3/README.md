# Homework 3 - Fan Control and Status Panel

## Description
This project simulates an industrial ventilation control panel using an ESP32 board. The user controls the simulated fan speed by rotating a potentiometer knob. An external LED acts as the fan, scaling its brightness according to the chosen setting. A multi-color RGB LED visually reflects the operating status, while a passive buzzer emits an alert when entering high-speed operation. An on-board heartbeat LED verifies that the microcontroller is continuously functioning.

## Hardware Connections and Circuit Details

<img width="1536" height="2048" alt="image" src="https://github.com/user-attachments/assets/c2b4c61c-25b0-4ac0-8c02-0580b52eaede" />

<img width="1200" height="1600" alt="image" src="https://github.com/user-attachments/assets/f00a7828-79c0-4a70-a4d3-cf8ff43f649c" />

The ESP32 microcontroller is placed directly on the breadboard and connected to all peripheral components using jumper wires and current-limiting resistors.

The built-in LED on GPIO2 acts as the system heartbeat.

The external LED simulating the fan is wired to GPIO18 with a 330 ohm current-limiting resistor to protect the component.

The potentiometer has its outer pins connected between the 3.3V supply rail and ground, while its central wiper connects to analog input GPIO34 to read the desired speed.

The RGB LED has its common cathode grounded, with separate 330 ohm resistors protecting each individual color channel. The red channel connects to GPIO25, the green channel to GPIO26, and the blue channel to GPIO27.

The passive buzzer connects between GPIO23 and ground to generate sound notifications.

All components share a common ground bus rail, and the entire system operates simultaneously on a single breadboard setup without needing any reconnection during runtime.

## Code Architecture and Logic
The firmware is written in C++ using the Arduino framework for ESP32 and is structured to avoid blocking routines.

Non-blocking timing is handled throughout using the millis function instead of the delay function. The built-in heartbeat LED toggles state every 1000 milliseconds, ensuring continuous feedback that the controller is active and not frozen.

The analog reading from GPIO34 is sampled and mapped directly to a pulse-width modulation output scale between 0 and 255. This value drives the external fan indicator LED using analogWrite.

The operating range is divided into three equal thresholds. When the intensity is in the lower third, the RGB LED illuminates blue to indicate low speed. In the middle third, the red and green channels illuminate together to form yellow, indicating medium speed. In the upper third, the RGB LED turns red to indicate high speed.

The buzzer plays a brief 1000 Hz tone for 200 milliseconds only upon the transition into the high-speed operating range. A tracking flag ensures the buzzer triggers strictly once when entering this state rather than sounding continuously.

A secondary timer prints the raw potentiometer reading, the calculated PWM value, and the current operating state to the serial monitor at 400 millisecond intervals.

## Implemented Bonus
To eliminate electrical noise and jitter typical of the ESP32 analog-to-digital converter, a software smoothing filter was added. 

The implementation uses an exponential moving average formula that updates on every loop execution. The filter blends a small percentage of the latest raw reading with the previous smoothed value. This prevents the external LED from flickering and keeps the RGB status from rapidly oscillating back and forth near the boundary thresholds.

## Video Demonstration
The link to the video demonstration showing the assembled breadboard, potentiometer adjustment, RGB threshold changes, buzzer alert, and serial output can be accessed below.

Video Link: https://youtu.be/8nQimVdCiaA?si=SfS_IBOlK4FS9xMD
