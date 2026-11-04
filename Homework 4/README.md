# Non-Blocking Multitasking Smart Lamp System Architecture

## System Architecture and Circuit Implementation

<img width="1536" height="2048" alt="image" src="https://github.com/user-attachments/assets/146e5d33-3285-4ab7-82f0-4a1c8e84a942" />

<img width="1536" height="2048" alt="image" src="https://github.com/user-attachments/assets/c65324a6-1443-4378-987a-c8519a894b58" />


The physical system is constructed around the ESP32-WROOM-38 microcontroller development platform operating at a logic voltage level of 3.3V. Hardware input capture is assigned to GPIO 21, configured with an internal pull-up resistor to maintain a default HIGH logic state. Actuation occurs when an external push-button grounds GPIO 21, creating a transition to a LOW logic state.

Visual indication is separated into diagnostic heartbeat monitoring and primary illumination control. The onboard light-emitting diode situated on GPIO 2 provides system health telemetry. High-power output control is routed through GPIO 18, which drives an external red light-emitting diode via a current-limiting resistor connected to common ground. Power distribution rails on the solderless breadboard are tied directly to the 3.3V and GND pins of the ESP32 development module.

## Software Design and Non-Blocking Multitasking Architecture

The firmware relies on an asynchronous execution model inside the primary loop function, completely avoiding blocking delay primitives. Temporal scheduling is driven by non-blocking timestamp comparisons using the hardware system timer accessible via the millis() function.

System operations are partitioned into isolated modular handlers executed sequentially on each loop cycle. Task execution intervals are independently evaluated by calculating the arithmetic difference between current system time and stored execution timestamps. This deterministic architecture ensures low-latency interrupt processing while concurrently maintaining periodic tasks.

## Finite State Machine and Extended Operating Modes

System functionality is structured around an enumerated state machine designated by the LampMode structure. The state sequence encompasses five distinct operational modes: MODE_OFF, MODE_DIM, MODE_MEDIUM, MODE_FULL, and MODE_BLINK.

Transition between states alters the pulse-width modulation duty cycle delivered to GPIO 18 using analogWrite primitives. MODE_OFF outputs a zero duty cycle, disabling the illuminator. MODE_DIM sets a duty cycle of 64, corresponding to approximately 25 percent output power. MODE_MEDIUM supplies a duty cycle of 128, representing 50 percent power output. MODE_FULL configures maximum output at a 255 duty cycle. MODE_BLINK alternates the pin between full duty cycle and zero duty cycle at fixed 500ms intervals using a state-driven toggle timer.

## Hardware Interrupt Processing and Debounce Mechanics

Hardware event detection utilizes a dedicated Interrupt Service Routine attached to GPIO 21, configured to trigger exclusively on FALLING signal transitions. Actuation sets a volatile boolean signal flag, delegating heavy logic processing out of the interrupt context to preserve system stability.

Software debouncing mandates that input levels remain stable across a continuous threshold window of 30 milliseconds before validating state changes. Short actuation sequences advance the operational mode incrementally through modulo arithmetic. Sustained actuation exceeding 1000 milliseconds triggers long-press handling, forcing an immediate transition to MODE_OFF and setting a flag to suppress the subsequent release event.

## Edge Case Analysis and Bounded State Machine Remediation

Combining falling-edge external interrupts with software debouncing introduces an architectural vulnerability where transient noise or an incomplete button cycle can strand the state machine, trapping the system in an unintended infinite polling loop. To resolve this, three variables are introduced: a tracking status flag, a tracking start timestamp, and a maximum tracking time threshold constant. The remediation logic immediately consumes the volatile interrupt flag upon triggering to prevent sticky states. It then routes execution through a secure debounce and state evaluation pipeline. If anomalous electrical behavior prevents the button from reaching its terminal release state, the safety timeout guard measures elapsed time against the maximum threshold of 3000 milliseconds. Once exceeded, the system forcibly aborts tracking, resets internal baselines, and restores normal dormant operation to guarantee fault recovery.

## Empirical Diagnostics and Performance Monitoring

Telemetry collection is implemented to quantify mechanical contact noise and validate software filtering performance. Two independent global counters track input events: count_interrupts increments upon every hardware ISR execution, while count_valid_presses increments only when a debounced press condition is fully validated.

A diagnostic output handler, print_counter_difference, evaluates system runtime and outputs accumulated counts to the Serial Monitor at 115200 baud every 2000 milliseconds. Comparing raw interrupt counts against validated press counts yields an empirical ratio illustrating the exact mechanical bounce profile of the switch and proving the effectiveness of the state machine noise rejection filters.

## Video Demonsration:

https://youtu.be/YPBoojul_AQ?si=phPhGr78ceJkKwI3
