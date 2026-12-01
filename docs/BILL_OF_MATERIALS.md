# Bill of Materials (Hardware Rev 2)

Official supplier prices in **Nigerian Naira (`₦`)** are matched below for every component used in this project. Items marked **OPEN** or **Unquoted** do not yet have confirmed supplier pricing or final specification; items in Section 2 are **RECOMMENDED** `rev 2` additions — confirm which ones have actually been fitted to the physical build before commissioning.

---

## 1. Core Hardware Confirmed by Owner

| Item | Specification | Qty | Official Unit / Line Cost (`₦`) |
|---|---|---|---|
| **Microcontroller** | Arduino Nano (`ATmega328P`) | 1 | `₦7,000` |
| **Motor Driver** | BTS7960 `43 A` H-bridge module (**replacement** for damaged unit; exact replacement module **OPEN**) | 1 | `₦12,000` |
| **Motor** | Fairly used `12 V` Toyota/DENSO wiper motor with gearbox & 5-terminal connector. Toyota part **`85110-48080`** and DENSO **`159200-5542`** per workshop report *(earlier photo read Toyota number as `"85110-48070"` — verify against label)*. Vehicle application unknown. See [`MOTOR_DIAGNOSIS.md`](MOTOR_DIAGNOSIS.md). | 1 | `₦10,000` |
| **RFID Reader** | RC522 RFID Module Kit, `13.56 MHz` (`3.3 V` device, includes card/keyfob) | 1 | `₦3,000` |
| **RFID Cards / Tags** | MIFARE Classic type supplied with RC522 kit (extra tag quantity **OPEN**) | n | *Included in RC522 kit* |
| **DC-DC Converter** | LM2596 buck module *(supplier note: `LM3596`)* | 1 | `₦2,000` |
| **Limit Switches** | `V-156-1C25` roller micro limit switches (`COM` / `NO` / `NC`) | 2 | `₦2,200` *(`₦1,100` each)* |
| **Indicators** | Red LED + Green LED | 1 each (2) | `₦60` *(`₦30` each)* |
| **Buzzer** | `5 V` active buzzer | 1 | `₦300` |
| **Power Source** | `12 V 7Ah` SLA battery *(inline fuse originally `10 A`, upgraded to `15 A` in rev 2 — fuse cost unquoted)* | 1 | `₦12,000` |
| **Barrier Arm** | `100 cm` Aluminium Composite Panel (solid type, painted yellow, `100 cm × 5 cm`; thickness not recorded; mass estimate $< \approx 0.5\text{ kg}$ — **weigh before tuning**) | 1 | `₦17,000` |
| **Core Hardware Subtotal** | *All 10 priced core items above* | — | **`₦65,560`** |

---

## 2. Rev 2 Additions (**RECOMMENDED**)

Confirm which items below have actually been fitted to the physical build.

| Item | Specification | Purpose | Cost (`₦`) |
|---|---|---|---|
| **Main Supply Fuse** | `15 A` inline fuse *(replaces `10 A`)* | Avoid nuisance blowing on motor start/stall | *Unquoted* |
| **TVS Diode** | `SMBJ15A` across `12 V` supply | Absorb motor switching transients | *Unquoted* |
| **Reverse-Polarity Protection** | `P-MOSFET` module, `30 A+` diode, or keyed connector | Protect driver and buck converter against reversed battery leads | *Unquoted* |
| **Bulk Capacitor** | `1000 µF / 25 V` electrolytic across BTS7960 `B+` / `B-` | High-current supply decoupling at driver terminals | *Unquoted* |
| **`3.3 V` Regulator** | `AMS1117-3.3` module (fed from `5 V` rail) | Stable `3.3 V` power for RC522 (Nano `3V3` pin is weak/unreliable on clones) | *Unquoted* |
| **SPI Level Dividers** | `4 × (1 kΩ + 2 kΩ)` resistors | Step down Nano `5 V` outputs (`RST`, `SDA`, `MOSI`, `SCK`) to $\approx 3.3\text{ V}$ | *Unquoted* |
| **Driver Pull-Down Resistors** | `4 × 10 kΩ` on `RPWM`, `LPWM`, `R_EN`, `L_EN` | Keep BTS7960 outputs disabled while Nano resets or boots | *Unquoted* |
| **Limit Switch Noise Caps** | `2 × 100 nF` ceramic (`D2`/`D3` to `GND`) | Suppress motor brush noise on limit inputs | *Unquoted* |
| **LED Resistors** | `2 × 220 Ω` *(3 pcs purchased at `₦20` each = `₦60`)* | Current limiting for green & red LEDs | `₦40` *(`₦20` each)* |
| **Buzzer Transistor Stage** | `2N2222` NPN transistor + `1 kΩ` base resistor | Drive active buzzer without overloading `D8` | *Unquoted* |
| **Obstruction Sensor** | IR beam or inductive loop with **NC (fail-safe)** output | Prevent arm from closing on people or vehicles | *Unquoted* |
| **`5 V` Crowbar & Polyfuse** | `5.6 V` zener or `SMAJ5.0A` TVS across `5 V`/`GND` + `500 mA` series polyfuse | Overvoltage protection added after the BTS7960 incident ([`CHANGELOG.md`](CHANGELOG.md)) | *Unquoted* |
| **Counterweight *(OPTIONAL)*** | $\approx 0.5\text{ kg}\cdot\text{m}$ *(or matched to weighed arm; optional depending on weight, length & nature of barrier material)* | Balance arm moment so motor performs minimal static lifting when heavier/longer arms are used | *Unquoted* |
| **Support Bearing *(OPTIONAL)*** | Pillow block (e.g., `UCP204`) or bicycle hub *(optional depending on weight, length & nature of barrier material)* | Carry cantilevered radial/bending load off the wiper gearbox shaft when needed | *Unquoted* |
| **Mechanical Reduction *(OPTIONAL)*** | `4–6:1` chain or belt (bicycle chainring/cog or washing-machine pulleys) | Slow arm if PWM alone cannot achieve a `3–5 s` travel time | *Unquoted* |
| **Motor Insulating Mounts** | Rubber or plastic bushings / non-conductive mounting plate | Keep motor case isolated from battery negative (`T5`/`E` bonded to case) | *Unquoted* |
| **Signal & Power Wiring** | Jumper wires (M-F & F-F pack: `₦4,000`); `2.5 mm²` (`14 AWG`) heavy power wire (*unquoted*) | Signal harnesses (`0.5 mm²`/jumpers) + low-drop `12 V` motor/battery rails | `₦4,000` *(jumpers only)* |
| **Distribution Blocks** | `+12 V` and `GND` terminal blocks | Clean star-ground routing at battery negative | *Unquoted* |

---

## 3. Structural Column, Enclosure & Prototyping Items (Quoted)

| Item | Specification | Role | Official Cost (`₦`) |
|---|---|---|---|
| **Mounting Column** | `6-inch`, `80 cm` pipe | External structural barrier stand | `₦6,800` |
| **Electronics Box** | `6×6` pattress enclosure box | Small control electronics housing *(note: production outdoor use still requires an IP-rated ventilated enclosure)* | `₦2,000` |
| **Bench Prototyping** | Breadboard *(optional bench assembly aid)* | Temporary wiring/testing before soldering | `₦2,000` |

### Quoted Total Summary
- **Confirmed Core Hardware (Section 1):** **`₦65,560`**
- **Core Hardware + Quoted Rev 2 Passives/Jumpers (`₦4,040`) + Column & Box (`₦8,800`):** **`₦78,400`** *(excluding `₦2,000` bench breadboard and all unquoted protection/mechanical items marked above).*
