# Firmware Architecture & Modes of Operation (`v1.0`)

**Firmware File:** [`firmware/rfid_barrier_gate/rfid_barrier_gate.ino`](../firmware/rfid_barrier_gate/rfid_barrier_gate.ino)  
**Dependencies:** `SPI`, `MFRC522` (*GithubCommunity*, via Library Manager), `EEPROM`, `avr/wdt`  
**Serial Monitor:** `115200` baud  
**Status:** Written (`v1.0`), **not yet compiled or tested on hardware**.

---

## 1. Finite State Machine

The firmware executes a non-blocking `millis()`-driven main loop across five states (`ST_CLOSED`, `ST_OPENING`, `ST_OPEN`, `ST_CLOSING`, `ST_FAULT`):

```mermaid
stateDiagram-v2
  [*] --> Boot
  Boot --> CLOSED: closed limit hit
  Boot --> OPEN: open limit hit
  Boot --> CLOSING: position unknown, slow close after warning
  Boot --> FAULT: both limits hit
  CLOSED --> OPENING: valid card
  OPENING --> OPEN: open limit
  OPEN --> CLOSING: auto-close timer and beam clear
  CLOSING --> CLOSED: closed limit
  CLOSING --> OPENING: obstruction, stall or valid card
  OPENING --> FAULT: timeout, limit fault or stall
  CLOSING --> FAULT: timeout or limit fault
  FAULT --> Boot: master card
```

---

## 2. Motor Control & Learned-Travel Creep

- **Hardware-Gated Enables:** `R_EN` (`A1`) and `L_EN` (`A2`) are driven `HIGH` only while moving; stops cut both PWM and enable lines.
- **Soft Start / Stop:** PWM duty starts at `PWM_MIN` (`60`) to overcome static friction and ramps toward target speed by `RAMP_STEP` (`3`) every `RAMP_MS` (`10 ms`).
- **Direction Reversal Guard:** Reversing command direction ramps current PWM down to `0` and waits `REVERSE_PAUSE` (`400 ms`) before driving the opposite direction (unless interrupted by `motorStopNow()` on emergency/obstruction reversal).
- **Learned-Travel Creep:** On the first uninterrupted full open and full close after each power-up (`travelFromLimit && !slowMode`), cruise speed (`PWM_CRUISE`) runs end-to-end and records `travelOpenMs` / `travelCloseMs`. Subsequent full travels decelerate to `PWM_CREEP` (`70`) after reaching `CREEP_PERCENT` (`80 %`) of the learned time. Partial moves and homing always run at `PWM_CREEP`.

---

## 3. Tunable Parameters (Defaults)

All values below are starting points and **must be tuned on the real motor** ([`COMMISSIONING_AND_TESTING.md`](COMMISSIONING_AND_TESTING.md)):

| Constant | Default | Description |
|---|---|---|
| `PWM_MIN` | `60` | Minimum PWM duty (`0–255`) that reliably turns the motor |
| `PWM_CRUISE` | `110` | Normal full-travel cruise duty (`0–255`) |
| `PWM_CREEP` | `70` | End-of-travel deceleration, partial moves, and homing duty |
| `RAMP_STEP` / `RAMP_MS` | `3` / `10 ms` | Soft-start / soft-stop slew rate |
| `REVERSE_PAUSE` | `400 ms` | Dead time before reversing direction after ramp-down |
| `AUTO_CLOSE_MS` | `8000 ms` | Time gate remains `OPEN` before closing countdown starts |
| `CLOSE_WARN_MS` | `1500 ms` | Pre-close acoustic warning pause before arm begins descending |
| `TRAVEL_TIMEOUT` | `15000 ms` | Maximum allowed duration for a single open/close stroke |
| `LIMIT_RELEASE` | `2500 ms` | Starting limit switch must release within this window after motion begins |
| `OBSTRUCT_FILTER` | `30 ms` | Minimum continuous active duration to validate an obstruction |
| `LEARN_TIMEOUT` | `10000 ms` | Inactivity timeout for Master Card Learn Mode |
| `SAME_CARD_MS` | `1500 ms` | Debounce window suppressing repeated reads of the same card |
| `CREEP_PERCENT` | `80` | Percentage of learned full-travel duration before switching to `PWM_CREEP` |

---

## 4. Startup, Normal Access & Card Management

### Startup & Homing (`setup()` / `homeGate()`)
1. Sets all motor, LED, and buzzer pins `LOW` immediately, initializes SPI and RC522 (`RxGain_max`), flashes both LEDs + short buzzer chime (`120 ms`), and enables the `2 s` watchdog (`USE_WATCHDOG = 1`).
2. Evaluates limit switches:
   - Only `PIN_LIM_CLOSED` hit $\rightarrow$ enters `ST_CLOSED`.
   - Only `PIN_LIM_OPEN` hit $\rightarrow$ enters `ST_OPEN`.
   - Both limits hit $\rightarrow$ enters `ST_FAULT` (`F_LIMITS`).
   - Neither hit (unknown position) $\rightarrow$ emits 4 homing warning beeps (`2 s` delay), then closes slowly at `PWM_CREEP` with obstruction sensing active.

