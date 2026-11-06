# Non-Blocking Multitasking Smart Lamp System Architecture

## System Architecture and Circuit Implementation

<img width="2048" height="1536" alt="image" src="https://github.com/user-attachments/assets/59131a3e-ac18-48bf-bc51-1f80dd90fc88" />

<img width="2048" height="1536" alt="image" src="https://github.com/user-attachments/assets/a03ca75c-ecab-40cc-bc7c-9d0bbf9b6eb1" />

<img width="2048" height="1536" alt="image" src="https://github.com/user-attachments/assets/4d38cd18-6bb3-48c2-8736-9c6a6fbb74da" />

<img width="1536" height="2048" alt="image" src="https://github.com/user-attachments/assets/58a5f336-d1e7-40f7-bc75-5dde19f64c72" />


The physical system is constructed around the ESP32-WROOM-38 microcontroller development platform operating at a logic voltage level of $3.3\text{ V}$. Hardware input capture is assigned to **GPIO 21**, configured with an internal pull-up resistor (`INPUT_PULLUP`) to maintain a default $\text{HIGH}$ logic state. Actuation occurs when an external push-button grounds GPIO 21, creating a transition to a $\text{LOW}$ logic state.

Visual indication is separated into diagnostic heartbeat monitoring and primary illumination control. The onboard light-emitting diode situated on **GPIO 2** provides system health telemetry. High-power output control is routed through **GPIO 18**, which drives an external red light-emitting diode via a $220/330\text{ }\Omega$ current-limiting resistor connected to common ground. Power distribution rails on the solderless breadboard are tied directly to the $3.3\text{ V}$ and $\text{GND}$ pins of the ESP32 development module.

## Software Design and Non-Blocking Multitasking Architecture

The firmware relies on an asynchronous execution model inside the primary `loop()` function, completely avoiding blocking `delay()` primitives. Temporal scheduling is driven by non-blocking timestamp comparisons using the hardware system timer accessible via the `millis()` function.

System operations are partitioned into isolated modular handlers executed sequentially on each loop cycle. Task execution intervals are independently evaluated by calculating the arithmetic difference between the current system time and stored execution timestamps. This deterministic architecture ensures low-latency interrupt processing while concurrently maintaining periodic tasks.

## Lab Exercise Tasks Summary (Section 5 Checkpoints & Bonuses)

* **Checkpoint 1 (Operating Modes):** Core operating modes ($\text{OFF}$, $\text{DIM}$, $\text{FULL}$, $\text{BLINK}$) cycled sequentially via debounced short button presses using PWM brightness control (`analogWrite`).
* **Checkpoint 2 (Non-Blocking Multitasking):** Independent non-blocking timing via `millis()` for external lamp blinking ($500\text{ ms}$ intervals) and a continuous system heartbeat on the built-in LED (GPIO 2) operating across all states.
* **Checkpoint 3 (Short & Long Presses):** Short press detection for mode advancement versus long press detection (holding $\ge 1000\text{ ms}$) triggering an immediate transition to `MODE_OFF` with single-trigger suppression on release.
* **Checkpoint 4 (Interrupt-Assisted Handling):** Transition from idle polling to an external $\text{FALLING}$ interrupt on GPIO 21 coupled with non-blocking software debouncing and state validation.
* **Bonus B (Extended Modes - `MODE_MEDIUM`):** Expansion of the operational state machine to include `MODE_MEDIUM` ($50\%$ duty cycle, PWM value $128$) situated between `MODE_DIM` and `MODE_FULL`.
* **Bonus C (Interrupt Statistics):** Dual global counters tracking raw ISR trigger counts versus validated debounced presses for real-time empirical analysis.

## Finite State Machine and Extended Operating Modes

System functionality is structured around an enumerated state machine designated by the `LampMode` structure. The state sequence encompasses five distinct operational modes:

1. `MODE_OFF`: Outputs a duty cycle of $0$, completely disabling the illuminator.
2. `MODE_DIM`: Sets a duty cycle of $64$, corresponding to approximately $25\%$ output power.
3. `MODE_MEDIUM` (Bonus B): Sets a duty cycle of $128$, representing $50\%$ output power.
4. `MODE_FULL`: Configures maximum output at a duty cycle of $255$ ($100\%$ output power).
5. `MODE_BLINK`: Alternates the pin between full duty cycle ($255$) and zero duty cycle ($0$) at fixed $500\text{ ms}$ intervals using a state-driven toggle timer.

## Hardware Interrupt Processing and Debounce Mechanics

Hardware event detection utilizes a dedicated Interrupt Service Routine (`IRAM_ATTR`) attached to GPIO 21, configured to trigger exclusively on $\text{FALLING}$ signal transitions. Actuation sets a `volatile bool` signal flag, delegating heavy logic processing out of the interrupt context to preserve system stability.

Software debouncing mandates that input levels remain stable across a continuous threshold window of $30\text{ ms}$ before validating state changes. Short actuation sequences advance the operational mode incrementally through modulo arithmetic. Sustained actuation exceeding $1000\text{ ms}$ triggers long-press handling, forcing an immediate transition to `MODE_OFF` and setting a flag to suppress the subsequent release event.

## Edge Case Analysis and Bounded State Machine Remediation

Combining falling-edge external interrupts with software debouncing introduces an architectural vulnerability where transient noise or an incomplete button cycle can strand the state machine, trapping the system in an unintended infinite polling loop. To resolve this, three variables are introduced: a tracking status flag, a tracking start timestamp, and a maximum tracking time threshold constant ($3000\text{ ms}$). 

The remediation logic immediately consumes the volatile interrupt flag upon triggering to prevent sticky states. It then routes execution through a secure debounce and state evaluation pipeline. If anomalous electrical behavior prevents the button from reaching its terminal release state, the safety timeout guard measures elapsed time against the maximum threshold of $3000\text{ ms}$. Once exceeded, the system forcibly aborts tracking, resets internal baselines, and restores normal dormant operation to guarantee fault recovery.

## Empirical Diagnostics and Performance Monitoring (Bonus C)

Telemetry collection is implemented to quantify mechanical contact noise and validate software filtering performance. Two independent global counters track input events:
* `count_interrupts`: Increments upon every hardware ISR execution.
* `count_valid_presses`: Increments only when a debounced press condition is fully validated.

A diagnostic output handler, `print_counter_difference`, evaluates system runtime and outputs accumulated counts to the Serial Monitor at $115200\text{ baud}$ every $2000\text{ ms}$. Comparing raw interrupt counts against validated press counts yields an empirical ratio illustrating the exact mechanical bounce profile of the switch and proving the effectiveness of the state machine noise rejection filters.

## Video Demo:
https://youtu.be/4-afQuTikt0?si=iH11PMqG3ki2DEGk
