# Assignment 1 - Circuit Analysis in Falstad

This repository provides an advanced analytical framework for the design, theoretical modeling, simulation measurements, and empirical verification of Kirchhoff's laws, alongside an investigation into the transient dynamics of RC circuits using the Falstad Circuit Simulator.

---

## 1. Series Circuit (5 V DC)

<img width="1112" height="620" alt="image" src="https://github.com/user-attachments/assets/0249660b-48bf-4d4f-9113-6d7d175ff1ff" />

### Circuit Description
The circuit comprises a single closed loop driven by a $5\text{ V}$ direct current voltage source, two current-limiting resistors connected in series, and a standard red light-emitting diode with a forward voltage drop of approximately $V_{\text{LED}} \approx 2.0\text{ V}$. The source voltage is designated as $V_{\text{source}} = 5\text{ V}$, operating within a target current range from $5\text{ mA}$ to $20\text{ mA}$. The voltage drop across the LED is $V_{\text{LED}} = 2.0\text{ V}$, leaving the remaining voltage across the resistors as $V_R = V_{\text{source}} - V_{\text{LED}} = 5\text{ V} - 2\text{ V} = 3\text{ V}$. To satisfy the total required resistance range $R_{\text{tot}} = \frac{V_R}{I}$ spanning from $150\,\Omega$ to $600\,\Omega$, standard identical resistors of $R_1 = R_2 = 220\,\Omega$ were selected, yielding a combined total resistance of $R_{\text{tot}} = 440\,\Omega$.

### Theoretical Calculations

1. **Circuit Current ($I$):**
   $$I = \frac{V_{\text{source}} - V_{\text{LED}}}{R_1 + R_2} = \frac{5\text{ V} - 2\text{ V}}{440\,\Omega} = \frac{3\text{ V}}{440\,\Omega} \approx 6.8\text{ mA} \quad (0.0068\text{ A})$$
   This value successfully falls within the specified target range of $5\text{ mA}$ to $20\text{ mA}$.

2. **Resistor Voltage Drops ($V_1, V_2$):**
   $$V_1 = I \cdot R_1 = 6.8\text{ mA} \times 220\,\Omega \approx 1.49\text{ V}$$
   $$V_2 = I \cdot R_2 = 6.8\text{ mA} \times 220\,\Omega \approx 1.49\text{ V}$$

3. **Resistor Power Dissipation ($P_1, P_2$):**
   $$P_1 = P_2 = V \cdot I = 1.49\text{ V} \times 6.8\text{ mA} \approx 10.1\text{ mW}$$

4. **Verification of Kirchhoff's Voltage Law (KVL):**
   The algebraic sum of potential differences around the closed loop satisfies:
   $$\sum V = V_{\text{source}} - V_{\text{LED}} - V_1 - V_2 = 5\text{ V} - 2\text{ V} - 1.49\text{ V} - 1.49\text{ V} \approx 0\text{ V} \quad \checkmark$$

### Comparative Analysis: Theory vs. Falstad Simulation

| Parameter | Theoretical Value | Falstad Measurement | Observations |
| :--- | :---: | :---: | :--- |
| **Current ($I$)** | $6.80\text{ mA}$ | $\approx 6.82\text{ mA}$ | Aligns with simulator diode characteristics |
| **Voltage Drop $V_{R1}$** | $1.49\text{ V}$ | $1.50\text{ V}$ | Negligible deviation |
| **Voltage Drop $V_{R2}$** | $1.49\text{ V}$ | $1.50\text{ V}$ | Negligible deviation |
| **Power $P_{R1}, P_{R2}$** | $10.1\text{ mW}$ | $\approx 10.2\text{ mW}$ | Within standard tolerance margins |

- **Falstad Export File:** `ex1.txt`

---

## 2. Parallel Circuit (9 V DC)

<img width="1108" height="734" alt="image" src="https://github.com/user-attachments/assets/4f726ce2-4311-46cd-867f-155707b675c3" />

### Circuit Description
This network is connected to a $9\text{ V}$ DC voltage source featuring two independent parallel branches. Each branch incorporates an individual LED and a dedicated current-limiting resistor, configured to operate at distinct current levels within the $5\text{ mA}$ to $20\text{ mA}$ interval. With a source voltage $V_{\text{source}} = 9\text{ V}$ and an LED voltage drop $V_{\text{LED}} = 2.0\text{ V}$, the voltage across the resistor on each branch is $V_{R1} = V_{R2} = 9\text{ V} - 2\text{ V} = 7\text{ V}$. Branch 1 utilizes $R_1 = 470\,\Omega$ corresponding to an expected current of $14.89\text{ mA}$, whereas Branch 2 utilizes $R_2 = 1000\,\Omega$ ($1\,\text{k}\Omega$) corresponding to $7.00\text{ mA}$, both lying comfortably within the permissible resistance boundaries of $350\,\Omega$ to $1400\,\Omega$.

