# Autonomous Barrier Gate with RFID Access Control

[![Platform: Arduino Nano](https://img.shields.io/badge/Platform-Arduino%20Nano%20(ATmega328P)-00979D.svg?logo=arduino&logoColor=white)](https://www.arduino.cc/)
[![Driver: BTS7960 43A](https://img.shields.io/badge/Motor%20Driver-BTS7960%2043A%20H--Bridge-red.svg)]()
[![Actuator: Toyota/DENSO Wiper Motor](https://img.shields.io/badge/Actuator-12V%20Toyota%2FDenso%20Wiper%20Motor-blue.svg)]()
[![RFID: MFRC522 13.56MHz](https://img.shields.io/badge/RFID-MFRC522%20(3.3V%20SPI)-blue.svg)]()
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Status: Rev 2 Prototype — Untested](https://img.shields.io/badge/Status-Rev%202%20Prototype%20(Untested)-orange.svg)]()

> **Project Status (1 December 2026):** **Hardware revision `rev 2` / Firmware `v1.0`** — firmware [`firmware/rfid_barrier_gate/rfid_barrier_gate.ino`](firmware/rfid_barrier_gate/rfid_barrier_gate.ino) has been written, **not yet compiled or tested on hardware**. The Toyota/DENSO wiper motor terminal layout (Layout A) is confirmed, while low- and high-speed powered bench tests remain pending, and the damaged BTS7960 driver is awaiting replacement.

A low-cost, mechanically durable, and electrically fail-safe automated RFID barrier gate for regulating vehicular and pedestrian access in automotive service bays, smart residential perimeters, and robotics laboratories.

A **100 cm aluminium-composite-panel (ACP)** arm is driven by a salvaged **12 V Toyota/DENSO windshield wiper motor** (`85110-48080` / `159200-5542`) through a **BTS7960 H-bridge**. An **Arduino Nano** authenticates 13.56 MHz RFID cards with an **RC522** module (using EEPROM-backed on-device Master Card learning), monitors arm position via two **normally-closed (NC) fail-safe limit switches**, watches an **NC obstruction sensor**, and signals operating state via green/red LEDs and a transistor-driven buzzer.

---

## ⚠️ Safety Notices & Known Limitations

> **READ BEFORE POWERING OR DEPLOYING:**
> 1. **Crush / Impact Hazard & Obstruction Protection:** An automated arm closing on a person or vehicle is a real physical hazard. Install and bench-test the NC obstruction sensor before enabling the gate for use, and fit a **manual release or disengage mechanism** (the wiper motor's worm gearbox is self-locking without power).
> 2. **Never Disable Obstruction Safety in Service:** Keep `#define USE_OBSTRUCTION 1`. Set it to `0` **only** during bench tests with the barrier arm removed.
> 3. **Motor Casing Live at +12 V During Reverse:** Bench measurements confirmed `0.8 Ω` between the motor ground wire (Terminal 5, `E`) and the metal housing. When reversing direction, the BTS7960 H-bridge drives that terminal to `+12 V` — **electrically isolate the motor housing/gearbox** using insulating bushings or a non-conductive mounting plate.
> 4. **Mandatory Logic Rail Check:** Set the LM2596 buck converter to **exactly 5.0 V with a multimeter under no load** before connecting the Nano or BTS7960 `VCC` (an unadjusted converter previously damaged the rev 0/1 BTS7960 module; see [Changelog & Incident Log](docs/CHANGELOG.md)).
> 5. **Prototype & Untested State:** Firmware `v1.0` has not yet been compiled or run on hardware; motor RPM, torque, current draw, and reverse behaviour are **OPEN / unmeasured**.
> 6. **Access Security Scope:** UID-only MIFARE Classic cards can be cloned. This system is suitable for service bays or laboratories, **not** high-security residential perimeters.
> 7. **Old Nano Bootloader Warning:** Clones with the old bootloader can enter a boot loop on watchdog reset; if observed, set `USE_WATCHDOG` to `0` or flash the current bootloader.

---

## 🏗️ System Architecture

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

* **Power Path:** Protected 12 V battery supply (`15 A` fuse, reverse-polarity protection, `SMBJ15A` TVS) feeds the BTS7960 motor bus (`B+`/`B-` with `1000 µF / 25 V` decoupling) and the LM2596 buck converter (`5.0 V` logic rail). An `AMS1117-3.3` regulator steps `5 V` down to `3.3 V` for the RC522.
* **Signal Path:** The Nano communicates with the RC522 over hardware SPI through `1 kΩ / 2 kΩ` resistive dividers on `5 V -> 3.3 V` inputs, controls BTS7960 `RPWM`/`LPWM`/`R_EN`/`L_EN` (each with `10 kΩ` pull-downs), reads two NC limit switches (`INPUT_PULLUP` + `100 nF` noise caps) and an NC obstruction sensor, and drives status LEDs and a `2N2222`-switched buzzer.
* **Mechanical Path:** The wiper motor's self-locking worm gearbox drives the `100 cm` ACP arm directly or via linkage; a counterweight and external support bearing are **optional** depending on the weight, length, and nature of the barrier material (see [`DESIGN_METHODOLOGY.md`](docs/DESIGN_METHODOLOGY.md)).

---

## ✨ Key Features (`v1.0`)

- **Non-blocking 5-State Machine (`millis()`):** `ST_CLOSED`, `ST_OPENING`, `ST_OPEN`, `ST_CLOSING`, and `ST_FAULT` with 2 s AVR watchdog (`avr/wdt`).
- **Fail-Safe Normally-Closed Inputs:** Broken wires on limit switches (`D2`, `D3`) or the obstruction sensor (`A0`) read `HIGH` and trigger an immediate safe stop or reopen.
- **Controlled Motor Drive:** Firmware-switched enables (`A1`, `A2`), soft start/stop PWM ramping (`PWM_MIN` to `PWM_CRUISE`), `400 ms` direction-reversal dead-time, and learned-travel creep deceleration after `80 %` of learned full-travel time.
- **On-Device Master Card Management (No PC Needed):** First card tapped after upload (or `FACTORY_RESET`) becomes Master; stores up to **50 cards** (4-byte and 7-byte UIDs) in Nano EEPROM.
- **Health & Fault Recovery:** `10 s` RC522 register health polling with automatic SPI re-init, `LIMIT_RELEASE` (`2.5 s`) and `TRAVEL_TIMEOUT` (`15 s`) guards, optional BTS7960 `IS` current-sense stall detection (`A3`), and Master-card fault reset + slow homing.

---

## 🚀 Quick Start

### 1. Hardware & Wiring First
Before powering anything, complete the wiring and no-load `5.0 V` LM2596 adjustment in [**Wiring & Pinout Reference**](docs/WIRING.md) and the pre-power checks in [**Commissioning & Testing**](docs/COMMISSIONING_AND_TESTING.md).

### 2. Required Library & Compilation
- **IDE:** Arduino IDE (open [`firmware/rfid_barrier_gate/rfid_barrier_gate.ino`](firmware/rfid_barrier_gate/rfid_barrier_gate.ino) — folder name matches sketch name) or PlatformIO ([`platformio.ini`](platformio.ini)).
- **Library:** Install **`MFRC522`** by *GithubCommunity* via **Arduino Library Manager** (`SPI`, `EEPROM`, and `avr/wdt` are built into the AVR core).
- **Serial Monitor:** **`115200` baud**.

### 3. Compile-Time Options ([`rfid_barrier_gate.ino`](firmware/rfid_barrier_gate/rfid_barrier_gate.ino))

| Option | Default | Meaning |
|---|---|---|
| `DEBUG_SERIAL` | `1` | Enable `115200` baud serial diagnostic logging |
| `USE_OBSTRUCTION` | `1` | Set to `0` **only** for bench tests with the arm removed |
| `OBSTRUCT_ACTIVE_LEVEL` | `HIGH` | Pin level indicating blocked (`HIGH` for NC + `INPUT_PULLUP`) |
| `USE_CURRENT_SENSE` | `0` | BTS7960 `IS`-pin (`A3`) stall detection; requires `STALL_ADC` calibration |
| `STALL_ADC` | `600` | Placeholder `0–1023` ADC stall threshold (calibrate before enabling) |
| `USE_WATCHDOG` | `1` | 2 s hardware watchdog (`WDTO_2S`) |
| `FACTORY_RESET` | `0` | Set to `1` for **one** upload to wipe Master + card EEPROM, then set back to `0` |

### 4. First Run (Master Card & Card Enrolment)
1. Upload the sketch (**disconnect 12 V / buck `5 V` rail while USB is plugged in**).
2. Open Serial Monitor at **115200 baud**.
3. Tap the first card — it becomes the **Master Card** (3 long beeps).
4. Tap **Master** while `CLOSED` or `OPEN` to enter **Learn Mode** (both LEDs solid, 10 s window):
   - Tap an unknown card $\rightarrow$ **added** (2 short beeps).
   - Tap a stored card $\rightarrow$ **removed** (1 long beep).
   - Tap **Master** again (or wait 10 s) $\rightarrow$ exit Learn Mode (1 long beep).
5. Tap any stored card to open the gate; it auto-closes after `8000 ms` with pre-close warning beeps.

---

## 📁 Repository Structure & Documentation

```
autonomous-rfid-barrier-gate/
├── README.md
├── LICENSE
├── .gitignore
├── platformio.ini
├── firmware/
│   └── rfid_barrier_gate/
│       └── rfid_barrier_gate.ino
└── docs/
    ├── BILL_OF_MATERIALS.md
    ├── CHANGELOG.md
    ├── COMMISSIONING_AND_TESTING.md
    ├── DESIGN_METHODOLOGY.md
    ├── KNOWN_ISSUES_AND_OPEN_ITEMS.md
    ├── MOTOR_DIAGNOSIS.md
    ├── OPERATION.md
    └── WIRING.md
```

| Document | Contents |
|---|---|
| [**`docs/WIRING.md`**](docs/WIRING.md) | Rev 2 power distribution, Nano pin map, BTS7960, RC522 level dividers, NC limits & obstruction sensor, 2N2222 buzzer, grounding rules |
| [**`docs/BILL_OF_MATERIALS.md`**](docs/BILL_OF_MATERIALS.md) | Confirmed owner BOM (`OPEN` items marked) and rev 2 **RECOMMENDED** protection, regulation, and mechanical additions |
| [**`docs/DESIGN_METHODOLOGY.md`**](docs/DESIGN_METHODOLOGY.md) | Requirements `R1–R7`, mechanical design & isolation rules, decision log, rejected alternatives (relay, 200 cm arm) |
| [**`docs/OPERATION.md`**](docs/OPERATION.md) | `stateDiagram-v2` state machine, motor ramping/creep, tunable constants, EEPROM layout, LED/buzzer codes, faults |
| [**`docs/COMMISSIONING_AND_TESTING.md`**](docs/COMMISSIONING_AND_TESTING.md) | Pre-power checklist, BTS7960 diode/bulb tests + bench sketch, 5 A fused motor check, tuning, 13-case test matrix |
| [**`docs/MOTOR_DIAGNOSIS.md`**](docs/MOTOR_DIAGNOSIS.md) | Appendix A: Toyota `85110-48080` / DENSO `159200-5542` ID, 5-pin Layout A confirmation, `200 Ω` baseline, casing isolation |
| [**`docs/CHANGELOG.md`**](docs/CHANGELOG.md) | Rev 0 $\rightarrow$ Rev 2 history, 7 review fixes, BTS7960 overvoltage incident, and list of superseded rev 0 content |
| [**`docs/KNOWN_ISSUES_AND_OPEN_ITEMS.md`**](docs/KNOWN_ISSUES_AND_OPEN_ITEMS.md) | Known risks/limitations and the 10 tracked open action items |

---

## 📜 License

Open source under the [MIT License](LICENSE).
