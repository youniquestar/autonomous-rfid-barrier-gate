# Design Methodology, Mechanical Rationale & Decision Log

## 1. Requirements & Constraints

| ID | Requirement |
|---|---|
| `R1` | **Low cost:** common hobby-grade parts and a salvaged automotive wiper motor. |
| `R2` | **Mechanically durable:** worm-gear motor holds arm position without continuous holding current. |
| `R3` | **Electrically stable:** separate regulated logic supply, star ground, and supply/transient protection. |
| `R4` | **Safe:** must never drive the arm into a person or vehicle, and must fail safe on a broken wire or firmware hang. |
| `R5` | **Standalone RFID access control:** on-device card management without needing a PC. |
| `R6` | **Clear feedback:** distinct two-LED and buzzer indicators for every operating state. |
| `R7` | **Battery powered:** operates from a single `12 V` battery. |

**Key Constraints:** Arduino Nano (`5 V` logic, limited pins), `3.3 V`-only RC522 reader, single `12 V` battery rail, and a salvaged brushed wiper motor whose reverse behaviour and free-run speed remain unmeasured.

---

## 2. Architecture & Operating Principle

```mermaid
flowchart LR
  BAT["12 V battery"] --> PROT["15 A fuse + TVS + reverse-polarity protection"]
  PROT --> BTS["BTS7960 driver"]
  PROT --> BUCK["LM2596 buck, set to 5.0 V"]
  BUCK --> NANO["Arduino Nano"]
  BUCK --> BTS
  BUCK --> LDO["AMS1117 3.3 V"]
  LDO --> RC["RC522 RFID reader"]
  RC -- "SPI via dividers" --> NANO
  NANO -- "PWM + enables" --> BTS
  BTS --> MOTOR["Toyota/Denso wiper motor"]
  MOTOR --> ARM["100 cm ACP arm"]
  LIM["2x NC limit switches"] --> NANO
  OBS["Obstruction sensor, NC"] --> NANO
  NANO --> IND["Green and red LEDs, buzzer"]
```

### Wiper Motor Operating Principle
A conventional 5-terminal Toyota automotive wiper assembly contains a `12 V` brushed DC motor, worm-gear reduction, and an internal automatic parking switch:
- **`+1` (Low-speed winding, Terminal `1`)**: Lower shaft RPM, higher torque — selected for this gate.
- **`+2` (High-speed winding, Terminal `4`)**: Higher shaft RPM, lower torque — left unused and insulated.
- **`+S` / `B` (Internal parking contacts, Terminals `3` / `2`)**: Returns wiper blades to rest when dashboard switch turns off — left unused and insulated because gate endpoints are governed deterministically by external `NC` limit switches (`0°` and `90°`).

---

## 3. Mechanical Design Notes

- **Arm (`100 cm × 5 cm` ACP strip):** Orient the `5 cm` face vertically for bending stiffness. Estimated mass is under $\approx 0.5\text{ kg}$ *(**estimate — weigh the physical strip**)*, producing roughly `2–3 N·m` of unbalanced torque at the pivot. Motor stall/rated torque is **not confirmed**.
- **Self-Locking Drive & Output Shaft:** The wiper motor's worm gearbox resists back-driving when unpowered. The supplied crank arm or a wiper-arm head can couple to the splined output shaft (**spline, taper, and thread dimensions are UNVERIFIED**).
- **Direct Drive vs. Linkage:** Direct crank-to-arm coupling is acceptable at `100 cm` for lightweight arms (with or without a counterweight depending on the arm load). A 4-bar crank, pushrod, and lever linkage isolates heavier arm weight from the gearbox shaft and provides natural mechanical deceleration near travel ends (keep the crank clear of dead-centre alignment).
- **Counterweight *(OPTIONAL)*:** Optional depending on the weight, length, and nature of the barrier material. For heavier or longer arms, mounting a counterweight on a short rear tail ($\approx 0.5\text{ kg}\cdot\text{m}$ or matched to measured arm moment) reduces motor torque load and current draw; lightweight `100 cm` ACP strips may operate directly without one.
- **Support Bearing *(OPTIONAL)*:** Optional depending on the weight, length, and nature/stiffness of the barrier material. If radial/cantilever bending loads risk stressing the wiper gearbox shaft, carry the arm on an external pillow block (`UCP204`) or bicycle hub rather than loading the gearbox bearings directly.
- **Speed & Optional Reduction:** Automotive wiper motors typically spin tens of RPM; free-run speed of this unit is **OPEN**. Target `90°` gate travel time is **`3–5 s`**. If `PWM_MIN` still swings the arm faster than $\approx 2\text{ s}$, add a `4–6:1` chain or belt reduction (and relocate limit switches to the arm shaft).
- **Required Electrical Isolation:** Bench testing measured `0.8 Ω` between Terminal `5` (`E`, White/black) and the metal motor housing ([`MOTOR_DIAGNOSIS.md`](MOTOR_DIAGNOSIS.md)). Because the BTS7960 reverses polarity—driving Terminal `5` to `+12 V` while closing—the casing, gearbox, and any connected metal structure can sit at `+12 V`. **Mount the motor with insulating bushings or a non-conductive plate**, keep it isolated from battery negative and Nano `GND`, and verify shaft-to-frame isolation with a multimeter.
- **Soft Edge & Enclosure:** Fit a rubber or foam strip along the bottom edge of the ACP arm. Electronics require an IP-rated enclosure with ventilation or heatsinking suitable for dusty/warm service bays.

