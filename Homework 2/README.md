# Tema 1 - Analiza Circuitelor în Falstad

Acest depozit conține proiectarea, calculele teoretice, măsurătorile din simulare și verificarea legilor lui Kirchhoff, precum și comportamentul tranzitoriu al circuitelor RC folosind simulatorul Falstad Circuit Simulator.

---

## 1. Circuit Serie (5 V DC)

<img width="1112" height="620" alt="image" src="https://github.com/user-attachments/assets/0249660b-48bf-4d4f-9113-6d7d175ff1ff" />

### Descrierea Circuitului
Circuitul constă dintr-o singură buclă închisă alimentată de o sursă de tensiune continuă de $5\text{ V}$, două rezistoare legate în serie pentru limitarea curentului și un LED roșu standard ($V_{\text{LED}} \approx 2.0\text{ V}$).

* **Tensiune sursă ($V_{\text{sursă}}$):** $5\text{ V}$
* **Interval curent țintă ($I$):** $5\text{ mA} - 20\text{ mA}$
* **Cădere de tensiune pe LED ($V_{\text{LED}}$):** $2.0\text{ V}$
* **Tensiunea pe rezistoare ($V_R$):**
  $$V_R = V_{\text{sursă}} - V_{\text{LED}} = 5\text{ V} - 2\text{ V} = 3\text{ V}$$
* **Interval rezistență totală necesară ($R_{\text{tot}}$):**
  $$R_{\text{tot}} = \frac{V_R}{I} = \frac{3\text{ V}}{5 - 20\text{ mA}} \implies 150\,\Omega - 600\,\Omega$$
* **Rezistoare alese:** $R_1 = R_2 = 220\,\Omega \implies R_{\text{tot}} = 440\,\Omega$

### Calcule Teoretice

1. **Curentul prin circuit ($I$):**
   $$I = \frac{V_{\text{sursă}} - V_{\text{LED}}}{R_1 + R_2} = \frac{5\text{ V} - 2\text{ V}}{440\,\Omega} = \frac{3\text{ V}}{440\,\Omega} \approx 6.8\text{ mA} \quad (0.0068\text{ A})$$
   *(Valoarea se încadrează în intervalul cerut de $5 - 20\text{ mA}$).*

2. **Căderile de tensiune pe rezistoare ($V_1, V_2$):**
   $$V_1 = I \cdot R_1 = 6.8\text{ mA} \times 220\,\Omega \approx 1.49\text{ V}$$
   $$V_2 = I \cdot R_2 = 6.8\text{ mA} \times 220\,\Omega \approx 1.49\text{ V}$$

3. **Puterea disipată pe rezistoare ($P_1, P_2$):**
   $$P_1 = P_2 = V \cdot I = 1.49\text{ V} \times 6.8\text{ mA} \approx 10.1\text{ mW}$$

4. **Verificarea Legii a II-a a lui Kirchhoff (Teorema a II-a / KVL):**
   Suma algebrică a căderilor de tensiune de-a lungul buclei închise:
   $$\sum V = V_{\text{sursă}} - V_{\text{LED}} - V_1 - V_2 = 5\text{ V} - 2\text{ V} - 1.49\text{ V} - 1.49\text{ V} \approx 5 - 2 - 1.5 - 1.5 = 0\text{ V} \quad \checkmark$$

### Comparație: Teorie vs. Simulare Falstad

| Parametru | Valoare Teoretică | Măsurătoare Falstad | Observații |
| :--- | :---: | :---: | :--- |
| **Curent ($I$)** | $6.80\text{ mA}$ | $\approx 6.82\text{ mA}$ | Corespunde modelului diodei din simulator |
| **Cădere tensiune $V_{R1}$** | $1.49\text{ V}$ | $1.50\text{ V}$ | Diferență neglijabilă |
| **Cădere tensiune $V_{R2}$** | $1.49\text{ V}$ | $1.50\text{ V}$ | Diferență neglijabilă |
| **Putere $P_{R1}, P_{R2}$** | $10.1\text{ mW}$ | $\approx 10.2\text{ mW}$ | În marja de toleranță |

* **Fișier export Falstad:** `ex1.txt`

---

## 2. Circuit Paralel (9 V DC)

<img width="1108" height="734" alt="image" src="https://github.com/user-attachments/assets/4f726ce2-4311-46cd-867f-155707b675c3" />

### Descrierea Circuitului
O rețea conectată la o sursă de tensiune de $9\text{ V}$ DC cu două ramuri paralele independente. Fiecare ramură conține un LED și un rezistor propriu de limitare a curentului, având curenți diferiți în intervalul $5 - 20\text{ mA}$.