### Theoretical Calculations

1. **Branch Currents ($I_1, I_2$):**
   $$I_1 = \frac{V_{R1}}{R_1} = \frac{7\text{ V}}{470\,\Omega} \approx 14.89\text{ mA}$$
   $$I_2 = \frac{V_{R2}}{R_2} = \frac{7\text{ V}}{1000\,\Omega} = 7.00\text{ mA}$$

2. **Total Source Current ($I_{\text{total}}$):**
   $$I_{\text{total}} = I_1 + I_2 = 14.89\text{ mA} + 7.00\text{ mA} = 21.89\text{ mA}$$
   
   The equivalent parallel resistance of the branch resistors is determined by:
   $$\frac{1}{R_e} = \frac{1}{R_1} + \frac{1}{R_2} = \frac{1}{470} + \frac{1}{1000} \implies R_e \approx 319.72\,\Omega$$
   $$I = \frac{V}{R_e} = \frac{7\text{ V}}{319.72\,\Omega} \approx 21.89\text{ mA} = I_1 + I_2 \quad \checkmark$$

3. **Resistor Power Dissipation ($P_1, P_2$):**
   $$P_1 = I_1^2 \cdot R_1 = (0.01489\text{ A})^2 \times 470\,\Omega \approx 104.2\text{ mW}$$
   $$P_2 = I_2^2 \cdot R_2 = (0.007\text{ A})^2 \times 1000\,\Omega = 49.0\text{ mW}$$

4. **Circuit Verifications:**
   - **KVL on Branch 1:** $V_{\text{source}} - V_{\text{LED}} - V_{R1} = 9\text{ V} - 2\text{ V} - (14.89\text{ mA} \times 470\,\Omega) = 0\text{ V} \quad \checkmark$
   - **KVL on Branch 2:** $V_{\text{source}} - V_{\text{LED}} - V_{R2} = 9\text{ V} - 2\text{ V} - (7\text{ mA} \times 1000\,\Omega) = 0\text{ V} \quad \checkmark$
   - **Kirchhoff's Current Law (KCL) at the distribution node:** $\sum I_{\text{in}} = I_{\text{total}} = 21.89\text{ mA} = I_1 + I_2 = \sum I_{\text{out}} \quad \checkmark$

### Comparative Analysis: Theory vs. Falstad Simulation

| Parameter | Theoretical Value | Falstad Measurement | Observations |
| :--- | :---: | :---: | :--- |
| **Branch 1 Current ($I_1$)** | $14.89\text{ mA}$ | $14.92\text{ mA}$ | High concordance |
| **Branch 2 Current ($I_2$)** | $7.00\text{ mA}$ | $7.01\text{ mA}$ | Matches theoretical approximation |
| **Total Current ($I_{\text{total}}$)** | $21.89\text{ mA}$ | $21.93\text{ mA}$ | KCL verified at the positive terminal |
| **Power $P_{R1}$** | $104.2\text{ mW}$ | $104.6\text{ mW}$ | Well below the standard $0.25\text{ W}$ rating |
| **Power $P_{R2}$** | $49.0\text{ mW}$ | $49.2\text{ mW}$ | Well below the standard $0.25\text{ W}$ rating |

- **Falstad Export File:** `ex2.txt`

---

## 3. RC Circuit (12 V DC)

### Circuit Description
An RC timing circuit powered by a $12\text{ V}$ DC source. A momentary push button connects the power supply to charge a capacitor network through a charging resistor $R_{\text{chg}} = 100\,\Omega$. Upon releasing the button, the source is disconnected, and the capacitor network discharges through the LED and a dedicated discharging resistor $R_{\text{dis}} = 100\,\Omega$, producing a gradual fade-out effect. The system utilizes components configured as $V_{\text{source}} = 12\text{ V}$, $C_1 = C_2 = 100\,\mu\text{F}$, and $R_{\text{chg}} = R_{\text{dis}} = 100\,\Omega$. Qualitatively, when the capacitors are connected in parallel, the equivalent capacitance is four times greater than in series ($200\,\mu\text{F}$ versus $50\,\mu\text{F}$), resulting in a significantly slower decay of the LED luminosity.

### Theoretical Calculations

#### A. Series Configuration

<img width="764" height="744" alt="image" src="https://github.com/user-attachments/assets/240a91c0-1a08-43ee-bacc-bf53c725c66d" />