### Normal Operating Cycle
- **`ST_CLOSED`:** Stored card $\rightarrow$ 1 short beep, enters `ST_OPENING`. Unknown card $\rightarrow$ 3 fast beeps, stays closed.
- **`ST_OPENING`:** Runs to `PIN_LIM_OPEN` (cruise then creep), then enters `ST_OPEN`.
- **`ST_OPEN`:** Waits `AUTO_CLOSE_MS` (`8000 ms`). Tapping a stored card or blocking the obstruction sensor resets the timer (`stateSince = now`), holding the gate open.
- **`ST_CLOSING`:** Pauses for `CLOSE_WARN_MS` (`1500 ms`) with 3 warning beeps, then closes with a periodic `80 ms` beep every `1 s`. Tapping a stored card, triggering the obstruction sensor, or detecting a stall reverses immediately to `ST_OPENING`.

### Master Card & Learn Mode (`EEPROM`)
- **First Card = Master:** The very first card tapped after a fresh upload (or `#define FACTORY_RESET 1`) is saved as the Master Card (3 long beeps).
- **Learn Mode:** Tap the Master Card while in `ST_CLOSED` or `ST_OPEN` to enter Learn Mode (`10 s` window, both LEDs solid):
  - Tap an **unknown** card $\rightarrow$ added to EEPROM (2 short beeps; up to `MAX_CARDS = 50`).
  - Tap a **stored** card $\rightarrow$ removed from EEPROM (1 long beep).
  - EEPROM full $\rightarrow$ 6 fast beeps.
  - Tap **Master** again (or wait `10 s`) $\rightarrow$ exit Learn Mode (1 long beep).
- **Supported UIDs:** 4-byte and 7-byte UIDs (`10`-byte UIDs are rejected).

#### EEPROM Memory Map

| Byte Address | Content |
|---|---|
| `0` | Magic byte `0xA5` (indicates valid Master Card initialized) |
| `1–8` | Master Card `CardId` struct (`1` byte length + `7` UID bytes) |
| `9` | Stored user card count (`0–50`) |
| `10+` | Up to 50 user `CardId` records (`8` bytes each) |

---

## 5. LED & Buzzer Patterns

| Event | Green & Red LEDs | Buzzer Pattern |
|---|---|---|
| **`ST_CLOSED`** | Red solid | — |
| **`ST_OPEN`** | Green solid | — |
| **`ST_OPENING`** | Green blinking (`250 ms` toggle) | — |
| **`ST_CLOSING`** | Red blinking (`250 ms` toggle) | One `80 ms` beep per second |
| **Learn Mode** | Both solid | 2 beeps on entry, 1 long (`400 ms`) on exit |
| **`ST_FAULT`** | Red fast blink (`120 ms` toggle) | 5 beeps immediately, then 3 beeps every `30 s` |
| **Access Granted** | *(Transitions state)* | 1 short beep (`120 ms`) |
| **Access Denied / Unsupported UID** | — | 3 fast beeps (`80 ms`) |
| **Master Card Stored** | — | 3 long beeps (`300 ms`) |
| **Card Added / Removed** | — | 2 short (`100 ms`) / 1 long (`600 ms`) |
| **Memory Full (`50` cards)** | — | 6 fast beeps (`60 ms`) |
| **Pre-Close Warning** | — | 3 beeps (`200 ms`) |
| **Obstruction Reversal** | — | 3 fast beeps (`80 ms`) |
| **Unknown-Position Homing Warning** | — | 4 beeps (`200 ms`) |

---

## 6. Fault Codes & Safety Features

| Code | Enum | Trigger Condition |
|---|---|---|
| `1` | `F_TIMEOUT` | Single stroke exceeds `TRAVEL_TIMEOUT` (`15000 ms`) |
| `2` | `F_LIMITS` | Both limit switches read `HIGH` simultaneously (e.g. broken wire), or start-side limit fails to clear within `LIMIT_RELEASE` (`2500 ms`) |
| `3` | `F_STALL` | Current-sense ADC (`A3`) exceeds `STALL_ADC` for `> 250 ms` after `700 ms` inrush blanking *(only active if `USE_CURRENT_SENSE = 1`)* |

In **`ST_FAULT`**, PWM and enable pins are forced off. Tapping the **Master Card** clears the fault and triggers `homeGate()`.

### Safety Summary
- NC limit and NC obstruction inputs treat open circuits as active faults.
- `10 s` periodic check of `MFRC522::VersionReg` re-initializes the reader on SPI/power glitches (`0x00` or `0xFF`).
- **Safety Notice:** Do not deploy without a tested obstruction sensor (`USE_OBSTRUCTION = 1`) and a physical manual arm release. MIFARE Classic UID-only authentication can be cloned and is not intended for high-security perimeters.