* **Tensiune sursă ($V_{\text{sursă}}$):** $9\text{ V}$
* **Cădere tensiune LED ($V_{\text{LED}}$):** $2.0\text{ V}$
* **Tensiune pe rezistor pe fiecare ramură ($V_{R1}, V_{R2}$):**
  $$V_{R1} = V_{R2} = 9\text{ V} - 2\text{ V} = 7\text{ V}$$
* **Alegerea rezistențelor:**
  * Pentru Ramura 1: $I_1 \in [5, 20]\text{ mA} \implies R_1 \in [350\,\Omega, 1400\,\Omega]$. **Ales:** $R_1 = 470\,\Omega$
  * Pentru Ramura 2: $I_2 \in [5, 20]\text{ mA} \implies R_2 \in [350\,\Omega, 1400\,\Omega]$. **Ales:** $R_2 = 1000\,\Omega$ ($1\,\text{k}\Omega$)

### Calcule Teoretice

1. **Curenții de ramură ($I_1, I_2$):**
   $$I_1 = \frac{V_{R1}}{R_1} = \frac{7\text{ V}}{470\,\Omega} \approx 14.89\text{ mA}$$
   $$I_2 = \frac{V_{R2}}{R_2} = \frac{7\text{ V}}{1000\,\Omega} = 7.00\text{ mA}$$

2. **Curentul total debitat de sursă ($I_{\text{total}}$):**
   $$I_{\text{total}} = I_1 + I_2 = 14.89\text{ mA} + 7.00\text{ mA} = 21.89\text{ mA}$$

   *Rezistența echivalentă paralelă a celor două rezistoare:*
   $$\frac{1}{R_e} = \frac{1}{R_1} + \frac{1}{R_2} = \frac{1}{470} + \frac{1}{1000} \implies R_e \approx 319.72\,\Omega$$
   $$I = \frac{V}{R_e} = \frac{7\text{ V}}{319.72\,\Omega} \approx 21.89\text{ mA} = I_1 + I_2 \quad \checkmark$$

3. **Puterea disipată pe rezistoare ($P_1, P_2$):**
   $$P_1 = I_1^2 \cdot R_1 = (0.01489\text{ A})^2 \times 470\,\Omega \approx 104.2\text{ mW}$$
   $$P_2 = I_2^2 \cdot R_2 = (0.007\text{ A})^2 \times 1000\,\Omega = 49.0\text{ mW}$$

4. **Verificări:**
   * **KVL pe Ramura 1:** $V_{\text{sursă}} - V_{\text{LED}} - V_{R1} = 9\text{ V} - 2\text{ V} - (14.89\text{ mA} \times 470\,\Omega) = 9 - 2 - 7 = 0\text{ V} \quad \checkmark$
   * **KVL pe Ramura 2:** $V_{\text{sursă}} - V_{\text{LED}} - V_{R2} = 9\text{ V} - 2\text{ V} - (7\text{ mA} \times 1000\,\Omega) = 9 - 2 - 7 = 0\text{ V} \quad \checkmark$
   * **KCL în nodul de distribuție (Teorema I a lui Kirchhoff):** $\sum I_{\text{intrare}} = I_{\text{total}} = 21.89\text{ mA} = I_1 + I_2 = \sum I_{\text{ieșire}} \quad \checkmark$

### Comparație: Teorie vs. Simulare Falstad

| Parametru | Valoare Teoretică | Măsurătoare Falstad | Observații |
| :--- | :---: | :---: | :--- |
| **Curent Ramura 1 ($I_1$)** | $14.89\text{ mA}$ | $14.92\text{ mA}$ | Concordanță foarte bună |
| **Curent Ramura 2 ($I_2$)** | $7.00\text{ mA}$ | $7.01\text{ mA}$ | Identic cu aproximația teoretică |
| **Curent Total ($I_{\text{total}}$)** | $21.89\text{ mA}$ | $21.93\text{ mA}$ | KCL verificat la borna pozitivă |
| **Putere $P_{R1}$** | $104.2\text{ mW}$ | $104.6\text{ mW}$ | Sub limita de $0.25\text{ W}$ a unui rezistor standard |
| **Putere $P_{R2}$** | $49.0\text{ mW}$ | $49.2\text{ mW}$ | Sub limita de $0.25\text{ W}$ a unui rezistor standard |

* **Fișier export Falstad:** `ex2.txt`

---

## 3. Circuit RC (12 V DC)

### Descrierea Circuitului
Un circuit de temporizare RC alimentat de la o sursă continuă de $12\text{ V}$. Un buton cu revenire (push button) conectează sursa pentru a încărca grupul de două condensatoare prin rezistorul de încărcare $R_{\text{chg}} = 100\,\Omega$. La eliberarea butonului, sursa este deconectată, iar grupul de condensatoare se descarcă prin LED și rezistorul de descărcare $R_{\text{dis}} = 100\,\Omega$, generând efectul de stingere treptată (fade-out).