- **Equivalent Capacitance ($C_e$):**
  $$C_e = \frac{C_1 \cdot C_2}{C_1 + C_2} = \frac{100\,\mu\text{F} \times 100\,\mu\text{F}}{200\,\mu\text{F}} = \mathbf{50\,\mu\text{F}}$$
- **Charging Time Constant ($\tau_{\text{chg}}$):**
  $$\tau_{\text{chg}} = R_{\text{chg}} \cdot C_e = 100\,\Omega \times 50\,\mu\text{F} = \mathbf{5\text{ ms}}$$
- **Discharging Time Constant ($\tau_{\text{dis}}$):**
  $$\tau_{\text{dis}} = R_{\text{dis}} \cdot C_e = 100\,\Omega \times 50\,\mu\text{F} = \mathbf{5\text{ ms}}$$
- **Discharge Time to Threshold ($V_{\text{threshold}} = 6\text{ V}$):**
  $$t_{\text{discharge}} = \tau_{\text{dis}} \cdot \ln\left(\frac{12}{6}\right) = 5\text{ ms} \cdot \ln(2) \approx \mathbf{3.46\text{ ms}}$$

#### B. Parallel Configuration

<img width="808" height="762" alt="image" src="https://github.com/user-attachments/assets/8e8ffaf7-054d-4e30-9a64-b15627646366" />

- **Equivalent Capacitance ($C_e$):**
  $$C_e = C_1 + C_2 = 100\,\mu\text{F} + 100\,\mu\text{F} = \mathbf{200\,\mu\text{F}}$$
- **Charging Time Constant ($\tau_{\text{chg}}$):**
  $$\tau_{\text{chg}} = R_{\text{chg}} \cdot C_e = 100\,\Omega \times 200\,\mu\text{F} = \mathbf{20\text{ ms}}$$
- **Discharging Time Constant ($\tau_{\text{dis}}$):**
  $$\tau_{\text{dis}} = R_{\text{dis}} \cdot C_e = 100\,\Omega \times 200\,\mu\text{F} = \mathbf{20\text{ ms}}$$
- **Discharge Time to Threshold ($V_{\text{threshold}} = 6\text{ V}$):**
  $$t_{\text{discharge}} = \tau_{\text{dis}} \cdot \ln\left(\frac{12}{6}\right) = 20\text{ ms} \cdot \ln(2) \approx \mathbf{13.86\text{ ms}}$$

### Comparative Analysis: Theory vs. Falstad Simulation

| Configuration | Theoretical $\tau_{\text{dis}}$ | Calculated Time $t$ (at $6\text{ V}$) | Measured Time in Falstad | Observations |
| :--- | :---: | :---: | :---: | :--- |
| **Series ($50\,\mu\text{F}$)** | $5.00\text{ ms}$ | $3.46\text{ ms}$ | $4.25\text{ ms}$ | Threshold evaluated via simulation cursor |
| **Parallel ($200\,\mu\text{F}$)** | $20.00\text{ ms}$ | $13.86\text{ ms}$ | $14.25\text{ ms}$ | Threshold evaluated via simulation cursor |

- **Analysis of Discrepancies:** The ideal theoretical model assumes a simple asymptotic discharge toward $0\text{ V}$. In both the actual and simulated circuits, the LED acts as a non-linear component characterized by a forward threshold voltage ($V_F \approx 1.8\text{ V} - 2.0\text{ V}$), which slightly alters the discharge trajectory as voltage approaches the reference threshold.

- **Falstad Export Files:**
  - `ex3_serie.txt`
  - `ex3_paralel.txt`

---

## 4. Bonus Section: Dynamic Fade-Out Rate Regulator (Capacitance Selector)

<img width="920" height="754" alt="image" src="https://github.com/user-attachments/assets/afcb3734-7eb0-45a7-bfb6-c868537e4e53" />

### Circuit Description and Operation
To implement the bonus objective while strictly utilizing components consistent with previous exercises, the RC circuit was transformed into a system featuring two selectable fade-out rates. The circuit retains a single capacitor connected to a primary resistor ($R_1$), augmented by a secondary resistor ($R_2$) configured in parallel via an integrated switch. When the switch is closed, the resistors operate in parallel, resulting in a reduced equivalent resistance that accelerates the discharge cycle and causes the LED to dim rapidly. Conversely, when the switch is open, only the primary resistor remains active, yielding a higher resistance and a prolonged, gradual fade-out effect. This architecture enables dynamic switching between short and long transient decay periods without requiring physical recabelling of the circuit topology.

- **Falstad Export File:** `bonus.txt`
