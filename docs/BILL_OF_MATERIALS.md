# Bill of Materials (Hardware Rev 2)

Items marked **OPEN** have unconfirmed specifications or quantities. Items in Section 2 are **RECOMMENDED** rev 2 additions — confirm which ones have actually been fitted to the physical build before commissioning.

---

## 1. Core Hardware Confirmed by Owner

| Item | Specification | Qty |
|---|---|---|
| **Microcontroller** | Arduino Nano (`ATmega328P`) | 1 |
| **Motor Driver** | BTS7960 `43 A` H-bridge module (**replacement** for damaged unit; exact replacement module **OPEN**) | 1 |
| **Motor** | `12 V` Toyota/DENSO wiper motor with gearbox & 5-terminal connector. Toyota part **`85110-48080`** and DENSO **`159200-5542`** per workshop report *(earlier photo read Toyota number as `"85110-48070"` — verify against label)*. Vehicle application unknown. See [`MOTOR_DIAGNOSIS.md`](MOTOR_DIAGNOSIS.md). | 1 |
| **RFID Reader** | RC522, `13.56 MHz` (`3.3 V` device) | 1 |
| **RFID Cards / Tags** | MIFARE Classic type supplied with RC522 (quantity **OPEN**) | n |
| **DC-DC Converter** | LM2596 buck module | 1 |
| **Limit Switches** | `V-156-1C25` roller micro switch (`COM` / `NO` / `NC`) | 2 |
| **Indicators** | Green LED, Red LED | 1 each |
| **Buzzer** | `5 V` active buzzer | 1 |
| **Power Source** | `12 V` battery (capacity **OPEN**) with inline fuse (originally `10 A`, upgraded to `15 A` in rev 2) | 1 |
| **Barrier Arm** | Aluminium composite panel (solid type, painted yellow), `100 cm × 5 cm` (thickness not recorded; mass estimate $< \approx 0.5\text{ kg}$ — **weigh before tuning**) | 1 |

---

## 2. Rev 2 Additions (**RECOMMENDED**)

Confirm which items below have actually been fitted to the physical build.

| Item | Specification | Purpose |
|---|---|---|
| **Main Supply Fuse** | `15 A` inline fuse *(replaces `10 A`)* | Avoid nuisance blowing on motor start/stall |
| **TVS Diode** | `SMBJ15A` across `12 V` supply | Absorb motor switching transients |
| **Reverse-Polarity Protection** | `P-MOSFET` module, `30 A+` diode, or keyed connector | Protect driver and buck converter against reversed battery leads |
| **Bulk Capacitor** | `1000 µF / 25 V` electrolytic across BTS7960 `B+` / `B-` | High-current supply decoupling at driver terminals |
| **`3.3 V` Regulator** | `AMS1117-3.3` module (fed from `5 V` rail) | Stable `3.3 V` power for RC522 (Nano `3V3` pin is weak/unreliable on clones) |
| **SPI Level Dividers** | `4 × (1 kΩ + 2 kΩ)` resistors | Step down Nano `5 V` outputs (`RST`, `SDA`, `MOSI`, `SCK`) to $\approx 3.3\text{ V}$ |
| **Driver Pull-Down Resistors** | `4 × 10 kΩ` on `RPWM`, `LPWM`, `R_EN`, `L_EN` | Keep BTS7960 outputs disabled while Nano resets or boots |
| **Limit Switch Noise Caps** | `2 × 100 nF` ceramic (`D2`/`D3` to `GND`) | Suppress motor brush noise on limit inputs |
| **LED Resistors** | `2 × 220 Ω` | Current limiting for green & red LEDs |
| **Buzzer Transistor Stage** | `2N2222` NPN transistor + `1 kΩ` base resistor | Drive active buzzer without overloading `D8` |
| **Obstruction Sensor** | IR beam or inductive loop with **NC (fail-safe)** output | Prevent arm from closing on people or vehicles |
| **`5 V` Crowbar & Polyfuse** | `5.6 V` zener or `SMAJ5.0A` TVS across `5 V`/`GND` + `500 mA` series polyfuse | Overvoltage protection added after the BTS7960 incident ([`CHANGELOG.md`](CHANGELOG.md)) |
| **Counterweight** | $\approx 0.5\text{ kg}\cdot\text{m}$ *(or matched to weighed arm)* | Balance arm moment so motor performs minimal static lifting |
| **Support Bearing** | Pillow block (e.g., `UCP204`) or bicycle hub | Carry cantilevered radial/bending load off the wiper gearbox shaft |
| **Mechanical Reduction *(OPTIONAL)*** | `4–6:1` chain or belt (bicycle chainring/cog or washing-machine pulleys) | Slow arm if PWM alone cannot achieve a `3–5 s` travel time |
| **Motor Insulating Mounts** | Rubber or plastic bushings / non-conductive mounting plate | Keep motor case isolated from battery negative (`T5`/`E` bonded to case) |
| **Wiring** | `2.5 mm²` (`14 AWG`) for battery/motor; `0.5 mm²` for signals | Low-drop high-current rails + tidy signal harnesses |
| **Distribution Blocks** | `+12 V` and `GND` terminal blocks | Clean star-ground routing at battery negative |