* **Componente:** $V_{\text{sursă}} = 12\text{ V}$, $C_1 = C_2 = 100\,\mu\text{F}$, $R_1 = R_2 = 100\,\Omega$.
* **Comparație calitativă:** Când condensatorii sunt în paralel, capacitatea echivalentă este de 4 ori mai mare decât în serie ($200\,\mu\text{F}$ față de $50\,\mu\text{F}$), așadar **lumina LED-ului se stinge mult mai lent**.

### Calcule Teoretice

#### A. Configurația în Serie

<img width="764" height="744" alt="image" src="https://github.com/user-attachments/assets/240a91c0-1a08-43ee-bacc-bf53c725c66d" />


* **Capacitatea echivalentă ($C_e$):**
  $$C_e = \frac{C_1 \cdot C_2}{C_1 + C_2} = \frac{100\,\mu\text{F} \times 100\,\mu\text{F}}{200\,\mu\text{F}} = \frac{10000}{200} = \mathbf{50\,\mu\text{F}}$$
* **Constanta de timp ($\tau$):**
  $$\tau = R \cdot C_e = 100\,\Omega \times 50\,\mu\text{F} = \mathbf{5\text{ ms}}$$
* **Timpul până la pragul ales ($V_{\text{prag}} = 6\text{ V}$):**
  $$t_{\text{descărcare}} = \tau \cdot \ln\left(\frac{12}{6}\right) = 5\text{ ms} \cdot \ln(2) \approx \mathbf{3.46\text{ ms}}$$

#### B. Configurația în Paralel

<img width="808" height="762" alt="image" src="https://github.com/user-attachments/assets/8e8ffaf7-054d-4e30-9a64-b15627646366" />


* **Capacitatea echivalentă ($C_e$):**
  $$C_e = C_1 + C_2 = 100\,\mu\text{F} + 100\,\mu\text{F} = \mathbf{200\,\mu\text{F}}$$
* **Constanta de timp ($\tau$):**
  $$\tau = C_e \cdot R = 200\,\mu\text{F} \times 100\,\Omega = \mathbf{20\text{ ms}}$$
* **Timpul până la pragul ales ($V_{\text{prag}} = 6\text{ V}$):**
  $$t_{\text{descărcare}} = \tau \cdot \ln\left(\frac{12}{6}\right) = 20\text{ ms} \cdot \ln(2) \approx \mathbf{13.86\text{ ms}}$$

### Comparație: Teorie vs. Simulare Falstad

| Configurație | Constanta $\tau$ Teoretică | Timp Calculat $t$ (la $6\text{ V}$) | Timp Măsurat în Falstad | Observații |
| :--- | :---: | :---: | :---: | :--- |
| **Serie ($50\,\mu\text{F}$)** | $5.00\text{ ms}$ | $3.46\text{ ms}$ | $4.25\text{ ms}$ | Prag măsurat cu cursorul pe grafic |
| **Paralel ($200\,\mu\text{F}$)** | $20.00\text{ ms}$ | $13.86\text{ ms}$ | $14.25\text{ ms}$ | Prag măsurat cu cursorul pe grafic |

* **Explicația diferenței:** Formula teoretică ideală ia în calcul o descărcare asimptotică simplă către $0\text{ V}$. În circuitul real și simulat, LED-ul este un element neliniar ce are o tensiune de deschidere ($V_F \approx 1.8\text{ V} - 2.0\text{ V}$), ceea ce încetinește ușor curba de descărcare pe măsură ce tensiunea scade spre valoarea de prag.

* **Fișiere export Falstad:**
  * `ex3_serie.txt`
  * `ex3_paralel.txt`

---

## 4. Secțiunea Bonus: Regulator Dinamic al Vitezei de Stingere (Selector de Capacitate)

<img width="920" height="754" alt="image" src="https://github.com/user-attachments/assets/afcb3734-7eb0-45a7-bfb6-c868537e4e53" />


### Descrierea și Funcționarea Circuitului
Pentru realizarea bonusului au fost utilizate doar componente de același tip cu cele folosite anterior (condensatoare, comutator și rezistoare), transformând circuitul RC într-un sistem cu **două viteze de fade-out selectabile direct**.

In circuit a ramas un singur condensator, iar rezistorului conectat cu condensatorul (R1) i s-a adaugat un alt rezistor (R2) in paralel, care este legat in serie de un switch. Cand switch-ul este inchis rezistoarele sunt in paralel si rezistenta este mai mica, facand ca lumina becului sa stinga mai repede. Cand switch-ul este deschis, ramane doar rezistenta R1 facand ca lumina sa se stinga mai incet.

Această modificare permite utilizatorului să comute oricând între o stingere scurtă și una lungă fără a fi nevoie de recablarea circuitului.

* **Fișier export Falstad:** `bonus.txt`