---

## 4. Engineering Decision Log

| Decision | Reason | Alternatives Considered |
|---|---|---|
| **Salvaged wiper motor + worm gearbox** | Low cost, high torque, mechanically self-locking without power | Hobby servos (insufficient torque), bespoke DC gearmotor (higher cost) |
| **BTS7960 H-bridge** | `43 A` peak capacity, PWM speed control, inexpensive and widely available | Relay bridge, `VNH2SP30`, `MD13S`/`MD20A`, `VNH5019` |
| **PWM soft start & learned-travel creep** | Full `12 V` switching swings a `100 cm` arm too violently; ramping protects gears & arm | Hard on/off relay switching |
| **LM2596 `5.0 V` buck for logic only** | Efficient regulation from `12 V`; unsuitable for motor current ($\approx 3\text{ A}$ max) | Linear `7805` / Nano `VIN` (thermal dissipation/burnout risk) |
| **Dedicated `AMS1117-3.3` for RC522** | Nano `3V3` pin (`50 mA` max) is weak and unreliable on clone boards | Nano onboard `3V3` output |
| **`1 kΩ / 2 kΩ` resistive dividers on RC522 inputs** | Protects `3.3 V` RC522 pins (`RST`, `SDA`, `MOSI`, `SCK`) from `5 V` Nano outputs | Active bidirectional level-shifter module |
| **NC limit switches & NC obstruction input** | A broken or unplugged wire fails safe (`HIGH` = stop/obstructed) | `NO` contacts (fail dangerous into hard stops) |
| **Firmware-controlled `R_EN` / `L_EN` + `10 kΩ` pull-downs** | Lets firmware hard-disable the bridge and prevents float movement during reset/WDT | Tying enables permanently to `5 V` |
| **`15 A` fuse (upgraded from `10 A`)** | Start/stall inrush of a wiper motor can trip `10 A`; software timeouts protect motor | Oversized fuse alone (does not protect windings on stall) |
| **Star ground at battery `(-)`** | Prevents high motor currents from lifting Nano/RFID logic ground | Daisy-chained grounds |
| **EEPROM Master-Card Learn Mode** | Add/remove up to 50 RFID tags in the field without reflashing firmware | Hardcoded UID arrays in `.ino` |
| **Keep arm at `100 cm` (Scope: 1 Dec 2026)** | Avoids `8–10:1` gearbox reduction, heavy counterweight, and arm stiffening required at `200 cm` | `200 cm` extended arm (evaluated and rejected for now) |
| **Replace damaged BTS7960 with BTS7960-class unit** | Preserves PWM speed control, soft start, and existing wiring | 2-channel relay module (evaluated and rejected for now) |

### Rejected / Deferred Alternatives
- **2-Channel Relay Driver (Evaluated, Rejected for Now):** Can reverse polarity (`Relay A` = open, `Relay B` = close, both off = brake/stop), but provides no PWM speed control or soft start—driving the wiper motor at full `12 V` unless a `4–6:1` reduction is added—and requires `30 A` relays with snubbing to resist contact arcing. Remains a fallback option if paired with mechanical reduction and limit switches wired in series with the relay coils.
- **Other Considered H-Bridges:** `VNH2SP30` ($\approx 30\text{ A}$ peak), Cytron `MD13S`/`MD20A` (`DIR` + `PWM`), and Pololu `VNH5019`. **Do not use** `L298N`, `L293D`, `TB6612`, `DRV8833`, or `DRV8871` (`1–3 A` ratings will fail on a wiper motor).

### Prototype vs. Production Readiness
Feasible as a bench/field prototype in roughly **2–4 weeks** at an estimated component cost of **\$40–\$90** *(estimate)*. Production deployment additionally requires an IP-rated ventilated enclosure, UPS/battery charging + low-voltage cutoff, a physical manual arm release, and cryptographically secure cards (`DESFire` / server-backed auth rather than cloneable MIFARE Classic UID checks).

