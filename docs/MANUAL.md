# ESP32-S3-WROOM-1 board – Design manual

This manual explains the board from the electrical point of view: how each block works, why those components and values were chosen, and how the PCB is laid out, with the data needed to rebuild it from scratch.

Conventions: dimensions in millimetres; coordinates are KiCad coordinates, with X to the right and Y pointing down; "pin N" is a pin of the module (1–41) and "IOx" is GPIOx of the chip; the source of a figure is given in square brackets, for example \[DS Tab. 3-1\] [(section 12)](#sec-12).

**Contents**

- [1. Overview](#sec-1) · [What happens when you plug in the cable](#sec-power-up)
- [2. Design choices](#sec-2)
- [3. Schematic](#sec-3): [3.1 USB-C](#sec-3-1) · [3.2 CC](#sec-3-2) · [3.3 ESD](#sec-3-3) · [3.4 USB series resistors](#sec-3-4) · [3.5 Regulator](#sec-3-5) · [3.6 Module capacitors](#sec-3-6) · [3.7 EN and Reset](#sec-3-7) · [3.8 Boot](#sec-3-8) · [3.9 Strapping](#sec-3-9) · [3.10 LED](#sec-3-10) · [3.11 Headers](#sec-3-11) · [3.12 Nets](#sec-3-12) · [3.13 KiCad](#sec-3-13)
- [4. Components and footprints](#sec-4): [4.1 BOM](#sec-4-1) · [4.2 Footprints](#sec-4-2)
- [5. PCB](#sec-5): [5.1 Layers](#sec-5-1) · [5.2 Rules, tracks and vias](#sec-5-2) · [5.3 Outline and antenna](#sec-5-3) · [5.4 Placement](#sec-5-4) · [5.5 USB pair](#sec-5-5) · [5.6 Power](#sec-5-6) · [5.7 Ground](#sec-5-7) · [5.8 Control, GPIO and LED](#sec-5-8)
- [6. Verification and testing](#sec-6): [6.1 ERC and DRC](#sec-6-1) · [6.2 Board test](#sec-6-2) · [6.3 Load test](#sec-6-3)
- [7. Manufacturing and assembly](#sec-7): [7.1 Files](#sec-7-1) · [7.2 PCB options](#sec-7-2) · [7.3 JLCPCB assembly](#sec-7-3) · [7.4 Hand assembly](#sec-7-4)
- [8. Using the board](#sec-8): [8.1 Power](#sec-8-1) · [8.2 Arduino IDE](#sec-8-2) · [8.3 First upload](#sec-8-3) · [8.4 What to connect](#sec-8-4)
- [9. Limitations and improvements](#sec-9)
- [10. Rebuilding the board from scratch](#sec-10)
- [11. Glossary](#sec-11) · [12. Sources](#sec-12)

<a id="sec-1"></a>

## 1. Overview

The board is a minimal development board for the ESP32-S3-WROOM-1-N8 module: a single USB-C connector powers and programs it, and 31 GPIOs come out on two 1×17 headers with 2.54 mm pitch.

It measures 43.68 × 48.82 mm and has 4 copper layers and 23 components, all on the top side: 19 surface-mount and 4 through-hole (two buttons and two headers).

| Item | Value |
| --- | --- |
| Module | ESP32-S3-WROOM-1-N8: 2.4 GHz Wi-Fi, Bluetooth 5 LE, 8 MB flash, no PSRAM, antenna on the module PCB |
| Power | 5 V from USB-C (VBUS) → AP2112K-3.3 linear regulator → 3.3 V, up to 600 mA |
| Connection to the PC | the chip's native USB on IO19 (D−) and IO20 (D+), Full-Speed 12 Mbit/s, no USB-to-serial converter |
| Protection | USBLC6-2SC6 ESD diodes on D+, D− and VBUS; 22 Ω resistors in series with D+ and D− |
| Buttons and LED | Reset (pulls EN to ground), Boot (pulls IO0 to ground); blue LED on when 3.3 V is present |
| Available pins | 31 GPIOs, plus GND, 3.3 V and EN, on two 1×17 headers |
| PCB | 4 layers, 1.6 mm, module antenna beyond the board edge |
| Not included | 5 V pin, access to UART0, mounting holes |

![USB 5 V becomes 3.3 V; USB data passes through the ESD protection](images/block-diagram.png)

The 5 V from USB becomes 3.3 V in the regulator and reaches the module through the inner copper plane and capacitors C4–C5. D+ and D− first go through the ESD protection and then through the 22 Ω resistors.

<a id="sec-power-up"></a>

### What happens when you plug in the cable

1. The charger or PC sees the two 5.1 kΩ resistors on the CC pins and puts 5 V on VBUS [(3.2)](#sec-3-2).
2. Regulator U2 turns the 5 V into 3.3 V and feeds it to the module through the +3.3 V plane [(3.5)](#sec-3-5).
3. The R3–C6 network holds the EN pin low for about 15 ms, so the chip only starts once the supply is stable [(3.7)](#sec-3-7).
4. When EN goes high, the chip reads the strapping pins: with IO0 high it runs the program from flash [(3.9)](#sec-3-9).
5. The PC recognises the board as a USB serial port (USB Serial/JTAG) and can program it [(8.2)](#sec-8-2).

<a id="sec-2"></a>

## 2. Design choices

Eight choices made at the start set the rest of the design.

| Choice | Why | Consequence |
| --- | --- | --- |
| ESP32-S3 | 802.11 b/g/n Wi-Fi and Bluetooth 5 LE, built-in USB (Serial/JTAG and OTG Full-Speed), dual-core CPU up to 240 MHz, 36 GPIOs on the module \[DS §1.1, HDG §1.3.13\] | programming and debugging without extra chips |
| WROOM-1 module instead of the bare chip | contains the chip, flash, 40 MHz crystal, RF matching network, antenna and shield, and is already radio-certified \[DS §1.1\]: the board has no RF circuitry | 18 × 25.5 mm footprint and a constraint on the antenna position [(5.3)](#sec-5-3) |
| N8 variant | 8 MB Quad SPI flash, no PSRAM, −40 to 85 °C \[DS Tab. 1-1\] | on a variant with octal PSRAM (R8, R16V) pins IO35, IO36 and IO37 are taken and must not be used \[DS Tab. 3-1\] |
| Native USB | IO19 and IO20 already are D− and D+ \[DS Tab. 3-1\]: no CH340 or CP2102; serial, JTAG and uploads share the same cable | if a program disables USB, Boot and Reset are needed to upload again \[HDG §1.5\] [(8.3)](#sec-8-3) |
| No UART0 connector | USB already does everything the UART would be needed for, and UART lines should be kept away from the antenna \[HDG §1.4.4\] | Espressif's RF test firmware, which only works on UART0, cannot be used \[HDG §1.5\] |
| Linear regulator (LDO) | from 5 V to 3.3 V at less than 0.6 A an LDO is simple, needs no inductor and creates no switching noise near the radio | efficiency at most 66 %: the rest becomes heat [(3.5)](#sec-3-5) |
| 4 copper layers | the guidelines ask for a continuous ground plane under components and signals \[HDG §1.4.1\]; the second inner layer carries 3.3 V everywhere | PCB more expensive than a 2-layer one |
| Hand assembly possible | 0805 resistors and capacitors with extended pads (HandSolder), through-hole buttons and headers, headers 35.56 mm = 14 × 2.54 mm apart | board a little larger than the minimum |

<a id="sec-3"></a>

## 3. Schematic

The schematic is a single sheet with nine blocks: USB-C connector, CC resistors, ESD protection, USB series resistors, regulator, module capacitors, reset network, Boot button and LED. Everything else is the connections to the headers.

The basic module connection (symbol `RF_Module:ESP32-S3-WROOM-1`) follows Espressif's peripheral schematic \[DS Fig. 9-1\], with the additions from the guidelines \[HDG\].

<a id="sec-3-1"></a>

### 3.1 USB-C connector (J1)

J1 is a 16-pin USB 2.0-only USB-C connector, the HRO TYPE-C-31-M-12: it carries 5 V and the D+/D− data pair.

- **USB 2.0 only**: the ESP32-S3 speaks USB Full-Speed, 12 Mbit/s \[HDG §1.3.13\]. A full 24-pin connector would add the SuperSpeed pairs, which are not needed.
- **16 pins**: compared with the 14-pin version it adds SBU1 and SBU2, which are not used; it is the most common version and its footprint is in the KiCad library.
- Symbol `Connector:USB_C_Receptacle_USB2.0_16P`, footprint `Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12`.

| J1 pin | Signal | Connected to | Why |
| --- | --- | --- | --- |
| A1, B12, A12, B1 | GND | ground | current return |
| A4, B9, A9, B4 | VBUS (5 V) | U3 pin 5, C1, U2 pins 1 and 3 | board supply |
| A5 | CC1 | R1 → GND | tells the source that a device needs power [(3.2)](#sec-3-2) |
| B5 | CC2 | R2 → GND | the same, for the other plug orientation |
| A6, B6 | D+ | U3 pins 3 and 4, then R6 | USB data |
| A7, B7 | D− | U3 pins 1 and 6, then R5 | USB data |
| A8, B8 | SBU1, SBU2 | not connected | only used by alternate modes (video, audio) |
| S1 (4 tabs) | metal shell | GND | the connector shield goes to ground |

D+ and D− appear twice because the plug is reversible: a USB 2.0 cable has a single pair, which lands on A6/A7 or on B6/B7 depending on the orientation. On the board the two pairs must therefore be joined. VBUS and GND have 4 pins each for the same reason and to carry more current.

<a id="sec-3-2"></a>

### 3.2 CC pin resistors (R1, R2)

The two 5.1 kΩ resistors to ground, one per CC pin, tell the USB-C source that a device that needs power is connected.

- The source (charger or PC port) has a pull-up resistor Rp on its CC pins and only switches on 5 V when it sees a pull-down resistor Rd \[USB-C\].
- Without Rd, with a C-to-C cable the board would stay off. With an A-to-C cable it would work anyway, because the Rp is inside the cable.
- The value is set by the specification: Rd = 5.1 kΩ \[USB-C\]. Controllers implement it between 4.6 and 5.6 kΩ \[USB-C, TUSB422\], so a 1 % resistor is enough.
- **One resistor per pin, never a single shared one.** The specification requires a separate Rd on CC1 and on CC2: with a single resistor, chargers do not power the device when an e-marked cable is used \[USB-C, Leung\].

Rp and Rd form a divider, and the voltage on CC tells how much current the source offers. With the 56 kΩ Rp of a normal USB port:

$$
V_{CC} = 5\,\text{V} \cdot \frac{R_d}{R_p + R_d} = 5\,\text{V} \cdot \frac{5.1\,\text{k}\Omega}{56\,\text{k}\Omega + 5.1\,\text{k}\Omega} \approx 0.42\,\text{V}
$$

| Current offered by the source | Rp to 5 V | V on CC with Rd = 5.1 kΩ | Valid range |
| --- | --- | --- | --- |
| default USB (500 mA with USB 2.0) | 56 kΩ | 0.42 V | 0.25–0.61 V |
| 1.5 A | 22 kΩ | 0.94 V | 0.70–1.16 V |
| 3.0 A | 10 kΩ | 1.69 V | 1.31–2.04 V |

Rp values from \[USB-C\], ranges from \[USB-C, TUSB422\]. The board does not measure the CC pins: it draws less than 500 mA, which any source can supply.

<a id="sec-3-3"></a>

### 3.3 ESD protection (U3)

U3 (USBLC6-2SC6) diverts to ground the electrostatic discharges that enter through the connector, before they reach the module.

- For each data line it has two diodes, to VBUS and to GND, plus a protection diode between VBUS and GND: a discharge on D+ or D− ends up on the supply rails and is clamped.
- It withstands 8 kV contact and 15 kV air discharge (IEC 61000-4-2, level 4) \[ST\].
- It adds only 2.5 pF typical (3.5 pF maximum) between line and ground \[ST\]: far too little to disturb 12 Mbit/s signals.
- Its VBUS pin also protects the power input, as the guidelines recommend \[HDG §1.3.2, ST\].

| U3 pin | Name \[ST\] | Net | Note |
| --- | --- | --- | --- |
| 1 and 6 | I/O1 | `USB_D-` | both pins are the same line |
| 3 and 4 | I/O2 | `USB_D+` | both pins are the same line |
| 5 | VBUS | VBUS | diode reference and VBUS protection |
| 2 | GND | GND | discharge return |

Both pins of each line are connected: the track enters on one side of the chip and leaves on the other. U3 goes as close as possible to the connector \[ST\] [(5.4)](#sec-5-4).

<a id="sec-3-4"></a>

### 3.4 USB series resistors (R5, R6)

The 22 Ω resistors R5 (on D−) and R6 (on D+) damp reflections and current spikes on the USB lines. Espressif suggests 22 or 33 Ω as a starting value \[HDG §1.3.13\].

- The resistor adds to the output impedance of the driver: edges become slightly softer and ringing is reduced.
- They go close to the chip \[HDG §1.3.13\]. The guidelines also provide for capacitors to ground, not fitted initially: there are none here, they are only needed if an electromagnetic compatibility test calls for them.

Each resistor splits its line into two nets:

| Net | Connects |
| --- | --- |
| `USB_D-` | J1 A7 and B7, U3 pins 1 and 6, R5 pin 1 |
| `ESP_D-` | R5 pin 2, module pin 13 (IO19 = USB\_D−) \[DS Tab. 3-1\] |
| `USB_D+` | J1 A6 and B6, U3 pins 3 and 4, R6 pin 1 |
| `ESP_D+` | R6 pin 2, module pin 14 (IO20 = USB\_D+) \[DS Tab. 3-1\] |

<a id="sec-3-5"></a>

### 3.5 3.3 V regulator (U2, C1, C2, C3)

U2 is an AP2112K-3.3 low-dropout linear regulator (LDO): it turns the 5 V of VBUS into 3.3 V and supplies at least 600 mA continuous, in the SOT-23-5 (SOT25) package \[AP\].

| Pin | Name \[AP\] | Connected to | Why |
| --- | --- | --- | --- |
| 1 | VIN | VBUS (5 V) | input |
| 2 | GND | GND | ground and main heat path |
| 3 | EN | VBUS | regulator always on when USB is present: on above 1.5 V and off below 0.4 V \[AP\] |
| 4 | NC | nothing | not connected internally \[AP\] |
| 5 | VOUT | +3.3 V | regulated output, ±1.5 % accuracy \[AP\] |

**Dropout.** At 600 mA it is 250 mV typical and 400 mV maximum; at 300 mA it drops to 125 mV typical \[AP\]. The minimum input voltage is therefore:

$$
V_{IN,\min} = V_{OUT} + V_{DO,\max} = 3.3\,\text{V} + 0.4\,\text{V} = 3.7\,\text{V}
$$

USB provides about 5 V: there is margin even with a long cable that drops a few tenths of a volt.

**Input voltage.** The datasheet recommends 2.5 to 6.0 V, with an absolute maximum of 6.5 V \[AP\]. The board has no 5 V pin, so it cannot be powered by mistake from a higher voltage.

**C1 = 10 µF at the input.** The guidelines ask for at least 10 µF where the power enters the board \[HDG §1.3.2\]. The datasheet tests the regulator with 1 µF ceramic at the input and output and recommends X5R or X7R dielectric \[AP\].

**C2 = 10 µF and C3 = 100 nF at the output.** The regulator is stable with 1 µF ceramic, tantalum or electrolytic capacitors, and the datasheet sets no minimum ESR \[AP\]: with ceramic capacitors only (C2, C3 and the module's C4) it stays stable. C2 provides stability, C3 a fast path for high-frequency noise.

**Quiescent current and protections.** With no load the regulator draws 55 µA typical. On a short circuit it limits the current to 50 mA, and at 160 °C it shuts down by itself, restarting 25 °C lower \[AP\].

**Efficiency.** A linear regulator turns the whole voltage difference into heat, so the maximum efficiency is:

$$
\eta = \frac{V_{OUT}}{V_{IN}} = \frac{3.3\,\text{V}}{5\,\text{V}} = 66\,\%
$$

**Heat.** The dissipated power and the rise in chip temperature are:

$$
P = (V_{IN} - V_{OUT}) \cdot I = 1.7\,\text{V} \cdot I \qquad\qquad T_J = T_A + P \cdot \theta_{JA}
$$

With the datasheet θJA of 184 °C/W \[AP\] and 25 °C ambient:

| Current | Power | Expected chip temperature |
| --- | --- | --- |
| 100 mA (estimated average use) | 0.17 W | 56 °C |
| 355 mA (continuous Wi-Fi transmission \[DS Tab. 6-4\]) | 0.60 W | 136 °C |
| 500 mA (ESP32-S3 maximum) | 0.85 W | 181 °C: thermal protection trips |

These numbers are the worst case. In the load test [(6.3)](#sec-6-3), with 15 minutes of Wi-Fi at maximum power, U2 stayed around 50–60 °C on the surface (estimated by touch) and never went into protection. There are two reasons: the datasheet θJA applies to a test board with very little copper, whereas here pin 2 is connected to the inner planes, which spread the heat; and the radio does not transmit all the time, so the average current is lower than the 355 mA peak.

<a id="sec-3-6"></a>

### 3.6 Module capacitors (C4, C5)

C4 (22 µF) and C5 (100 nF) are the module's energy reserve: they supply the radio's current peaks before the regulator, about 25 mm away, has time to react.

- The values come from Espressif's schematic: 22 µF and 0.1 µF on the 3V3 pin \[DS Fig. 9-1\]. The guidelines ask for at least 10 µF near the chip, with 0.1 or 1 µF in parallel \[HDG §1.4.2\].
- **Why two values.** The large capacitor holds a lot of charge, but its parasitic inductance (ESL) slows it down at high frequencies. The 100 nF holds less charge but responds at higher frequencies: together they cover a wider range.
- **How much they matter.** When Wi-Fi goes from receive (95 mA) to transmit (355 mA) \[DS Tab. 6-4\], the current rises by about 0.26 A. If the regulator took 10 µs to react (example value, not from the datasheet), the 32 µF of C4 + C2 would drop:

$$
\Delta V = \frac{I \cdot \Delta t}{C} = \frac{0.26\,\text{A} \cdot 10\,\mu\text{s}}{32\,\mu\text{F}} \approx 81\,\text{mV}
$$

- **Order on the PCB.** C5 (100 nF) is closest to pin 2, then C4, then the via to the +3.3 V plane [(5.6)](#sec-5-6): the smallest one serves the fastest currents, where every millimetre of track counts.
- **Capacitance loss with voltage (DC bias).** X5R and X7R ceramics lose capacitance with a DC voltage across them: choose them rated at least 10 V, checking the capacitance-versus-voltage curve in the capacitor's datasheet.

<a id="sec-3-7"></a>

### 3.7 EN pin and Reset button (R3, C6, R4, C7, SW1)

EN turns the chip on when high and resets it when low: R3 and C6 make it rise late at power-up, SW1 pulls it to ground for a reset.

![R3 and C6 delay the rise of EN; SW1 pulls it to ground through R4](images/reset-circuit.png)

- EN must never be left floating \[DS Tab. 3-1\].
- R3 = 10 kΩ from +3.3 V to EN and C6 = 1 µF from EN to ground are the values recommended by Espressif \[DS §9, HDG §1.3.3\].
- **Why the delay.** The internal supplies must be stable for at least 50 µs before EN rises (tSTBL) \[DS Tab. 4-6\]. EN counts as high above 0.75 × VDD \[DS Tab. 6-3\].

C7 is in parallel with C6 through R4, which is 0 Ω, so EN sees 1.1 µF. The time constant and the moment EN crosses 0.75 × VDD are:

$$
\tau = R_3 \cdot (C_6 + C_7) = 10\,\text{k}\Omega \cdot 1.1\,\mu\text{F} = 11\,\text{ms}
$$

$$
t_{EN} = \tau \cdot \ln\frac{1}{1 - 0.75} = 11\,\text{ms} \cdot \ln 4 \approx 15\,\text{ms}
$$

The chip therefore starts about 15 ms after the 3.3 V has risen, far more than the required 50 µs. The calculation assumes the 3.3 V rises quickly, as it does with an LDO powered from USB.

- **Reset.** SW1 pulls the C7 node to ground and, through R4, EN as well. The chip resets if EN stays below 0.25 × VDD for at least 50 µs (tRST) \[DS Tab. 4-6, 6-3\]: a press of a finger lasts much longer.
- **With the button pressed** R3 carries 3.3 V / 10 kΩ = 0.33 mA, a negligible current. On release EN rises again with the same time constant and the chip restarts.
- **R4 = 0 Ω and C7 = 100 nF** follow Espressif's schematic, which has 0 Ω and 0.1 µF near the button \[DS Fig. 9-1\]. R4 is a jumper: it can become a 100 Ω–1 kΩ resistor to limit the discharge current of C6 through the button and to separate EN from the long track. C7 filters noise and contact bounce.
- **EN on the header.** EN also comes out on J3 pin 3: an external circuit can reset the board by pulling it to ground.

**Note:** the guidelines ask for the EN track to be as short as possible, to avoid resets caused by noise \[HDG §1.3.3\]. Here the button is at the bottom and the track is long [(5.8)](#sec-5-8); C6, 6 mm from the pin, keeps EN stable.

<a id="sec-3-8"></a>

### 3.8 Boot button (SW3)

SW3 connects IO0 to ground: if it is pressed while the chip comes out of reset, the chip starts in download mode instead of running the program in flash.

- IO0 has a weak internal pull-up, about 45 kΩ \[DS Tab. 6-3\]: by default it reads 1 and the chip runs the program from flash (SPI Boot) \[DS Tab. 4-1, 4-3\].
- With IO0 = 0 and IO46 = 0 at reset the chip enters Joint Download Boot and accepts new firmware over USB or UART0 \[DS Tab. 4-3\].
- The chip reads IO0 when EN rises, and IO0 must stay stable for another 3 ms (tH) \[DS Tab. 4-2\]: this is why Boot is released after Reset. The procedure is [in 8.3](#sec-8-3).
- **No capacitor on IO0**: a large capacitance on GPIO0 can make the chip enter download mode by mistake \[HDG §1.3.9\].
- IO0 is not routed to the headers because it is reserved for the button. After start-up it is a normal GPIO, so the program can read the Boot button.

<a id="sec-3-9"></a>

### 3.9 Strapping pins

The strapping pins are four GPIOs that the chip reads only once, when coming out of reset, to decide how to start; after 3 ms they become normal GPIOs again \[DS §4, Tab. 4-2\].

| Pin | Default \[DS Tab. 4-1\] | What it sets | Where it goes | Rule |
| --- | --- | --- | --- | --- |
| IO0 (pin 27) | weak pull-up → 1 | boot mode, together with IO46 \[DS Tab. 4-3\] | Boot button | low at reset = download |
| IO46 (pin 16) | weak pull-down → 0 | boot mode and ROM messages \[DS §4.1, §4.3\] | J3 pin 14 | do not hold it high at reset: IO0 = 0 with IO46 = 1 is not a valid combination \[DS Tab. 4-3\] |
| IO45 (pin 26) | weak pull-down → 0 | flash voltage: 0 = 3.3 V, 1 = 1.8 V \[DS Tab. 4-4\] | J4 pin 11 | do not hold it high at reset: the 3.3 V flash would get 1.8 V and the chip would not start \[HDG §1.3.1\] |
| IO3 (pin 15) | floating | JTAG source, only if an eFuse is programmed \[DS Tab. 4-5\] | J3 pin 13 | with factory eFuses its value is ignored |

On the silkscreen IO3, IO45 and IO46 have an asterisk (3\*, 45\*, 46\*), as a reminder not to connect circuits that force them at power-up \[HDG §1.3.10\].

<a id="sec-3-10"></a>

### 3.10 Power LED (D1, R7)

D1 is a blue 0805 LED (KT-0805B) connected between +3.3 V and ground through the 330 Ω R7: it lights up when 3.3 V is present, so it shows at once that cable, connector and regulator work.

- **LED voltage.** A blue LED has a high forward voltage (Vf), about 3.1 V at 5 mA according to the part's data sheet, a few tenths less at low currents. With 3.3 V only a few tenths of a volt are left across the resistor, so the current depends strongly on Vf and varies from one LED to another.
- **Current.** The resistor takes the voltage left over after the LED. Check the case with the highest current (low Vf) and verify that the LED still lights with a high Vf:

$$
I = \frac{3.3\,\text{V} - V_f}{R_7} \quad\Rightarrow\quad V_f = 2.5\,\text{V}: \ 2.4\,\text{mA} \qquad V_f = 2.8\,\text{V}: \ 1.5\,\text{mA} \qquad V_f = 3.1\,\text{V}: \ 0.6\,\text{mA}
$$

- **Power in R7.** In the worst case it is far below the 125 mW of an 0805:

$$
P = I^2 \cdot R_7 = (2.4\,\text{mA})^2 \cdot 330\,\Omega \approx 1.9\,\text{mW}
$$

- **Brightness.** At 1–2 mA a blue LED is clearly visible indoors. To make it dimmer, a larger R7 (470 or 680 Ω) is enough: the current drops and the rest of the circuit does not change.
- **Polarity.** In the `Device:LED` symbol pin 1 is the cathode (K) and pin 2 the anode (A): the anode goes to R7, the cathode to ground. On the footprint pad 1 is the cathode, marked on the silkscreen.
- The order of R7 and D1 does not matter: they are in series and carry the same current.

<a id="sec-3-11"></a>

### 3.11 Headers J3 and J4

Every free GPIO goes to a header pin through a global label with its name. The header pin order is the same as the module pin order, so the tracks do not cross and the GPIOs appear in the same sequence as in the datasheet.

![31 GPIOs come out on two headers, in the same order as the module pins](images/header-pinout.png)

- **J3 (left)** follows module pins 1→19, skipping 13 and 14 (USB).
- **J4 (right)** follows pins 39→20, skipping 37 and 36 (TXD0 and RXD0, not connected) and 27 (IO0, Boot button).
- **31 GPIOs** in total: the 36 of the module \[DS §1.1\] minus IO19 and IO20 (USB), IO43 and IO44 (UART0) and IO0 (Boot).

| J3 | Net | Module pin | Useful functions \[DS Tab. 3-1\] |
| --- | --- | --- | --- |
| 1 | GND | 1 | ground (square pad) |
| 2 | +3.3 V | 2 | 3.3 V output; never 5 V here |
| 3 | EN | 3 | reset, active low |
| 4 | IO4 | 4 | TOUCH4, ADC1\_CH3 |
| 5 | IO5 | 5 | TOUCH5, ADC1\_CH4 |
| 6 | IO6 | 6 | TOUCH6, ADC1\_CH5 |
| 7 | IO7 | 7 | TOUCH7, ADC1\_CH6 |
| 8 | IO15 | 8 | ADC2\_CH4, XTAL\_32K\_P |
| 9 | IO16 | 9 | ADC2\_CH5, XTAL\_32K\_N |
| 10 | IO17 | 10 | U1TXD, ADC2\_CH6 |
| 11 | IO18 | 11 | U1RXD, ADC2\_CH7 |
| 12 | IO8 | 12 | TOUCH8, ADC1\_CH7 |
| 13 | IO3 | 15 | TOUCH3, ADC1\_CH2; strapping |
| 14 | IO46 | 16 | GPIO only; strapping |
| 15 | IO9 | 17 | TOUCH9, ADC1\_CH8 |
| 16 | IO10 | 18 | TOUCH10, ADC1\_CH9 |
| 17 | IO11 | 19 | TOUCH11, ADC2\_CH0 |

| J4 | Net | Module pin | Useful functions \[DS Tab. 3-1\] |
| --- | --- | --- | --- |
| 1 | IO1 | 39 | TOUCH1, ADC1\_CH0 (square pad) |
| 2 | IO2 | 38 | TOUCH2, ADC1\_CH1 |
| 3 | IO42 | 35 | MTMS (JTAG) |
| 4 | IO41 | 34 | MTDI (JTAG) |
| 5 | IO40 | 33 | MTDO (JTAG) |
| 6 | IO39 | 32 | MTCK (JTAG) |
| 7 | IO38 | 31 | FSPIWP |
| 8 | IO37 | 30 | FSPIQ; used by the PSRAM on R8 variants |
| 9 | IO36 | 29 | FSPICLK; used by the PSRAM on R8 variants |
| 10 | IO35 | 28 | FSPID; used by the PSRAM on R8 variants |
| 11 | IO45 | 26 | GPIO only; strapping |
| 12 | IO48 | 25 | SPICLK\_N\_DIFF |
| 13 | IO47 | 24 | SPICLK\_P\_DIFF |
| 14 | IO21 | 23 | RTC\_GPIO21 |
| 15 | IO14 | 22 | TOUCH14, ADC2\_CH3 |
| 16 | IO13 | 21 | TOUCH13, ADC2\_CH2 |
| 17 | IO12 | 20 | TOUCH12, ADC2\_CH1 |

<a id="sec-3-12"></a>

### 3.12 Nets and unconnected pins

The board has 44 connected nets: 13 for power, USB, control and LED, plus the 31 GPIOs that go one per pin to the headers [(3.11)](#sec-3-11).

| Net | Connects | Function |
| --- | --- | --- |
| VBUS (in the file `Net-(U2-EN)`) | J1 A4, B9, A9, B4; U3 pin 5; C1; U2 pin 1 (VIN) and 3 (EN) | 5 V from USB |
| `+3.3V` | U2 pin 5 (VOUT); C2, C3, C4, C5, R3, R7; module pin 2; J3 pin 2; In2 plane | 3.3 V supply |
| `GND` | J1 ground and shell, U2 pin 2, U3 pin 2, module pins 1, 40 and 41, C1–C7, R1, R2, SW1, SW3, J3 pin 1, D1 cathode; In1 plane | ground |
| `EN` | module pin 3, R3, C6, R4, J3 pin 3 | power-on and reset |
| `Net-(C7-Pad1)` | R4, C7, SW1 | Reset button node |
| `IO0` | module pin 27, SW3 | Boot button |
| `Net-(J1-CC1)`, `Net-(J1-CC2)` | J1 A5 with R1; J1 B5 with R2 | CC1 and CC2 |
| `USB_D+`, `USB_D-` | J1, U3, connector side of R6 and R5 | USB data, connector side |
| `ESP_D+`, `ESP_D-` | R6 and R5, module pins 14 and 13 | USB data, module side |
| `Net-(D1-A)` | R7, D1 anode | power LED |

Pins left free have the "no connect" symbol (an X) in the schematic, which tells the ERC that they are free on purpose:

| Pin | Why it is left free |
| --- | --- |
| J1 A8 and B8 (SBU1, SBU2) | only used by USB-C alternate modes |
| Module pins 36 (RXD0 = IO44) and 37 (TXD0 = IO43) | UART0 not used; the ROM still prints its boot messages there, harmlessly \[DS §4.3\] |
| U2 pin 4 (NC) | not connected inside the regulator \[AP\]; in the KiCad symbol it is already of type "not connected" |

<a id="sec-3-13"></a>

### 3.13 KiCad schematic conventions

The schematic is a single A3 sheet in KiCad 9.0; the electrical rules check (ERC) gives 0 errors and 0 warnings [(6.1)](#sec-6-1).

- **Global labels.** Two labels with the same name are the same net even without a wire: `IO4` on module pin 4 and `IO4` on J3 pin 4 are connected. With 40 pins on the module, wires would cross the whole sheet; with labels each block can be read on its own. The label must touch the end of a wire or the pin: a label that is close but not touching connects nothing.
- **Typos.** The ERC rule "global label appears only once" is set as a warning: a label that appears only once is almost always a typo, such as `I04` instead of `IO4`.
- **Power symbols.** `+3.3V` and `GND` are global by definition and tell the ERC that those nets are supplies.
- **PWR\_FLAG.** The ERC checks that every power input (the module's 3V3, the regulator's VIN, the GNDs) is driven by a power output. VBUS and ground come from the connector, whose pins are passive: two PWR\_FLAG symbols, one on VBUS and one on GND, tell the ERC that those nets are powered from outside. +3.3 V does not need one, because the regulator's VOUT pin is already a power output.
- **Automatic names.** Nets without a label take their name from the first pin KiCad finds: this is why the 5 V net is called `Net-(U2-EN)`. Giving it a `VBUS` label makes schematic and PCB easier to read.
- **From schematic to PCB.** Every change is carried to the PCB with Tools → Update PCB from Schematic (F8), then the DRC is run again with the schematic parity check.

<a id="sec-4"></a>

## 4. Components and footprints

The board uses 23 components of 16 types; all passives are 0805 and all footprints come from the standard KiCad libraries.

<a id="sec-4-1"></a>

### 4.1 Bill of materials

| References | Qty | Value | Package | LCSC part | Requirement | Function |
| --- | --- | --- | --- | --- | --- | --- |
| C1 | 1 | 10 µF | 0805 | C15850 | X5R or X7R ceramic, at least 16 V | regulator input (works at 5 V) |
| C2 | 1 | 10 µF | 0805 | C15850 | X5R or X7R ceramic, at least 10 V | regulator output |
| C3, C5, C7 | 3 | 100 nF | 0805 | C49678 | X7R ceramic, at least 16 V | decoupling and reset filter |
| C4 | 1 | 22 µF | 0805 | C45783 | X5R or X7R ceramic, at least 10 V | module energy reserve |
| C6 | 1 | 1 µF | 0805 | C28323 | X7R ceramic, at least 10 V | EN delay |
| R1, R2 | 2 | 5.1 kΩ | 0805 | C27834 | 1 % tolerance | Rd on the CC pins |
| R3 | 1 | 10 kΩ | 0805 | C17414 | 1 % or 5 % | EN pull-up |
| R4 | 1 | 0 Ω | 0805 | C17477 | jumper | connects the Reset button to EN |
| R5, R6 | 2 | 22 Ω | 0805 | C17561 | 1 % tolerance | series resistors on D− and D+ |
| R7 | 1 | 330 Ω | 0805 | C17630 | 5 % or 1 % | LED current between 0.6 and 2.4 mA |
| D1 | 1 | blue LED KT-0805B | 0805 | C2293 | Vf about 3.1 V at 5 mA | power LED |
| U1 | 1 | ESP32-S3-WROOM-1-N8 | SMD module | C2913198 | Espressif | microcontroller and radio |
| U2 | 1 | AP2112K-3.3TRG1 | SOT-23-5 | C51118 | Diodes Incorporated | 3.3 V regulator |
| U3 | 1 | USBLC6-2SC6 | SOT-23-6 | C7519 | STMicroelectronics | ESD protection |
| J1 | 1 | USB-C 16 pin | HRO TYPE-C-31-M-12 | C165948 | Korean Hroparts | USB connector |
| J3, J4 | 2 | 1×17 header | through-hole, 2.54 mm pitch | not fitted (DNP) | male strip, can be cut from a 1×40 | GPIO headers, hand-soldered |
| SW1, SW3 | 2 | push button | through-hole 6 × 6 mm, 4 pins | C111609 | 6 × 6 mm tactile switch | Reset and Boot, hand-soldered |

- **Capacitor voltage rating.** Ceramics lose capacitance under DC voltage [(3.6)](#sec-3-6): a higher rated voltage leaves more margin. C1 works at 5 V, the others at 3.3 V.
- **Resistor power.** An 0805 handles 0.125 W; the most loaded one is R3 with the button pressed, at 3.3² / 10 000 ≈ 1 mW.
- **DNP.** J3 and J4 have the DNP ("do not populate") attribute and are excluded from the BOM: they stay in the schematic and on the PCB, but do not appear in the assembly files.
- **LCSC part numbers.** JLCPCB uses them to choose the parts to assemble [(7.3)](#sec-7-3).

<a id="sec-4-2"></a>

### 4.2 Footprints

| References | KiCad footprint | Pads | Why this one |
| --- | --- | --- | --- |
| C1–C7 | `Capacitor_SMD:C_0805_2012Metric_Pad1.18x1.45mm_HandSolder` | 2 of 1.18 × 1.45 mm | the HandSolder version has longer pads, where the soldering iron tip can rest |
| R1–R7 | `Resistor_SMD:R_0805_2012Metric_Pad1.20x1.40mm_HandSolder` | 2 of 1.20 × 1.40 mm | as above |
| D1 | `LED_SMD:LED_0805_2012Metric_Pad1.15x1.40mm_HandSolder` | 2 of 1.15 × 1.40 mm; pad 1 = cathode | same size as the other 0805 parts |
| U1 | `RF_Module:ESP32-S3-WROOM-1` | 40 of 1.5 × 0.9 mm at 1.27 mm pitch, plus the 3.9 × 3.9 mm EPAD | follows the land pattern recommended by Espressif \[DS Fig. 11-1\] |
| U2 | `Package_TO_SOT_SMD:SOT-23-5` | 5 of 1.325 × 0.6 mm at 0.95 mm pitch | the K in AP2112**K** stands for the SOT-23-5 package \[AP\] |
| U3 | `Package_TO_SOT_SMD:SOT-23-6` | 6 of 1.325 × 0.6 mm at 0.95 mm pitch | the SC6 suffix stands for SOT-23-6 \[ST\] |
| J1 | `Connector_USB:USB_C_Receptacle_HRO_TYPE-C-31-M-12` | 16 SMD (signals 0.3 × 1.45 mm at 0.5 mm pitch), 4 plated slots for the shell, 2 non-plated holes for the pegs | footprint made for this connector |
| J3, J4 | `Connector_PinHeader_2.54mm:PinHeader_1x17_P2.54mm_Vertical` | 17 holes of 1.0 mm, 1.7 mm pad, square pin 1 | fits male or female strips |
| SW1, SW3 | `Button_Switch_THT:SW_PUSH_6mm` | 4 holes of 1.1 mm, 2.0 mm pad | 6 × 6 mm button; the pins are connected in pairs inside the button |

**Module footprint.**

- **Side pads** of 1.5 × 0.9 mm at 1.27 mm pitch: pins 1–14 on the left, 15–26 at the bottom, 27–40 on the right \[DS Fig. 11-1\]. Pin 1 is 7.49 mm below the top edge of the module.
- **EPAD (pin 41, GND)**: a 3.9 × 3.9 mm copper square with 12 vias and 9 solder paste openings of 0.9 × 0.9 mm in a 3 × 3 grid, with the vias in the gaps between the squares \[HDG §1.4.2\]. The paste covers about half of the EPAD: more would lift the module and the side pins would solder badly \[DS §9\].
- **EPAD via holes of 0.3 mm** (0.6 mm pad) instead of the library's 0.2 mm: 0.3 mm is the minimum hole in the board rules and JLCPCB's standard process, at no extra cost \[JLC\]. Change one pad in the footprint editor and use "Push Pad Properties to Other Pads".
- The EPAD vias are open on top, where they solder to the EPAD, and covered by solder mask on the bottom, so solder does not flow out of the bottom side.
- **Antenna area**: the footprint contains a keepout zone on F.Cu and B.Cu above the module, 48 mm wide and 21 mm high, where no copper, vias, tracks or components may be placed. On this board there is no PCB at all in that area [(5.3)](#sec-5-3).

<a id="sec-5"></a>

## 5. PCB

The PCB has 4 copper layers on 1.6 mm: signals on top, ground and +3.3 V on the two inner layers, a few crossings on the bottom. All rules are generous compared with JLCPCB's limits, so the board fits the standard process.

<a id="sec-5-1"></a>

### 5.1 Layers and copper planes

| Layer | Type | Thickness in the file | Use |
| --- | --- | --- | --- |
| F.Cu (top) | copper | 35 µm | components, almost all tracks, USB pair |
| dielectric 1 | FR4 prepreg | 0.1 mm |  |
| In1.Cu | copper | 35 µm | continuous GND plane, no tracks |
| dielectric 2 | FR4 core | 1.24 mm |  |
| In2.Cu | copper | 35 µm | +3.3 V plane, no tracks |
| dielectric 3 | FR4 prepreg | 0.1 mm |  |
| B.Cu (bottom) | copper | 35 µm | crossings only: VBUS, D−, CC, EN, IO0, LED and 8 GPIOs |

The thicknesses are KiCad's defaults and are only used by its calculators. Without impedance control the manufacturer uses its own stackup: for JLCPCB 1 oz (35 µm) outer copper, 0.5 oz inner copper, and a prepreg between L1 and L2 of 0.21 mm (7628) or 0.10 mm (3313) \[JLC\].

The role of each layer follows the guidelines: layer 1 for signals and components, layer 2 ground with no tracks, layer 3 power, layer 4 few tracks and no components \[HDG §1.4.1\].

- **Ground right under the top layer.** Every F.Cu track has its return current in the plane just below: the current loop is small, so the board emits and picks up less noise, and the USB pair has a stable reference.
- **+3.3 V plane.** It carries the supply everywhere with very low resistance, without wide tracks.
- **B.Cu.** Bottom tracks are referenced to the +3.3 V plane: this is fine for slow signals, because the return path reaches ground through the decoupling capacitors.
- **Connection to the planes.** A through via crosses all layers and KiCad connects it automatically to the zone of its net: a `+3.3V` via touches the In2 plane and a `GND` via the In1 plane, with no inner tracks.

The two planes are copper zones, one per layer:

| Setting | GND zone | +3.3 V zone | Why |
| --- | --- | --- | --- |
| Layer | In1.Cu | In2.Cu | one zone per layer |
| Clearance to other nets | 0.5 mm | 0.5 mm | wide gaps around holes and vias of other nets |
| Minimum width | 0.25 mm | 0.25 mm | no copper slivers that are too thin |
| Through-hole pads | thermal reliefs: gap 0.5 mm, spoke 0.5 mm | same | easier to solder, because heat does not escape into the plane |
| Vias | solid connection | same | KiCad default behaviour |
| Islands | always removed | same | no unconnected copper |
| Drawn outline | rectangle larger than the board | same | KiCad clips the fill 0.5 mm from the edge |

Each zone fills as one continuous piece. The fill (B key) must be redone after every copper change, before the DRC and before generating the Gerbers. There are no zones on F.Cu and B.Cu [(9)](#sec-9).

<a id="sec-5-2"></a>

### 5.2 Rules, tracks and vias

| Rule | Value | JLCPCB limit \[JLC\] | Why |
| --- | --- | --- | --- |
| Clearance between copper of different nets | 0.2 mm | 0.09 mm | wide margin, standard process |
| Minimum track width | 0.2 mm | 0.09 mm | enough for signals of a few mA |
| Predefined widths | 0.3 and 0.65 mm | — | important signals and supplies |
| Via | 0.6 mm diameter, 0.3 mm hole | minimum hole 0.15 mm, standard from 0.3 mm | no extra cost, 0.15 mm annular ring |
| Hole to hole, hole to copper | 0.25 mm | 0.2 mm between vias |  |
| Copper to edge | 0.5 mm | 0.2 mm | margin on the outline cut |

There is a single net class (Default: clearance 0.2 mm, track 0.2 mm, via 0.6/0.3 mm); the 0.3 and 0.65 mm widths are picked by hand from the list.

**Track widths.**

| Use | Width | Why | Allowed current (estimate) |
| --- | --- | --- | --- |
| GPIOs to the headers | 0.2 mm | a few mA, fit through narrow gaps | about 0.74 A |
| D+ and D−, VBUS, EN, reset, IO0, CC | 0.3 mm | sturdier; VBUS carries up to 0.5 A | about 1.0 A |
| +3.3 V and GND | 0.65 mm | main power tracks must be at least 25 mil = 0.635 mm wide \[HDG §1.4.2\] | about 1.75 A |

The allowed current is estimated with the IPC-2221 formula for outer layers, with 1 oz copper and a 10 °C temperature rise (A = track cross-section in mil², ΔT in °C):

$$
I = 0.048 \cdot \Delta T^{0.44} \cdot A^{0.725}
$$

For a 0.3 mm track: A = 11.8 mil × 1.38 mil = 16.3 mil², so I ≈ 1.0 A. Its resistance is about 1.6 mΩ per mm: over the 25 mm of VBUS that is 41 mΩ and a 25 mV drop at 0.6 A, negligible.

**Vias.**

- 0.6 mm diameter, 0.3 mm hole, through from F.Cu to B.Cu; 46 in total, plus the 12 in the EPAD.
- **Tented** on top and bottom by the solder mask: solder does not get in and no shorts form with components.
- **Never inside a pad**, because solder would flow into the hole: a short piece of track goes from the pad to the via (dog-bone). Filled vias in pads are a special JLCPCB process, standard only from 6 layers up \[JLC\].
- **Electrical values**: resistance about 1 mΩ and inductance about 1.3 nH, with h = 1.6 mm (thickness) and d = 0.3 mm (hole), both in inches in the formula:

$$
L \approx 5.08 \cdot h \cdot \left[\ln\frac{4h}{d} + 1\right]\ \text{nH} \approx 1.3\,\text{nH}
$$

The resistance does not matter at these currents; the inductance does, for decoupling: this is why the via to the plane comes before the module capacitors and not between the capacitors and the pin [(5.6)](#sec-5-6).

<a id="sec-5-3"></a>

### 5.3 Outline and antenna

The outline is a 43.68 × 48.82 mm rectangle built around three constraints: two headers 35.56 mm apart, the module centred between them and its antenna entirely beyond the top edge.

- **Rectangle** on Edge.Cuts from (130.94, 43.32) to (174.62, 92.14), 0.05 mm line, square corners.
- **Width 43.68 mm** = 35.56 mm between the headers + 4.06 mm on each side.
- **Height 48.82 mm**: from the antenna edge to just past the end of the headers and the USB connector.
- **35.56 mm = 14 × 2.54 mm**: the spacing stays on the 0.1" grid of breadboards and perfboards, and leaves room between headers and module for the passives and tracks. With 27.94 mm (11 × 2.54) the board would fit a single breadboard, but it would cover all its holes; this way two breadboards side by side are used, one header on each.

| Item | KiCad coordinates | From the top-left corner | Rule |
| --- | --- | --- | --- |
| J3 pin 1 | (135.00, 45.50) | (4.06, 2.18) | 4.06 mm from the left edge |
| J4 pin 1 | (170.56, 45.50) | (39.62, 2.18) | +35.56 mm from J3 |
| Centre of module U1 | (152.78, 50.00) | (21.84, 6.68) | halfway between J3 and J4 |
| Antenna edge | Y = 43.25 | 0.07 mm above the board edge | antenna fully outside |
| Connector J1 | (152.78, 89.61) | (21.84, 46.29) | board centre line; sticks out 1.12 mm past the bottom edge |

To centre an item, compute the midpoint of the two references, for example (135.00 + 170.56) / 2 = 152.78, and enter it with Move Exactly (Shift+M). J4 is placed with Position Relative To (Shift+P), +35.56 mm in X from J3 pin 1.

**Antenna.** The antenna takes the top 6 mm of the module, from Y = 37.25 to Y = 43.25 \[DS Fig. 11-1\]. The board edge is at Y = 43.32: the whole antenna sticks out, and there is no PCB or copper under or beside it.

The guidelines ask for the antenna to be outside the board and for the point where the signal enters the antenna (feed point) to be near the edge \[HDG §1.4.7, Fig. 24\]. On this module the feed point is on the right: the "highly recommended" positions are 3 and 4, that is the module in the top-right corner or on the right edge.

**Note (deliberate trade-off):** here the module is in position 2, in the middle of the top edge, which Fig. 24 does not recommend. The antenna is outside, but the ground plane continues for 12.8 mm to the right and left of the module. The central position keeps the module between two symmetric headers, with straight tracks to both sides; the possible cost is a radio range a little below the maximum. In testing the Wi-Fi link held down to −93 dBm, one floor above the router [(6.3)](#sec-6-3).

If the board goes into an enclosure, the antenna needs at least 15 mm of free space in every direction: no metal, batteries, screws or ground planes \[HDG §1.4.7\].

<a id="sec-5-4"></a>

### 5.4 Component placement

Placement follows five rules:

1. **Antenna at the top and clear, USB at the bottom.** USB and communication lines should be as far as possible from the antenna \[HDG §1.4.4\]: J1 is on the opposite side.
2. **All components on top.** The bottom layer should have no components \[HDG §1.4.1\], and the board is assembled from one side only.
3. **Capacitors close to their pins**, the smallest one closest \[HDG §1.4.2\].
4. **ESD protection close to the connector** \[ST\], **series resistors close to the chip** \[HDG §1.3.13\].
5. **Rotations** chosen so that the pins face where the tracks go; courtyards do not overlap, checked by the DRC.

For SMD components the position is the centre, for headers and buttons it is pin 1.

| Ref. | KiCad (X, Y), rotation | Relative (X, Y) | Why there |
| --- | --- | --- | --- |
| U1 | (152.78, 50.00), 0° | (21.84, 6.68) | centred between the headers, antenna beyond the edge |
| J3 | (135.00, 45.50), 0° | (4.06, 2.18) | GND, 3.3 V and EN at the same height as module pins 1–3 |
| J4 | (170.56, 45.50), 0° | (39.62, 2.18) | 35.56 mm from J3 |
| J1 | (152.78, 89.61), 0° | (21.84, 46.29) | bottom edge, centred, opposite the antenna |
| U3 | (152.64, 81.09), 0° | (21.70, 37.77) | right behind J1: 4 mm of track from the D± pins |
| R1 | (149.62, 76.24), 90° | (18.68, 32.92) | towards CC1 (pin A5) |
| R2 | (155.44, 77.04), 90° | (24.50, 33.72) | towards CC2 (pin B5) |
| U2 | (153.25, 68.94), 90° | (22.31, 25.62) | between USB and module; VIN, GND and EN at the bottom towards VBUS, VOUT at the top left towards C2 |
| C1 | (156.80, 71.08), −90° | (25.86, 27.76) | next to VIN and EN of U2 |
| C2 | (149.48, 69.84), −90° | (18.54, 26.52) | first capacitor after the output: provides stability |
| C3 | (146.12, 69.84), −90° | (15.18, 26.52) | after C2 |
| C4 | (138.30, 45.66), 90° | (7.36, 2.34) | between the +3.3 V plane via and C5 |
| C5 | (141.10, 45.66), 90° | (10.16, 2.34) | closest to pin 2 (3V3) |
| R3 | (139.82, 48.68), 0° | (8.88, 5.36) | close to pin 3 (EN) |
| C6 | (139.82, 50.86), 180° | (8.88, 7.54) | close to pin 3, keeps EN stable |
| R5 | (141.66, 60.60), 90° | (10.72, 17.28) | close to pin 13 (IO19, D−) |
| R6 | (142.40, 64.64), 0° | (11.46, 21.32) | close to pin 14 (IO20, D+) |
| R4 | (140.18, 74.38), 180° | (9.24, 31.06) | above SW1, as in Espressif's schematic |
| C7 | (144.48, 74.38), 180° | (13.54, 31.06) | above SW1 |
| SW1 | (140.00, 84.00), 90° | (9.06, 40.68) | bottom left of J1: can be pressed with the cable plugged in |
| SW3 | (160.95, 84.00), 90° | (30.01, 40.68) | symmetric to SW1, right of J1 |
| R7 | (142.27, 88.05), 0° | (11.33, 44.73) | below Reset, symmetric to D1 |
| D1 | (163.20, 88.05), 180° | (32.26, 44.73) | below Boot: visible and not covered by the plug |

| Connection | Track length |
| --- | --- |
| C5 → module pin 2 (3V3) | 3.2 mm |
| C4 → module pin 2 | 6.0 mm |
| C6 → module pin 3 (EN) | 6.1 mm |
| R5 → module pin 13 | 2.0 mm |
| R6 → module pin 14 | 3.7 mm |
| J1 A6 → U3 pin 3 (D+) | 4.0 mm |
| U2 VOUT → C2 | 4.7 mm, no via |

![Component placement with the main dimensions](images/placement.png)

<a id="sec-5-5"></a>

### 5.5 USB pair

The USB lines go from J1 to U3, run up on the left of U2, pass through R5 and R6 and reach module pins 13 and 14, always on F.Cu above the ground plane.

- **Geometry**: 0.3 mm tracks with 0.2 mm spacing (0.5 mm centre to centre), routed as a pair with the differential router (6 key) where they run in parallel.
- **Interleaved pins.** On the connector the order is B7 (D−), A6 (D+), A7 (D−), B6 (D+): to join the two D+ and the two D− pins, one line has to cross the other.
- **Solution.** D+ stays on F.Cu: A6 goes to U3 pin 3, B6 to pin 4, and pins 3 and 4 are joined by a track under U3. D− drops to B.Cu with a via next to each pad, at (151.28, 83.58) and (152.92, 83.19), joins underneath and comes back up with a third via at (149.94, 80.18), near U3 pin 1.
- **Nothing under the J1 shell**: tracks and vias under the connector's metal risk a short if the solder mask gets scratched; D− passes behind the pads.

| Plug orientation | D+ | D− | Difference |
| --- | --- | --- | --- |
| pins A6/A7 | 35.1 mm | 37.7 mm | 2.6 mm |
| pins B6/B7 | 37.1 mm | 36.3 mm | 0.8 mm |

Lengths from the connector to the module, including the series resistors. A 2.6 mm difference is about 16 ps of delay, against an 83 ns bit at 12 Mbit/s: irrelevant.

| Guideline rule \[HDG §1.4.8\] | On the board |
| --- | --- |
| parallel tracks of similar length | met |
| few vias | met: none on D+, three on D−, unavoidable for the crossing |
| continuous reference plane under the pair | met: In1 ground plane |
| 90 Ω ±10 % impedance | not controlled, acceptable for Full-Speed (below) |
| a pair of ground vias at every layer change | not present [(9)](#sec-9) |
| ground copper around the tracks | not present on F.Cu [(9)](#sec-9) |

**Impedance.** Without impedance control the real value depends on the manufacturer's prepreg: with the approximate formulas (IPC-2141, Hammerstad) the 0.3/0.2 mm pair is about 55–70 Ω on a 0.10 mm prepreg and about 90 Ω on a 0.21 mm one. This is not a problem, because a track only behaves as a transmission line if it is longer than about 1/6 of the distance the edge travels during its rise. USB Full-Speed has 4–20 ns edges and in FR4 the signal takes about 6 ps per mm (tr = rise time, tpd = delay per mm):

$$
L_{crit} \approx \frac{t_r}{6 \cdot t_{pd}} = \frac{4\,\text{ns}}{6 \cdot 6\,\text{ps/mm}} \approx 110\,\text{mm}
$$

The USB lines are 35–38 mm long, much less: reflections are negligible. USB High-Speed (480 Mbit/s) would instead need controlled impedance.

<a id="sec-5-6"></a>

### 5.6 Power (VBUS and +3.3 V)

**VBUS.** It starts from the connector's two pairs of pads, touches U3 pin 5 and reaches EN (pin 3) and VIN (pin 1) of U2 and C1, with a 0.3 mm track.

- The left branch crosses the USB pair on B.Cu, between two vias at (147.88, 82.20) and (153.80, 78.70), then runs up on F.Cu to U2.
- **EN–VIN.** In the SOT-23-5, pin 3 (EN) and pin 1 (VIN) are on the same row, with pin 2 (GND) in between: the track joining them runs under the regulator body, about 0.26 mm from the pads of pins 4 and 5. There is nothing to solder under the body and the track stays covered by solder mask.
- U3's VBUS pin is a few millimetres from the connector, so an overvoltage meets the diode immediately \[ST\].
- Voltage drop: about 25 mV at 0.6 A over the 25 mm of track [(5.2)](#sec-5-2).

**+3.3 V.** It starts at U2 pin 5, goes down into the In2 plane through a via and comes back up through another via near the module, where it passes C4 and C5 before pin 2. A third via takes 3.3 V from the plane to R7 and the LED.

- **Regulator side**: VOUT → 0.65 mm track → C2 (10 µF) → via at (147.84, 68.82) → C3 (100 nF).
- **Module side**: via at (136.96, 48.04) from the plane → C4 (22 µF) → C5 (100 nF) → pin 2. J3 pin 2 and R3 also start from the same via.

![The via to the plane comes before the module capacitors](images/supply-3v3.png)

**Why the via comes before the module capacitors.** The module's fast currents must come from the capacitors along the shortest path. If the via, with about 1 nH [(5.2)](#sec-5-2), were between the capacitors and the pin, its inductance would be in series with them. With a 0.26 A step in 10 ns (example value):

$$
\Delta V = L \cdot \frac{\Delta I}{\Delta t} = 1\,\text{nH} \cdot \frac{0.26\,\text{A}}{10\,\text{ns}} = 26\,\text{mV}
$$

Placed before them, the via only carries the slow current that recharges the capacitors from the plane. The order differs at the two ends: near the regulator the first capacitor is the 10 µF, because its job is stability and it must be close to VOUT; near the module the first is the 100 nF, because it must absorb the fastest currents [(3.6)](#sec-3-6).

**How many vias.** There is one via at each end; on the module side the plated hole of J3 pin 2 is added, connected to the In2 plane with 4 spokes. Electrically this is enough, because a via has about 1 mΩ, that is 0.6 mV at 0.6 A; the guidelines, however, ask for at least two vias when a main power track changes layer \[HDG §1.4.2\] [(9)](#sec-9).

<a id="sec-5-7"></a>

### 5.7 Ground

Every ground pad has its own via to the In1 plane close by, connected with a short track and never inside the pad, or is a through hole that touches the plane directly.

| Ground pad | Via to In1 |
| --- | --- |
| Module pin 1, with C4 and C5 | (142.68, 44.76) |
| Module pin 40 | (163.50, 44.74) |
| Module EPAD | 12 vias inside the footprint |
| U2 pin 2 (through the C2 ground), C2, C3 | (147.70, 70.98) |
| C1 and R2 | (156.82, 74.12), shared |
| R1 | (149.62, 73.82) |
| U3 pin 2 | (150.06, 81.10) |
| C6 | (142.52, 49.80) |
| C7 | (143.44, 73.16) |
| SW3 pin 1 | (159.06, 75.62), in addition to the through hole |
| SW1 pin 1, J3 pin 1 | through holes connected to the plane with spokes |
| J1 ground | short tracks to the 4 plated shell slots, connected to the plane |

- The guidelines prefer ground pads fully connected to a copper area \[HDG §1.4.2\]; without ground copper on F.Cu, short 0.65 mm tracks are used.
- A 0.65 mm track on F.Cu joins pin 40 to the EPAD running under the module, and a B.Cu segment joins two ground vias that the plane already connects, from (143.44, 73.16) to (147.70, 70.98): they are redundant and harmless.
- The tracks joining the J1 shell tabs run under the connector: this is fine here, because they are ground too.

<a id="sec-5-8"></a>

### 5.8 Control, GPIO and LED

Almost everything is routed on F.Cu above the ground plane; B.Cu is only used for crossings. All tracks in this section are 0.3 mm, except the 0.2 mm GPIOs.

- **EN and Reset.** From module pin 3 to R3, C6 and J3 pin 3 on F.Cu, then on B.Cu along the left side to R4, C7 and SW1: via (137.96, 52.47) → B.Cu along X = 137.96 → via (139.18, 72.34) → R4 → C7/SW1 node. That is 30.4 mm from pin 3 to R4 and 12.3 mm from R4 to SW1: the track is long because the button is at the bottom, where it is easy to press [(3.7)](#sec-3-7).
- **IO0 and Boot.** From pin 27 it drops to B.Cu with the via at (163.70, 63.16), runs along X = 164.52 and comes back up with the via at (164.52, 75.40) to SW3: 17.8 mm.
- **CC1 and CC2.** The CC pins sit between the connector's data pins, so they leave on B.Cu to avoid crossing D+ and D−: CC1 with vias (150.30, 83.54) and (149.94, 79.35) to R1, CC2 with vias (155.18, 82.82) and (155.76, 79.92) to R2.
- **GPIOs.** They fan out to the headers on F.Cu, with 0.2 mm tracks and 45° bends. Eight nets cross other tracks with two vias and a B.Cu segment: IO3, IO46, IO9, IO10, IO11 and IO12 from the bottom row of the module, IO4 and IO8 under the R3–C6 area and the USB lines. No track passes between two module pads: between 0.9 mm pads at 1.27 mm pitch only 0.37 mm is left, too little for a 0.2 mm track with 0.2 mm clearance on each side.
- **LED.** R7 is below Reset and D1 below Boot, for symmetry: R7 pin 1 → +3.3 V via at (139.38, 88.06); R7 pin 2 → via (145.42, 88.00) → B.Cu at Y = 88.80 under J1 → via (160.43, 88.05) → D1 anode; cathode → GND via at (165.90, 88.04). Under J1 the track stays at least 0.91 mm from the shell slots.
- **B.Cu** therefore contains only crossings: a VBUS segment, D− under the connector, CC1, CC2, EN, the reset node, IO0, the 8 GPIOs, the LED track and the redundant ground segment. No B.Cu track runs under the module.

The figure shows all tracks: solid line for F.Cu, dotted for B.Cu, colours by net type.

![Tracks on F.Cu and B.Cu coloured by net type](images/tracks.png)

<a id="sec-6"></a>

## 6. Verification and testing

The board is verified in three steps: automatic checks on the KiCad files, a test of the assembled board and a load test of the regulator. The test sketches are in the project folder.

<a id="sec-6-1"></a>

### 6.1 File checks (ERC and DRC)

- **ERC (schematic)**: checks unconnected pins, undriven supplies, conflicting outputs and suspicious labels. Result: 0 errors and 0 warnings.
- **DRC (PCB)**: run from Inspect → Design Rules Checker, with "Refill all zones before performing DRC" and "Test for parity between PCB and schematic" enabled. It must give 0 errors and 0 unconnected items; the schematic parity check guarantees that the PCB has the same components, values, footprints and nets.

In addition to the DRC, the PCB file and the production Gerbers were checked with a script:

| Check | Result |
| --- | --- |
| Nets split into several pieces | 0 of 44 |
| Minimum clearance between copper of different nets | 0.20 mm (rule 0.2 mm) |
| Vias inside pads | none |
| Copper to edge | planes at 0.50 mm, pads at least 0.68 mm |
| Holes | all at least 0.3 mm |
| Connector slots | 0.6 × 1.2 mm and 0.6 × 1.7 mm: width ≥ 0.35 mm and length ≥ 2 × width, as JLCPCB requires \[JLC\] |
| Zones | filled, one single piece per layer |
| Plated holes (100) | each connected to the plane of its net, if it has one, and isolated from the other plane |
| Antenna | entirely outside the board |
| Outline in the Gerbers | 43.68 × 48.82 mm |

<a id="sec-6-2"></a>

### 6.2 Assembled board test

The sketch `BoardTest_ESP32S3_PaloIndustries.ino` (folder `BoardTest_ESP32S3_PaloIndustries`) tests every part of the board and prints a PASS or FAIL result for each test in the Serial Monitor. Nothing must be connected to the headers during the test. Reset, GPIOs and LED are checked by eye, outside the count. Result: **11 of 11 tests passed**.

| Test | How | Result |
| --- | --- | --- |
| Native USB | the board talks to the Serial Monitor | works, port `/dev/cu.usbmodem…` |
| Chip | reads model, revision, cores and frequency | ESP32-S3 (QFN56), revision v0.2, 2 cores at 240 MHz |
| Flash | reads the physical flash size | 8 MB |
| PSRAM | reads the PSRAM | absent, as expected for the N8 |
| Chip temperature | internal sensor | 30–34 °C at rest |
| Shorts to 3V3 or EN | all header pins with pull-down: none may read 1 | none |
| Shorts to GND | all pins with pull-up: none may read 0 | none |
| Bridges between adjacent pins | drives one pin high at a time and reads its neighbour | none |
| Wi-Fi | network scan | 4 to 11 networks, the closest between −55 and −65 dBm |
| Bluetooth LE | 4 s scan | 14 to 21 devices |
| Boot button | must be pressed within 10 s | read |
| Reset button | must be pressed at the end of the test | the board restarts from the beginning |
| GPIOs | command `p`: each pin stays high for 1 s, with an LED and 330 Ω to GND | all 31 light the LED |
| LED D1 | by eye | lights up with USB |

When first connected, the USB port appears and disappears about every 1.5 s: this is not a fault. The module ships with empty flash and the chip keeps restarting until it finds a program; the first upload is done with Boot and Reset [(8.3)](#sec-8-3).

<details>
<summary>Board test output in the Serial Monitor (recorded with an earlier version of the sketch that printed its messages in Italian; translated here to match the current sketch)</summary>

```text
==============================================
 ESP32-S3 board test - Palo Industries
==============================================
[PASS] USB: if you can read this, USB works
[PASS] Chip: ESP32-S3 rev 2, 2 cores, 240 MHz
[PASS] Flash: 8 MB (expected 8 MB)
[PASS] PSRAM: 0 bytes (the N8 has none)
[PASS] Chip temperature: 33.6 C
       Free heap: 180 kB
[PASS] Shorts to 3V3/EN: none
[PASS] Shorts to GND: none
[PASS] Bridges between adjacent pins: none
       MAC: DC:B4:D9:XX:XX:XX
       Scanning for Wi-Fi networks...
[PASS] Wi-Fi: 7 networks found
         Vodafone-E12XXXXXX  -65 dBm
         SUN2000-1022XXXXXXXX  -74 dBm
         SUN2000-HV22XXXXXXXX  -77 dBm
         midea_c3_XXXX  -86 dBm
         Vodafone-A67XXXXXX  -91 dBm
       Scanning for Bluetooth devices (4 s)...
[PASS] Bluetooth: 14 devices found (0 is possible if nothing nearby is on)
       >>> Press the BOOT button within 10 seconds <<<
[PASS] Boot button (IO0): read
----------------------------------------------
 Result: 11 PASS, 0 FAIL
----------------------------------------------
 Commands: r = repeat, p = test pins one at a time
 Press RESET: the board must restart from the beginning.
```

</details>

<a id="sec-6-3"></a>

### 6.3 Regulator load test

The sketch `LoadTest_ESP32S3_PaloIndustries.ino` (folder `LoadTest_ESP32S3_PaloIndustries`) makes the Wi-Fi radio transmit non-stop at maximum power, which is the worst case for regulator U2, and every 5 s prints the chip temperature, signal strength, transmit rate and free memory. At start-up it prints the reason for the last reset and counts abnormal resets (brownout, hang, program error), also across power cycles. Before uploading it, the network name and password must be written into the sketch.

In 15 minutes of continuous transmission the board never restarted: U2 handles the load, does not go into thermal protection and the 3.3 V does not drop below the brownout detector threshold.

| Condition | Value |
| --- | --- |
| Load | Wi-Fi connected to the router, transmit power 19.5 dBm (the maximum), radio power saving disabled, 1400-byte UDP packets to the router with a 1 ms pause between them |
| Duration | 15 minutes, one line of readings every 5 s |
| Settings | esp32 core 4.0.0, ESP32S3 Dev Module board with the [settings in 8.2](#sec-8-2) |
| Power | USB port of a MacBook Air (about 5 V), a single cable |
| Environment | room at about 24 °C |
| Position | far from the router, one floor above: weak signal, which is the worst case for U2's heat |
| Starting state | board already powered for about 3 minutes: this is why the chip starts at 43.6 °C and not at room temperature |
| Check on U2 | by touch, several times during the 15 minutes |

| Quantity | Result |
| --- | --- |
| Restarts | none: time and packet counter rise without interruption from 0:05 to 15:00 (442 826 packets); at start-up 0 brownouts and 0 abnormal resets |
| Chip temperature | maximum 50.6 °C, about 27 °C above ambient; between 43.6 and 50.6 °C for the whole test, with no steady rise |
| Regulator U2 | pressing a finger on it firmly, hot enough that you would rather not keep it there; the same at every check (surface about 50–60 °C, estimated by touch) |
| Wi-Fi signal (RSSI) | from −66 to −93 dBm |
| Transmit rate | about 680 kB/s; dips down to 499 kB/s when the signal falls towards −85/−90 dBm |
| Free memory | about 247 kB; short dips down to 191 kB, with no decrease over time |

**Why a weak signal is the worst case.** The power stays fixed at 19.5 dBm, but with a weak signal the board transmits more slowly and repeats lost packets: each packet keeps the radio on for longer, and the radio being on is what draws current and heats the regulator. The 1 ms pause leaves the radio off for part of the time, but the load is still much heavier than normal use with Bluetooth or light Wi-Fi traffic.

How to read the values in the output:

- **Chip temperature.** The internal sensor counts in 1 °C steps (this is why all values end in .6) and is off by a few degrees: it shows whether the temperature is rising or has settled. For the first 10 minutes it stays almost always between 43.6 and 48.6 °C; the 50.6 °C at 1:30 is a single reading, during a signal dip to −92 dBm, immediately followed by 46.6 °C. The highest readings (49.6–50.6 °C) come between 11:20 and 14:35, partly with a good signal (about −67 dBm, until 12:50) and partly with a weaker one (−73 to −90 dBm, from 13:00); at 14:40 it is back at 46.6 °C.
- **Rate.** It only drops when the signal goes towards −85/−93 dBm (1:30–1:35, 3:05, 8:15–8:30, 14:35): at those levels more retransmissions are needed and the link speed drops.
- **Free memory.** The dips to 191–193 kB come at the same moments of weak signal, because packets waiting to be retransmitted stay in memory; right afterwards it returns to 247 kB, so there is no memory leak.
- **Signal.** With the board in the same place, RSSI changes usually come from people and objects moving between the board and the router and from other networks.

<details>
<summary>Full load test output in the Serial Monitor (recorded with an earlier version of the sketch that printed its messages in Italian; translated here to match the current sketch)</summary>

```text
==============================================
 ESP32-S3 load test - Palo Industries
==============================================
Last reset reason: USB reset (upload)
Boots counted: 8  |  brownouts: 0  |  abnormal resets in total: 0
(Type 'z' in the monitor to clear the counters.)
Connecting to Vodafone-E12XXXXXX.....................
Connected. IP: 192.168.X.XX  router: 192.168.X.X
Continuous transmission for 15 minutes. Check U2 (the regulator) now and then by touch or with a thermometer.
  0:05  chip 43.6 C (max 43.6)  RSSI -70 dBm  679 kB/s  packets 2484  heap 249 kB
  0:10  chip 44.6 C (max 44.6)  RSSI -71 dBm  679 kB/s  packets 4968  heap 247 kB
  0:15  chip 44.6 C (max 44.6)  RSSI -70 dBm  678 kB/s  packets 7447  heap 247 kB
  0:20  chip 45.6 C (max 45.6)  RSSI -88 dBm  679 kB/s  packets 9931  heap 247 kB
  0:25  chip 45.6 C (max 45.6)  RSSI -73 dBm  679 kB/s  packets 12414  heap 247 kB
  0:30  chip 46.6 C (max 46.6)  RSSI -73 dBm  678 kB/s  packets 14894  heap 247 kB
  0:35  chip 46.6 C (max 46.6)  RSSI -93 dBm  669 kB/s  packets 17340  heap 245 kB
  0:40  chip 45.6 C (max 46.6)  RSSI -68 dBm  678 kB/s  packets 19820  heap 247 kB
  0:45  chip 45.6 C (max 46.6)  RSSI -71 dBm  677 kB/s  packets 22297  heap 247 kB
  0:50  chip 45.6 C (max 46.6)  RSSI -69 dBm  673 kB/s  packets 24760  heap 247 kB
  0:55  chip 45.6 C (max 46.6)  RSSI -71 dBm  672 kB/s  packets 27216  heap 247 kB
  1:00  chip 46.6 C (max 46.6)  RSSI -71 dBm  674 kB/s  packets 29682  heap 247 kB
  1:05  chip 46.6 C (max 46.6)  RSSI -74 dBm  675 kB/s  packets 32150  heap 247 kB
  1:10  chip 46.6 C (max 46.6)  RSSI -72 dBm  674 kB/s  packets 34616  heap 247 kB
  1:15  chip 46.6 C (max 46.6)  RSSI -72 dBm  674 kB/s  packets 37082  heap 247 kB
  1:20  chip 46.6 C (max 46.6)  RSSI -72 dBm  673 kB/s  packets 39544  heap 247 kB
  1:25  chip 47.6 C (max 47.6)  RSSI -70 dBm  657 kB/s  packets 41945  heap 247 kB
  1:30  chip 50.6 C (max 50.6)  RSSI -92 dBm  634 kB/s  packets 44265  heap 191 kB
  1:35  chip 46.6 C (max 50.6)  RSSI -85 dBm  602 kB/s  packets 46467  heap 247 kB
  1:40  chip 45.6 C (max 50.6)  RSSI -85 dBm  674 kB/s  packets 48933  heap 247 kB
  1:45  chip 45.6 C (max 50.6)  RSSI -72 dBm  675 kB/s  packets 51400  heap 247 kB
  1:50  chip 46.6 C (max 50.6)  RSSI -73 dBm  675 kB/s  packets 53867  heap 247 kB
  1:55  chip 46.6 C (max 50.6)  RSSI -72 dBm  677 kB/s  packets 56342  heap 247 kB
  2:00  chip 46.6 C (max 50.6)  RSSI -72 dBm  678 kB/s  packets 58820  heap 247 kB
  2:05  chip 46.6 C (max 50.6)  RSSI -71 dBm  677 kB/s  packets 61297  heap 247 kB
  2:10  chip 46.6 C (max 50.6)  RSSI -82 dBm  676 kB/s  packets 63770  heap 247 kB
  2:15  chip 46.6 C (max 50.6)  RSSI -81 dBm  675 kB/s  packets 66239  heap 247 kB
  2:20  chip 45.6 C (max 50.6)  RSSI -72 dBm  676 kB/s  packets 68712  heap 247 kB
  2:25  chip 46.6 C (max 50.6)  RSSI -84 dBm  671 kB/s  packets 71167  heap 247 kB
  2:30  chip 46.6 C (max 50.6)  RSSI -80 dBm  636 kB/s  packets 73494  heap 247 kB
  2:35  chip 44.6 C (max 50.6)  RSSI -74 dBm  676 kB/s  packets 75967  heap 247 kB
  2:40  chip 44.6 C (max 50.6)  RSSI -75 dBm  677 kB/s  packets 78444  heap 247 kB
  2:45  chip 44.6 C (max 50.6)  RSSI -68 dBm  676 kB/s  packets 80918  heap 246 kB
  2:50  chip 44.6 C (max 50.6)  RSSI -71 dBm  678 kB/s  packets 83397  heap 246 kB
  2:55  chip 44.6 C (max 50.6)  RSSI -70 dBm  678 kB/s  packets 85877  heap 247 kB
  3:00  chip 45.6 C (max 50.6)  RSSI -75 dBm  676 kB/s  packets 88351  heap 247 kB
  3:05  chip 45.6 C (max 50.6)  RSSI -85 dBm  589 kB/s  packets 90506  heap 247 kB
  3:10  chip 44.6 C (max 50.6)  RSSI -68 dBm  681 kB/s  packets 92998  heap 247 kB
  3:15  chip 44.6 C (max 50.6)  RSSI -82 dBm  682 kB/s  packets 95492  heap 247 kB
  3:20  chip 44.6 C (max 50.6)  RSSI -66 dBm  679 kB/s  packets 97974  heap 247 kB
  3:25  chip 44.6 C (max 50.6)  RSSI -72 dBm  680 kB/s  packets 100461  heap 247 kB
  3:30  chip 44.6 C (max 50.6)  RSSI -67 dBm  680 kB/s  packets 102948  heap 247 kB
  3:35  chip 46.6 C (max 50.6)  RSSI -72 dBm  681 kB/s  packets 105439  heap 247 kB
  3:40  chip 45.6 C (max 50.6)  RSSI -70 dBm  681 kB/s  packets 107928  heap 247 kB
  3:45  chip 45.6 C (max 50.6)  RSSI -70 dBm  680 kB/s  packets 110415  heap 247 kB
  3:50  chip 45.6 C (max 50.6)  RSSI -70 dBm  679 kB/s  packets 112900  heap 247 kB
  3:55  chip 45.6 C (max 50.6)  RSSI -69 dBm  680 kB/s  packets 115386  heap 247 kB
  4:00  chip 45.6 C (max 50.6)  RSSI -71 dBm  680 kB/s  packets 117872  heap 247 kB
  4:05  chip 45.6 C (max 50.6)  RSSI -72 dBm  679 kB/s  packets 120356  heap 247 kB
  4:10  chip 46.6 C (max 50.6)  RSSI -70 dBm  680 kB/s  packets 122842  heap 247 kB
  4:15  chip 46.6 C (max 50.6)  RSSI -70 dBm  681 kB/s  packets 125333  heap 247 kB
  4:20  chip 46.6 C (max 50.6)  RSSI -72 dBm  681 kB/s  packets 127822  heap 247 kB
  4:25  chip 46.6 C (max 50.6)  RSSI -71 dBm  681 kB/s  packets 130313  heap 246 kB
  4:30  chip 46.6 C (max 50.6)  RSSI -72 dBm  680 kB/s  packets 132801  heap 247 kB
  4:35  chip 46.6 C (max 50.6)  RSSI -71 dBm  680 kB/s  packets 135287  heap 247 kB
  4:40  chip 46.6 C (max 50.6)  RSSI -70 dBm  678 kB/s  packets 137765  heap 247 kB
  4:45  chip 47.6 C (max 50.6)  RSSI -71 dBm  677 kB/s  packets 140240  heap 244 kB
  4:50  chip 48.6 C (max 50.6)  RSSI -70 dBm  678 kB/s  packets 142721  heap 246 kB
  4:55  chip 48.6 C (max 50.6)  RSSI -70 dBm  679 kB/s  packets 145204  heap 247 kB
  5:00  chip 47.6 C (max 50.6)  RSSI -71 dBm  679 kB/s  packets 147687  heap 247 kB
  5:05  chip 47.6 C (max 50.6)  RSSI -71 dBm  680 kB/s  packets 150174  heap 247 kB
  5:10  chip 47.6 C (max 50.6)  RSSI -70 dBm  677 kB/s  packets 152651  heap 247 kB
  5:15  chip 47.6 C (max 50.6)  RSSI -70 dBm  675 kB/s  packets 155120  heap 244 kB
  5:20  chip 47.6 C (max 50.6)  RSSI -69 dBm  676 kB/s  packets 157593  heap 247 kB
  5:25  chip 47.6 C (max 50.6)  RSSI -78 dBm  675 kB/s  packets 160060  heap 246 kB
  5:30  chip 47.6 C (max 50.6)  RSSI -82 dBm  676 kB/s  packets 162534  heap 247 kB
  5:35  chip 47.6 C (max 50.6)  RSSI -70 dBm  676 kB/s  packets 165007  heap 247 kB
  5:40  chip 46.6 C (max 50.6)  RSSI -79 dBm  674 kB/s  packets 167473  heap 247 kB
  5:45  chip 46.6 C (max 50.6)  RSSI -80 dBm  676 kB/s  packets 169944  heap 247 kB
  5:50  chip 46.6 C (max 50.6)  RSSI -68 dBm  675 kB/s  packets 172412  heap 247 kB
  5:55  chip 45.6 C (max 50.6)  RSSI -69 dBm  675 kB/s  packets 174880  heap 247 kB
  6:00  chip 45.6 C (max 50.6)  RSSI -68 dBm  676 kB/s  packets 177353  heap 247 kB
  6:05  chip 45.6 C (max 50.6)  RSSI -68 dBm  677 kB/s  packets 179828  heap 247 kB
  6:10  chip 44.6 C (max 50.6)  RSSI -71 dBm  677 kB/s  packets 182305  heap 247 kB
  6:15  chip 44.6 C (max 50.6)  RSSI -69 dBm  678 kB/s  packets 184784  heap 247 kB
  6:20  chip 44.6 C (max 50.6)  RSSI -68 dBm  677 kB/s  packets 187261  heap 247 kB
  6:25  chip 44.6 C (max 50.6)  RSSI -68 dBm  677 kB/s  packets 189736  heap 247 kB
  6:30  chip 45.6 C (max 50.6)  RSSI -68 dBm  675 kB/s  packets 192206  heap 246 kB
  6:35  chip 45.6 C (max 50.6)  RSSI -69 dBm  675 kB/s  packets 194674  heap 247 kB
  6:40  chip 45.6 C (max 50.6)  RSSI -69 dBm  677 kB/s  packets 197150  heap 247 kB
  6:45  chip 45.6 C (max 50.6)  RSSI -69 dBm  678 kB/s  packets 199629  heap 247 kB
  6:50  chip 45.6 C (max 50.6)  RSSI -68 dBm  673 kB/s  packets 202090  heap 247 kB
  6:55  chip 46.6 C (max 50.6)  RSSI -68 dBm  678 kB/s  packets 204569  heap 247 kB
  7:00  chip 46.6 C (max 50.6)  RSSI -68 dBm  677 kB/s  packets 207045  heap 247 kB
  7:05  chip 46.6 C (max 50.6)  RSSI -68 dBm  677 kB/s  packets 209522  heap 247 kB
  7:10  chip 46.6 C (max 50.6)  RSSI -68 dBm  679 kB/s  packets 212004  heap 247 kB
  7:15  chip 46.6 C (max 50.6)  RSSI -69 dBm  679 kB/s  packets 214488  heap 247 kB
  7:20  chip 46.6 C (max 50.6)  RSSI -69 dBm  679 kB/s  packets 216973  heap 247 kB
  7:25  chip 46.6 C (max 50.6)  RSSI -68 dBm  680 kB/s  packets 219460  heap 247 kB
  7:30  chip 46.6 C (max 50.6)  RSSI -68 dBm  681 kB/s  packets 221952  heap 247 kB
  7:35  chip 46.6 C (max 50.6)  RSSI -68 dBm  682 kB/s  packets 224445  heap 247 kB
  7:40  chip 46.6 C (max 50.6)  RSSI -69 dBm  681 kB/s  packets 226937  heap 246 kB
  7:45  chip 46.6 C (max 50.6)  RSSI -68 dBm  682 kB/s  packets 229430  heap 247 kB
  7:50  chip 46.6 C (max 50.6)  RSSI -73 dBm  682 kB/s  packets 231923  heap 247 kB
  7:55  chip 46.6 C (max 50.6)  RSSI -69 dBm  681 kB/s  packets 234414  heap 247 kB
  8:00  chip 46.6 C (max 50.6)  RSSI -79 dBm  681 kB/s  packets 236905  heap 244 kB
  8:05  chip 46.6 C (max 50.6)  RSSI -75 dBm  682 kB/s  packets 239398  heap 247 kB
  8:10  chip 47.6 C (max 50.6)  RSSI -86 dBm  673 kB/s  packets 241861  heap 247 kB
  8:15  chip 46.6 C (max 50.6)  RSSI -88 dBm  518 kB/s  packets 243756  heap 193 kB
  8:20  chip 46.6 C (max 50.6)  RSSI -89 dBm  499 kB/s  packets 245582  heap 247 kB
  8:25  chip 46.6 C (max 50.6)  RSSI -84 dBm  645 kB/s  packets 247942  heap 230 kB
  8:30  chip 43.6 C (max 50.6)  RSSI -75 dBm  609 kB/s  packets 250171  heap 246 kB
  8:35  chip 44.6 C (max 50.6)  RSSI -68 dBm  681 kB/s  packets 252660  heap 244 kB
  8:40  chip 45.6 C (max 50.6)  RSSI -68 dBm  669 kB/s  packets 255106  heap 247 kB
  8:45  chip 44.6 C (max 50.6)  RSSI -69 dBm  680 kB/s  packets 257593  heap 247 kB
  8:50  chip 44.6 C (max 50.6)  RSSI -68 dBm  681 kB/s  packets 260083  heap 247 kB
  8:55  chip 44.6 C (max 50.6)  RSSI -67 dBm  679 kB/s  packets 262568  heap 247 kB
  9:00  chip 44.6 C (max 50.6)  RSSI -68 dBm  679 kB/s  packets 265051  heap 247 kB
  9:05  chip 45.6 C (max 50.6)  RSSI -68 dBm  679 kB/s  packets 267535  heap 247 kB
  9:10  chip 45.6 C (max 50.6)  RSSI -68 dBm  678 kB/s  packets 270016  heap 247 kB
  9:15  chip 45.6 C (max 50.6)  RSSI -69 dBm  680 kB/s  packets 272502  heap 247 kB
  9:20  chip 45.6 C (max 50.6)  RSSI -69 dBm  679 kB/s  packets 274986  heap 247 kB
  9:25  chip 45.6 C (max 50.6)  RSSI -69 dBm  678 kB/s  packets 277465  heap 247 kB
  9:30  chip 45.6 C (max 50.6)  RSSI -69 dBm  678 kB/s  packets 279944  heap 247 kB
  9:35  chip 45.6 C (max 50.6)  RSSI -68 dBm  677 kB/s  packets 282420  heap 247 kB
  9:40  chip 45.6 C (max 50.6)  RSSI -70 dBm  677 kB/s  packets 284895  heap 247 kB
  9:45  chip 46.6 C (max 50.6)  RSSI -70 dBm  676 kB/s  packets 287366  heap 247 kB
  9:50  chip 46.6 C (max 50.6)  RSSI -70 dBm  679 kB/s  packets 289849  heap 247 kB
  9:55  chip 46.6 C (max 50.6)  RSSI -72 dBm  675 kB/s  packets 292319  heap 247 kB
 10:00  chip 45.6 C (max 50.6)  RSSI -67 dBm  675 kB/s  packets 294787  heap 247 kB
 10:05  chip 45.6 C (max 50.6)  RSSI -67 dBm  676 kB/s  packets 297259  heap 247 kB
 10:10  chip 46.6 C (max 50.6)  RSSI -66 dBm  676 kB/s  packets 299730  heap 247 kB
 10:15  chip 46.6 C (max 50.6)  RSSI -66 dBm  679 kB/s  packets 302213  heap 247 kB
 10:20  chip 46.6 C (max 50.6)  RSSI -66 dBm  675 kB/s  packets 304683  heap 247 kB
 10:25  chip 47.6 C (max 50.6)  RSSI -87 dBm  675 kB/s  packets 307152  heap 247 kB
 10:30  chip 46.6 C (max 50.6)  RSSI -67 dBm  671 kB/s  packets 309607  heap 244 kB
 10:35  chip 47.6 C (max 50.6)  RSSI -67 dBm  669 kB/s  packets 312053  heap 247 kB
 10:40  chip 46.6 C (max 50.6)  RSSI -67 dBm  662 kB/s  packets 314475  heap 247 kB
 10:45  chip 47.6 C (max 50.6)  RSSI -67 dBm  671 kB/s  packets 316929  heap 247 kB
 10:50  chip 47.6 C (max 50.6)  RSSI -67 dBm  671 kB/s  packets 319384  heap 247 kB
 10:55  chip 47.6 C (max 50.6)  RSSI -67 dBm  675 kB/s  packets 321851  heap 247 kB
 11:00  chip 47.6 C (max 50.6)  RSSI -67 dBm  672 kB/s  packets 324310  heap 247 kB
 11:05  chip 47.6 C (max 50.6)  RSSI -67 dBm  674 kB/s  packets 326774  heap 246 kB
 11:10  chip 47.6 C (max 50.6)  RSSI -68 dBm  675 kB/s  packets 329243  heap 246 kB
 11:15  chip 48.6 C (max 50.6)  RSSI -67 dBm  673 kB/s  packets 331703  heap 244 kB
 11:20  chip 49.6 C (max 50.6)  RSSI -67 dBm  676 kB/s  packets 334176  heap 247 kB
 11:25  chip 50.6 C (max 50.6)  RSSI -71 dBm  669 kB/s  packets 336621  heap 247 kB
 11:30  chip 49.6 C (max 50.6)  RSSI -74 dBm  654 kB/s  packets 339013  heap 246 kB
 11:35  chip 48.6 C (max 50.6)  RSSI -68 dBm  672 kB/s  packets 341471  heap 247 kB
 11:40  chip 49.6 C (max 50.6)  RSSI -68 dBm  681 kB/s  packets 343961  heap 247 kB
 11:45  chip 48.6 C (max 50.6)  RSSI -68 dBm  682 kB/s  packets 346455  heap 247 kB
 11:50  chip 48.6 C (max 50.6)  RSSI -68 dBm  681 kB/s  packets 348946  heap 247 kB
 11:55  chip 48.6 C (max 50.6)  RSSI -68 dBm  682 kB/s  packets 351439  heap 247 kB
 12:00  chip 48.6 C (max 50.6)  RSSI -68 dBm  681 kB/s  packets 353930  heap 247 kB
 12:05  chip 48.6 C (max 50.6)  RSSI -68 dBm  681 kB/s  packets 356419  heap 247 kB
 12:10  chip 48.6 C (max 50.6)  RSSI -68 dBm  681 kB/s  packets 358910  heap 247 kB
 12:15  chip 48.6 C (max 50.6)  RSSI -67 dBm  680 kB/s  packets 361397  heap 246 kB
 12:20  chip 49.6 C (max 50.6)  RSSI -67 dBm  680 kB/s  packets 363884  heap 247 kB
 12:25  chip 49.6 C (max 50.6)  RSSI -67 dBm  676 kB/s  packets 366358  heap 247 kB
 12:30  chip 48.6 C (max 50.6)  RSSI -68 dBm  681 kB/s  packets 368850  heap 247 kB
 12:35  chip 48.6 C (max 50.6)  RSSI -67 dBm  680 kB/s  packets 371338  heap 247 kB
 12:40  chip 49.6 C (max 50.6)  RSSI -67 dBm  681 kB/s  packets 373828  heap 247 kB
 12:45  chip 49.6 C (max 50.6)  RSSI -67 dBm  681 kB/s  packets 376318  heap 247 kB
 12:50  chip 49.6 C (max 50.6)  RSSI -68 dBm  680 kB/s  packets 378804  heap 247 kB
 12:55  chip 49.6 C (max 50.6)  RSSI -76 dBm  681 kB/s  packets 381295  heap 247 kB
 13:00  chip 50.6 C (max 50.6)  RSSI -78 dBm  679 kB/s  packets 383780  heap 247 kB
 13:05  chip 49.6 C (max 50.6)  RSSI -74 dBm  680 kB/s  packets 386268  heap 247 kB
 13:10  chip 50.6 C (max 50.6)  RSSI -73 dBm  679 kB/s  packets 388752  heap 247 kB
 13:15  chip 50.6 C (max 50.6)  RSSI -85 dBm  678 kB/s  packets 391230  heap 247 kB
 13:20  chip 50.6 C (max 50.6)  RSSI -80 dBm  678 kB/s  packets 393708  heap 247 kB
 13:25  chip 49.6 C (max 50.6)  RSSI -81 dBm  676 kB/s  packets 396182  heap 247 kB
 13:30  chip 50.6 C (max 50.6)  RSSI -85 dBm  676 kB/s  packets 398653  heap 247 kB
 13:35  chip 49.6 C (max 50.6)  RSSI -86 dBm  677 kB/s  packets 401129  heap 247 kB
 13:40  chip 49.6 C (max 50.6)  RSSI -77 dBm  676 kB/s  packets 403600  heap 247 kB
 13:45  chip 49.6 C (max 50.6)  RSSI -78 dBm  677 kB/s  packets 406075  heap 247 kB
 13:50  chip 49.6 C (max 50.6)  RSSI -81 dBm  678 kB/s  packets 408553  heap 247 kB
 13:55  chip 49.6 C (max 50.6)  RSSI -82 dBm  678 kB/s  packets 411031  heap 247 kB
 14:00  chip 49.6 C (max 50.6)  RSSI -85 dBm  676 kB/s  packets 413504  heap 247 kB
 14:05  chip 49.6 C (max 50.6)  RSSI -78 dBm  677 kB/s  packets 415981  heap 247 kB
 14:10  chip 49.6 C (max 50.6)  RSSI -76 dBm  677 kB/s  packets 418457  heap 247 kB
 14:15  chip 49.6 C (max 50.6)  RSSI -78 dBm  677 kB/s  packets 420933  heap 247 kB
 14:20  chip 50.6 C (max 50.6)  RSSI -81 dBm  678 kB/s  packets 423411  heap 247 kB
 14:25  chip 49.6 C (max 50.6)  RSSI -82 dBm  677 kB/s  packets 425887  heap 247 kB
 14:30  chip 49.6 C (max 50.6)  RSSI -80 dBm  678 kB/s  packets 428368  heap 247 kB
 14:35  chip 49.6 C (max 50.6)  RSSI -90 dBm  576 kB/s  packets 430476  heap 247 kB
 14:40  chip 46.6 C (max 50.6)  RSSI -73 dBm  678 kB/s  packets 432954  heap 247 kB
 14:45  chip 46.6 C (max 50.6)  RSSI -73 dBm  678 kB/s  packets 435433  heap 247 kB
 14:50  chip 47.6 C (max 50.6)  RSSI -74 dBm  678 kB/s  packets 437914  heap 247 kB
 14:55  chip 46.6 C (max 50.6)  RSSI -85 dBm  678 kB/s  packets 440393  heap 247 kB
 15:00  chip 46.6 C (max 50.6)  RSSI -86 dBm  665 kB/s  packets 442826  heap 246 kB
----------------------------------------------
 Test finished, Wi-Fi off.
 Maximum chip temperature: 50.6 C
----------------------------------------------
```

</details>

The board did not restart during the test, so the regulator handles the load: time and packet counter rise without interruption from 0:05 to 15:00, and at start-up the counters show 0 brownouts and 0 abnormal resets.

<a id="sec-7"></a>

## 7. Manufacturing and assembly

The PCB is ordered with the zip of Gerbers and drill files; the BOM and placement file are only needed if the SMD assembly is also left to the manufacturer (here JLCPCB). Buttons and headers are soldered by hand in any case.

<a id="sec-7-1"></a>

### 7.1 Production files

The files are in the project's `production` folder and are generated by the Fabrication Toolkit plugin.

| File | Contents | Used for |
| --- | --- | --- |
| `ESP32-S3-Wroom1_PaloIndustries.zip` | Gerbers of the 4 copper layers, masks, paste, silkscreens, outline, drill files (Excellon) and drill maps | PCB fabrication |
| `ESP32-S3-Wroom1_PaloIndustries_bom_LCSC.csv` | BOM grouped by value, with the "LCSC Part #" column filled in [(4.1)](#sec-4-1) | assembly |
| `ESP32-S3-Wroom1_PaloIndustries_positions_JLC.csv` | component coordinates and rotations, with the [corrections in 7.3](#sec-7-3) | assembly |
| `netlist.ipc` | netlist in IPC-D-356 format | comparing the bare-board electrical test with the design nets |

| In the zip | Contents |
| --- | --- |
| `-F_Cu.gtl`, `-In1_Cu.g1`, `-In2_Cu.g2`, `-B_Cu.gbl` | copper: top, GND plane, +3.3 V plane, bottom |
| `-F_Mask.gts`, `-B_Mask.gbs` | solder mask, that is where the copper stays exposed |
| `-F_Paste.gtp`, `-B_Paste.gbp` | solder paste, for the stencil |
| `-F_Silkscreen.gto`, `-B_Silkscreen.gbo` | silkscreens |
| `-Edge_Cuts.gm1` | board outline |
| `-PTH.drl`, `-NPTH.drl` | plated and non-plated holes |

**How to generate them.**

1. Press B to fill the zones, after every copper change [(5.1)](#sec-5-1).
2. Run the DRC with the schematic parity check: 0 errors [(6.1)](#sec-6-1).
3. Save schematic and PCB.
4. Run the Fabrication Toolkit with AUTO FILL (fills the zones again before exporting), AUTO TRANSLATE (tries to correct the rotations for JLCPCB) and EXCLUDE DNP (J3 and J4 stay out of the BOM and positions).
5. Check the Gerbers in a viewer (KiCad's Gerber Viewer or JLCPCB's): outline, 4 copper layers, holes.
6. Add the LCSC part numbers to the BOM and correct the placement file by looking at JLCPCB's 3D preview [(7.3)](#sec-7-3).

<a id="sec-7-2"></a>

### 7.2 PCB options

| Option | Choice | Why |
| --- | --- | --- |
| Material | FR-4 | standard |
| Layers | 4 | the design's stackup [(5.1)](#sec-5-1) |
| Dimensions | 43.68 × 48.82 mm | read from the Gerbers |
| Thickness | 1.6 mm | as in the design |
| Impedance control | no | not needed for USB Full-Speed [(5.5)](#sec-5-5) |
| Via covering | tented | as in the design [(5.2)](#sec-5-2) |
| Minimum via hole | 0.3 mm | standard process, no extra cost \[JLC\] |
| Surface finish | HASL | the cheapest; fine for hand soldering and assembly |
| Outer copper | 1 oz |  |
| Inner copper | 0.5 oz | enough for 0.6 A on planes this wide |

<a id="sec-7-3"></a>

### 7.3 JLCPCB assembly

- **Assembly side**: top only, where all the components are.
- **Excluded components**: J3 and J4 are DNP; SW1 and SW3 can be deselected and soldered by hand.
- **Minimum size**: assembly requires boards of at least 70 × 70 mm, so JLCPCB adds edge rails with fiducials. The board arrives with the rails attached, designed to be snapped off by hand.
- **Placement confirmation**: worth requesting, so JLCPCB sends the placement for approval before assembling.

**Placement file corrections.** JLCPCB places the components using the footprints of its own library, which can have a different origin and zero rotation from KiCad's. AUTO TRANSLATE fixes many cases but not all: these are the corrections needed, checked in the order's 3D preview.

| Ref. | From the plugin | Corrected | Why |
| --- | --- | --- | --- |
| U1 | Y = −50.00, 0° | Y = −53.62, 0° | in the JLCPCB library the origin is at the centre of the pads, 3.62 mm lower than KiCad's |
| J1 | Y = −89.61, 0° | Y = −88.20, 0° | the JLCPCB origin is 1.41 mm further into the board |
| U2 | 270° | 0° | the SOT-25 in the JLCPCB library at 0° already has pin 1 at the bottom left and pins 1–3 at the bottom, as on the board |
| U3 | 180° | 270° | the SOT-23-6 in the JLCPCB library at 0° has pin 1 at the bottom left; on the board pin 1 is at the top of the left column |

- JLCPCB rotations are counted counter-clockwise, and in the file Y is negative because KiCad's Y axis points down.
- D1 stays at 180°: in the JLCPCB library the KT-0805B has its cathode on the left, as on the board.
- In the 3D preview every component must be in place, with the pin 1 mark on the right side; components can also be moved with the arrow keys, in 0.0635 mm steps.

<a id="sec-7-4"></a>

### 7.4 Hand assembly

On a board assembled by the manufacturer only the buttons and headers are left to solder (steps 6 and 7). A bare board is assembled with the whole procedure; to see where each component goes, use the Interactive HTML BOM plugin, which highlights the position of each reference on the drawing.

1. **Check the bare PCB** with a multimeter: VBUS–GND and +3.3 V–GND must not be shorted.
2. **Small, flat components first**: U3, U2, then the 0805 resistors and capacitors. Check pin 1 of U2 and U3 and the cathode of D1.
3. **USB-C connector**: flux and a fine tip; the signal pins are at 0.5 mm pitch, so look for bridges with a magnifier. Also solder the 4 shell tabs, which hold it in place.
4. **Test the power supply without the module**: plug in USB, ideally through a USB tester, and measure VBUS (about 5 V) and +3.3 V (3.2–3.4 V).
5. **Module**: align it, tack one corner, solder the side pins with the iron. The EPAD can only be soldered with paste and a hot plate or hot air; it is not mandatory \[DS §9\], because ground also arrives through pins 1 and 40.
6. **Buttons**: inserted from the top side and soldered underneath.
7. **Headers**: to use the board on a breadboard, insert them from below, with the pins pointing down, and solder them from the top side. To keep them straight, solder one pin per side first, or use a breadboard or a second bare PCB as a jig.
8. Clean off the flux, inspect everything by eye, then at the first power-up measure the current and check that the PC sees the serial port.

<a id="sec-8"></a>

## 8. Using the board

The board is powered and programmed through the same USB-C cable; the Boot and Reset buttons are only needed for the first upload and when automatic upload does not work.

<a id="sec-8-1"></a>

### 8.1 Power

- **From USB-C**, with any A-to-C or C-to-C cable: the CC resistors make USB-C chargers switch on too [(3.2)](#sec-3-2).
- **From the 3.3 V pin of J3**, only with USB disconnected and with a voltage between 3.0 and 3.6 V \[DS Tab. 6-2\]. Never 5 V on that pin: the absolute maximum is 3.6 V \[DS Tab. 6-1\].
- There is no 5 V pin on the headers.
- **Current available to external circuits on 3.3 V**: the regulator's 600 mA \[AP\] minus the consumption of the module, which reaches 355 mA during Wi-Fi transmission \[DS Tab. 6-4\], and of the LED (about 2 mA). At high currents the regulator gets hot [(3.5)](#sec-3-5).

<a id="sec-8-2"></a>

### 8.2 Programming with the Arduino IDE

You need the **esp32 by Espressif Systems** package, installed from the Boards Manager (version 4.0.0 here). It installs as a whole, with tools and libraries for every Espressif chip: about 10 GB of free space is needed during installation, otherwise it stops with "no space left on device".

Select the **ESP32S3 Dev Module** board and the port that appears when the board is plugged in (on a Mac `/dev/cu.usbmodem…`). Check the settings again for every sketch, because the IDE remembers the board per sketch: if it recognises the port it may suggest "ESP32 Family Device", which is wrong.

| Tools menu item | Value | Why |
| --- | --- | --- |
| USB CDC On Boot | Enabled | the serial port (`Serial`) goes through the native USB; with Disabled, the default, it goes to UART0 (pins 43 and 44), which is not connected, and the Serial Monitor stays empty |
| USB Mode | Hardware CDC and JTAG | uses the chip's USB Serial/JTAG peripheral |
| USB DFU On Boot | Disabled | requires USB-OTG mode, which conflicts with Hardware CDC |
| Upload Mode | UART0 / Hardware CDC | upload through the native USB |
| Flash Size | 8MB (64Mb) | N8 variant; the default is 4MB |
| Partition Scheme | 8M with spiffs (3MB APP/1.5MB SPIFFS) | 3 MB for the program instead of 1.2 MB: a sketch with Wi-Fi and Bluetooth already takes about 1.2 MB |
| PSRAM | Disabled | the N8 has no PSRAM |
| Flash Mode, CPU Frequency | QIO 80MHz, 240MHz (WiFi) | defaults |

With these settings uploads start by themselves, without pressing Boot. In core 4.0 the Bluetooth library is new (`BLE.h`): examples written for cores 2.x and 3.x with `BLEDevice.h` do not compile. With ESP-IDF, `idf.py -p <port> flash monitor` is all you need.

<a id="sec-8-3"></a>

### 8.3 First upload and recovery

**First upload.** The module ships with empty flash: the chip finds no program and keeps restarting, so the port appears and disappears about every 1.5 s and the upload fails. Do this:

1. Hold down **Boot** (IO0 to ground).
2. Press and release **Reset**.
3. Release **Boot**: the chip is in download mode and the port stays put.
4. Select the port and click Upload.
5. At the end of the upload the IDE may hang on "Hard resetting via RTS pin…": after a manual start in download mode the reset over USB does not always restart the chip. Press **Reset**, or unplug and replug the cable.

From the next upload on, Boot is no longer needed.

**Recovery.** If a program disables USB or uses IO19 and IO20 for something else, the chip no longer answers on the port \[HDG §1.5\]: use the same procedure.

**Port busy.** If the upload stops with "Resource busy", the port is already open in another program, usually the Serial Monitor of another IDE window: close it.

<a id="sec-8-4"></a>

### 8.4 What to connect to the pins

- **3.3 V logic levels.** The input high level goes up to VDD + 0.3 V at most \[DS Tab. 6-3\]: the pins are not 5 V tolerant.
- **GPIO current.** Each pin sources about 40 mA when high and sinks 28 mA when low at the maximum drive strength \[DS Tab. 6-3\]; for LEDs and loads it is better to stay well below.
- **Strapping pins** (3\*, 45\*, 46\*): no circuits that pull them high during reset [(3.9)](#sec-3-9).
- **ADC.** Use ADC1, that is IO1–IO10 \[HDG §1.3.11\]: ADC2 is also used by Wi-Fi and its readings can fail while Wi-Fi is active \[ESP-IDF\]. For the first 5 ms after EN crosses 0.75 × VDD, the voltage on the ADC pins must stay below 1.4 V or above 2.0 V \[HDG §1.3.11\]; a 0.1 µF capacitor between pin and ground improves accuracy.
- **Touch.** IO1–IO14 can act as capacitive sensors (TOUCH1–14) \[HDG §1.3.14\] and are all on the headers.
- **JTAG.** It already works over USB; an external debugger would use IO39–IO42 (MTCK, MTDO, MTDI, MTMS) \[DS Tab. 3-1\].
- **IO35–IO37** are only free on the N8 variant or similar ones without octal PSRAM [(2)](#sec-2).

<a id="sec-9"></a>

## 9. Limitations and improvements

None of these limitations stops the board from working; they are the points to improve in a new revision.

| Limitation | Effect | What to do |
| --- | --- | --- |
| Regulator in SOT-23-5 with θJA = 184 °C/W \[AP\] | with Wi-Fi transmitting continuously U2 reaches about 50–60 °C on the surface [(6.3)](#sec-6-3) | more ground copper around U2, or a regulator in a package that dissipates heat better |
| Module in the middle of the edge (position 2), not in the recommended positions 3 or 4 \[HDG §1.4.7\] | radio range possibly a little lower | module in the top-right corner [(5.3)](#sec-5-3) |
| No ground copper on F.Cu and B.Cu, no stitching vias near the antenna and USB | less shielding | GND zones on top and bottom, stitched to the plane with many vias; a pair of ground vias next to each D− via |
| A single +3.3 V via at each end | none electrically; the guidelines ask for two \[HDG §1.4.2\] | a second via near the regulator and near the module [(5.6)](#sec-5-6) |
| Long EN track to the Reset button | possible resets with strong noise | button closer to the module, or R4 of 100 Ω–1 kΩ [(3.7)](#sec-3-7) |
| No external pull-up on IO0 | none with the internal pull-up; the guidelines recommend one \[HDG §1.3.9\] | 10 kΩ from IO0 to 3.3 V |
| Component names not printed on the silkscreen | assembling or repairing the board needs the Interactive HTML BOM | print each component's reference (R1, C2, U3…) on the silkscreen next to its position |
| UART0 not accessible | no upload over UART and no RF test firmware \[HDG §1.5\] | three pads TX, RX and GND, away from the antenna |
| GND only on J3, no 5 V pin | inconvenient with sensors and breadboards | GND on J4 too and a VBUS pin |
| 5 V net without a name (`Net-(U2-EN)`) | schematic and PCB less readable | a `VBUS` label [(3.13)](#sec-3-13) |
| A single net class | widths chosen by hand | "Power" (0.65 mm) and "USB" (0.3/0.2 mm) classes |
| No mounting holes, square corners | hard to fit in an enclosure | 2–4 holes for M2 or M2.5 screws and rounded corners |
| No pads for capacitors on the USB lines | none until they are needed | unpopulated pads near the chip \[HDG §1.3.13\] |
| Redundant ground segment on B.Cu | none | delete it [(5.7)](#sec-5-7) |

**Tests still to do.**

1. Stability of the 3.3 V with an oscilloscope during Wi-Fi transmission: in the load test the brownout detector never tripped, but it does not see the shortest dips.
2. Operation with an A-to-C cable, a C-to-C cable and a USB-C charger with an e-marked cable: repeat the load test with each and check that the abnormal reset counter stays at 0.
3. Radio range: compare the board's RSSI with a computer's at the same spot; a difference of more than 10 dBm would point to an antenna performing worse than expected.
4. U2 temperature measured with an instrument (thermocouple, or infrared thermometer on a small piece of paper tape) during the load test.

<a id="sec-10"></a>

## 10. Rebuilding the board from scratch

The complete sequence, with this board's values; in brackets, the section that explains the reason for each step.

**Components.**

1. Requirements: 5 V from USB-C, 3.3 V with at least 0.5 A, native USB, GPIOs on 2.54 mm headers, hand assembly possible [(2)](#sec-2).
2. Choose the components and download the datasheets: N8 module, AP2112K-3.3, USBLC6-2SC6, HRO TYPE-C-31-M-12, KT-0805B LED [(4.1)](#sec-4-1); check that the regulator is stable with ceramic capacitors [(3.5)](#sec-3-5).

**Schematic.**

3. **USB**: the 4 VBUS pins to U3 pin 5, the 10 µF C1 and U2 pins 1 and 3. CC1 and CC2 to ground, each with its own 5.1 kΩ. D+ (A6, B6) to U3 pins 3 and 4, then the 22 Ω R6 to module pin 14; D− (A7, B7) to U3 pins 1 and 6, then the 22 Ω R5 to pin 13. GND and shell to ground [(3.1–3.4)](#sec-3-1).
4. **Regulator**: VOUT to +3.3 V with the 10 µF C2 and the 100 nF C3, pin 2 to ground, pin 4 free [(3.5)](#sec-3-5).
5. **Module**: pin 2 to +3.3 V with the 22 µF C4 and the 100 nF C5; pins 1, 40 and 41 to ground. EN with the 10 kΩ R3 to +3.3 V and the 1 µF C6 to ground; from EN, the 0 Ω R4 to the node of C7 (100 nF) and SW1, with the other side of SW1 to ground. IO0 to SW3, the other side to ground. LED: +3.3 V → 330 Ω R7 → D1 anode, cathode to ground [(3.6–3.10)](#sec-3-6).
6. **Headers**: global labels with the name of each GPIO, in module pin order [(3.11)](#sec-3-11).
7. "No connect" X on SBU1, SBU2, TXD0 and RXD0; a PWR\_FLAG on VBUS and one on GND; ERC with 0 errors [(3.12, 3.13)](#sec-3-12).
8. Footprints from [table 4.2](#sec-4-2); J3 and J4 as DNP if the assembly is left to the manufacturer.

**PCB.**

9. 4 layers, 1.6 mm; clearance 0.2 mm, minimum track 0.2 mm, via 0.6/0.3 mm, hole-to-hole and hole-to-copper 0.25 mm, copper to edge 0.5 mm; widths 0.3 and 0.65 mm; tented vias [(5.1, 5.2)](#sec-5-1). Bring the schematic into the PCB with F8.
10. J3 at (135.00, 45.50), J4 at +35.56 mm in X, module at (152.78, 50.00) with the antenna beyond the edge, outline from (130.94, 43.32) to (174.62, 92.14), J1 at (152.78, 89.61) [(5.3)](#sec-5-3).
11. The other components according to [table 5.4](#sec-5-4); check the courtyards and the 3D view (Alt+3).
12. USB pair with the differential router: 0.3 mm track and 0.2 mm spacing on F.Cu, D− crossing D+ on B.Cu near the connector, nothing under the shell [(5.5)](#sec-5-5).
13. VBUS at 0.3 mm; +3.3 V at 0.65 mm with C2 before the via at the regulator and the via before C4 and C5 at the module; one ground via for each ground pad, never inside the pad [(5.6, 5.7)](#sec-5-6).
14. EN, IO0 and CC at 0.3 mm; GPIOs at 0.2 mm with 45° bends; B.Cu for crossings only [(5.8)](#sec-5-8).
15. GND zone on In1 and +3.3 V zone on In2, then B to fill [(5.1)](#sec-5-1).
16. Silkscreen: the number of each GPIO next to its pin, an asterisk on the strapping pins, Reset and Boot, component references [(9)](#sec-9).
17. DRC with the schematic parity check: 0 errors [(6.1)](#sec-6-1).

**Manufacturing and testing.**

18. Generate the files, add the LCSC part numbers, order with the [options in 7.2](#sec-7-2) and correct the positions in the 3D preview [(7.1, 7.3)](#sec-7-1).
19. Assemble in the [order of 7.4](#sec-7-4), testing the power supply before soldering the module.
20. Program with the [settings in 8.2](#sec-8-2), do the first upload with Boot and Reset [(8.3)](#sec-8-3) and repeat the board test and the load test [(6.2, 6.3)](#sec-6-2).

<a id="sec-11"></a>

## 11. Glossary

| Term | Meaning |
| --- | --- |
| ADC | analog-to-digital converter: measures a voltage on a pin |
| B.Cu, F.Cu, In1, In2 | copper layers: bottom, top and the two inner ones |
| BOM | bill of materials |
| Brownout | supply voltage dropping below the threshold at which the chip resets |
| CC (Configuration Channel) | USB-C pins through which source and device recognise each other and agree on the current |
| Clearance | minimum distance between copper of different nets |
| Core, prepreg | fibreglass insulating layers between the copper layers |
| Courtyard | the area a component occupies on the PCB; two courtyards must not overlap |
| CPL (placement file) | position, rotation and side of every component, for the pick-and-place machine |
| DC bias | capacitance loss of a ceramic capacitor with a DC voltage across it |
| Decoupling | capacitors near the power pins that supply fast currents |
| Differential pair | two tracks carrying the same signal with opposite polarity, such as D+ and D− |
| DNP (do not populate) | component that stays in the schematic and PCB but is not fitted |
| Dog-bone | short piece of track between a pad and its via |
| DRC, ERC | automatic rule checks: on the PCB and on the schematic |
| Dropout | minimum difference between input and output for an LDO to regulate |
| e-marker | chip inside some USB-C cables that describes their characteristics |
| EN (CHIP\_PU) | pin that turns the chip on when high and resets it when low |
| EPAD | ground pad under a component, also useful to remove heat |
| ESD | electrostatic discharge |
| ESL, ESR | parasitic series inductance and resistance of a capacitor |
| Feed point | point where the radio signal enters the antenna |
| Fiducial | exposed copper mark that the assembly machine uses to align the board |
| Footprint | drawing of a component's pads on the PCB |
| Full-Speed | 12 Mbit/s USB 2.0 speed |
| Gerber, Excellon | file formats for the PCB layers and for the drill holes |
| Global label | name that connects all points of the schematic with the same name |
| Header | row of pins at 2.54 mm pitch |
| Keepout | area where copper, tracks, vias or components are forbidden |
| LDO | low-dropout linear regulator |
| MLCC, X5R, X7R | multilayer ceramic capacitor; X5R and X7R are stable dielectrics |
| Net | set of pins connected together |
| PCBA | PCB with the components assembled |
| Plane (copper zone) | copper area that fills a layer and is connected to a net |
| Pull-up, pull-down | resistor that pulls a pin high or low when nothing drives it |
| PWR\_FLAG | symbol that tells the ERC that a net is powered from outside |
| Rd, Rp | USB-C resistors: to ground in the device, pull-up in the source |
| RSSI | received radio signal strength, in dBm: the closer to 0, the stronger the signal |
| SBU | USB-C pins for alternate modes |
| Silkscreen | text and drawings printed on the board |
| Solder mask | coating that covers the copper except the pads |
| Solder paste, stencil | solder in paste form, and the perforated sheet used to apply it |
| Stackup | sequence and thicknesses of the PCB layers |
| Strapping pin | pin read at start-up to decide how to boot |
| Tenting | vias covered by the solder mask |
| Thermal relief | connection of a pad to the plane through a few narrow spokes, to make it easier to solder |
| θJA | thermal resistance between the chip junction and the ambient, in °C/W |
| USB Serial/JTAG | internal ESP32-S3 peripheral that provides serial and debugging over USB |
| VBUS | the USB 5 V line |
| Vf | voltage across an LED when it conducts |
| Via | plated hole that connects different copper layers |

<a id="sec-12"></a>

## 12. Sources

| Label | Document | What it is used for |
| --- | --- | --- |
| \[DS\] | [ESP32-S3-WROOM-1 & WROOM-1U Datasheet v1.8](https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf), Espressif | pins, strapping, reset timing, supply limits, logic levels, currents, peripheral schematic, dimensions, footprint |
| \[HDG\] | [ESP32-S3 Hardware Design Guidelines](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/), Espressif | power, reset, strapping, ADC, USB, layers, power tracks, module position, USB layout, download |
| \[AP\] | [AP2112 datasheet DS39724](https://cdn.sparkfun.com/assets/2/e/d/f/2/AP2112_datasheet.pdf), Diodes Incorporated | pinout, dropout, input voltages, capacitors, quiescent current, thermal resistance, protections |
| \[ST\] | [USBLC6-2 datasheet](https://www.st.com/resource/en/datasheet/usblc6-2.pdf), STMicroelectronics | pinout, line capacitance, ESD level, layout advice |
| \[USB-C\] | [Infineon: Type-C termination resistors](https://community.infineon.com/t5/Knowledge-Base-Articles/Termination-Resistors-Required-for-the-USB-Type-C-Connector/ta-p/253544) | Rd = 5.1 kΩ and Rp values |
| \[USB-C, TUSB422\] | [TI TUSB422 datasheet](https://www.ti.com/lit/ds/symlink/tusb422.pdf) | voltage thresholds on the CC pins |
| \[USB-C, Leung\] | [B. Leung, How to design a proper USB-C power sink](https://people.kernel.org/bleung/how-to-design-a-proper-usb-c-power-sink-hint-not-the-way-raspberry-pi-4) | a separate Rd for each CC pin |
| \[JLC\] | [JLCPCB PCB capabilities](https://jlcpcb.com/capabilities/pcb-capabilities), [stackup and impedance](https://jlcpcb.com/impedance), [assembly capabilities](https://jlcpcb.com/capabilities/pcb-assembly-capabilities), [extra charges](https://jlcpcb.com/help/article/In-what-cases-will-there-be-charged-extra) | fabrication limits, layer thicknesses, minimum sizes for assembly |
| \[ESP-IDF\] | [ESP-IDF: ADC oneshot (ESP32-S3)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/adc/adc_oneshot.html), Espressif | using the ADC together with Wi-Fi |
| — | [Arduino-ESP32: Tools menu](https://docs.espressif.com/projects/arduino-esp32/en/latest/guides/tools_menu.html), Espressif | Arduino IDE settings [(8.2)](#sec-8-2) |

The module datasheet and the guidelines complement each other: the datasheet describes the module, the guidelines explain how to design the board that hosts it.
