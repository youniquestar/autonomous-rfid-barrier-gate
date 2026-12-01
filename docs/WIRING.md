# Wiring & Electrical Design (Hardware Rev 2)

> **Mandatory Safety Rule:** Always adjust the **LM2596** buck converter to **exactly `5.0 V`** using a multimeter **with nothing connected to its output** before wiring the Arduino Nano or BTS7960 `VCC`. See [`CHANGELOG.md`](CHANGELOG.md#incident-bts7960-module-damaged).

---

## 1. Power Distribution

| From | To |
|---|---|
| **Battery (+)** | `15 A` inline fuse $\rightarrow$ reverse-polarity protection (`P-MOSFET`, `30 A+` diode, or keyed connector) $\rightarrow$ `SMBJ15A` TVS across supply $\rightarrow$ **`+12 V` distribution block** |
| **Battery (-)** | **`GND` distribution block** (star ground) |
| **`+12 V` block** | BTS7960 `[B+]` and LM2596 `[IN+]` |
| **`GND` block** | BTS7960 `[B-]` (own short, thick `2.5 mm²` / `14 AWG` wire) and LM2596 `[IN-]` |
| **`1000 µF / 25 V` bulk capacitor** | Connected directly across BTS7960 `B+` and `B-` module terminals |
| **LM2596 `[OUT+]`** | **`5 V` rail** *(RECOMMENDED: add `500 mA` series polyfuse + `5.6 V` zener or `SMAJ5.0A` crowbar across `5 V` and `GND`)* |
| **LM2596 `[OUT-]`** | **`Logic GND` rail** |
| **`5 V` rail** | Nano `[5V]`, BTS7960 `[VCC]`, AMS1117 `[IN]`, obstruction sensor `+`, buzzer `+` |
| **`Logic GND` rail** | Nano `GND`, BTS7960 `[GND]`, AMS1117 `GND`, RC522 `GND`, both limit `COM` pins, obstruction sensor `-`, LED cathodes, `2N2222` emitter |

---

## 2. Toyota / DENSO Wiper Motor (`85110-48080` / `159200-5542`)

Terminal functions follow the **Toyota Layout A** configuration confirmed by the owner ([`MOTOR_DIAGNOSIS.md`](MOTOR_DIAGNOSIS.md#a5-conclusion-confirmed-terminal-configuration)):

| From (Motor 5-Terminal Connector) | To | Wire Colour | Notes |
|---|---|---|---|
| **Terminal `5` (`E` — Ground)** | BTS7960 **`[M-]`** | White with black markings | Provisional from photos — verify against moulded terminal `5` |
| **Terminal `1` (`+1` — Low-speed input)** | BTS7960 **`[M+]`** | Light green | Provisional from photos — verify against moulded terminal `1` |
| **Terminal `2` (`B` — Park battery supply)** | *Unconnected* | Black | Insulate separately |
| **Terminal `3` (`S` — Park signal)** | *Unconnected* | Blue | Insulate separately |
| **Terminal `4` (`+2` — High-speed input)** | *Unconnected* | Red *(owner-confirmed)* | Insulate separately |

- **Why Low Speed (`+1`)?** Low speed delivers higher torque and slower arm travel; high speed (`+2`) is left disconnected.
- **Direction Check:** Swap `[M+]` and `[M-]` if the barrier arm moves in the wrong direction during commissioning.
- **Required Casing Isolation:** Terminal `5` (`E`) measured `0.8 Ω` to the metal motor housing. Because the BTS7960 drives `[M-]` to `+12 V` in reverse, the motor casing, gearbox, and any conductive bracketry can become live at `+12 V`. **Mount the motor on insulating bushings or a non-conductive plate** isolated from battery negative and Arduino ground.

---

## 3. BTS7960 Driver to Arduino Nano

| BTS7960 Pin | Nano Pin / Rail | Signal / Note |
|---|---|---|
| `VCC` | `5 V` rail | Regulated `5.0 V` from LM2596 |
| `GND` | `Logic GND` | Logic reference |
| `RPWM` | **`D5`** | PWM Open |
| `LPWM` | **`D6`** | PWM Close |
| `R_EN` | **`A1`** | Firmware-controlled enable (replaces rev 0 hardwire to `5 V`) |
| `L_EN` | **`A2`** | Firmware-controlled enable (replaces rev 0 hardwire to `5 V`) |
| `R_IS` + `L_IS` (tied together) | **`A3`** | Optional current sense (`USE_CURRENT_SENSE = 0` by default until calibrated) |
| `RPWM`, `LPWM`, `R_EN`, `L_EN` | `GND` via `10 kΩ` each | **4 × `10 kΩ` pull-downs** keep the driver disabled while the Nano boots or resets |

---

## 4. RC522 RFID Reader to Arduino Nano (`3.3 V` Level Shifting)

The RC522 is strictly a **`3.3 V` device**. Do **not** power it from the Nano `3V3` pin (weak `50 mA` limit, unreliable on clones), and do **not** drive its inputs directly from `5 V` Nano pins.

| RC522 Pin | Connection | Note |
|---|---|---|
| `3.3V` | **AMS1117-3.3** output | Dedicated `3.3 V` regulator fed from the `5 V` rail |
| `GND` | `Logic GND` | Common ground |
| `RST` | **`D9`** via voltage divider | `5 V -> ~3.3 V` |
| `SDA` (`SS`) | **`D10`** via voltage divider | `5 V -> ~3.3 V` |
| `MOSI` | **`D11`** via voltage divider | `5 V -> ~3.3 V` |
| `MISO` | **`D12`** direct | RC522 `3.3 V` output meets Nano `HIGH` threshold |
| `SCK` | **`D13`** via voltage divider | `5 V -> ~3.3 V` |
| `IRQ` | *Unconnected* | Polling mode used in firmware |

**Voltage Divider Wiring (× 4 on `D9`, `D10`, `D11`, `D13`):**
`Nano Pin` $\longrightarrow$ **`1 kΩ`** $\longrightarrow$ `RC522 Pin` $\longrightarrow$ **`2 kΩ`** $\longrightarrow$ `GND` ($\approx 3.33\text{ V}$).

---

## 5. Limit Switches (Normally-Closed Fail-Safe Wiring)

Both limit switches (`V-156-1C25`) use internal pull-ups (`INPUT_PULLUP`). Under NC wiring, idle (unpressed) holds the pin `LOW`, while **actuated OR a broken wire reads `HIGH`**, which firmware treats as "limit hit" so a severed wire halts the gate rather than crashing into the end stop. *(Rev 0 used NO contacts, which fail dangerous.)*

| Switch | `COM` | `NC` | `NO` | Noise Filtering |
|---|---|---|---|---|
| **Closed Position (`0°`, horizontal)** | `GND` | **`D2`** | *Unconnected* | `100 nF` ceramic cap from `D2` to `GND` |
| **Open Position (`90°`, vertical)** | `GND` | **`D3`** | *Unconnected* | `100 nF` ceramic cap from `D3` to `GND` |

---

## 6. Obstruction Sensor (`A0`)

- **Type:** IR beam or inductive loop with a **normally-closed (`NC`) fail-safe output**.
- **Wiring:** Powered from `5 V` rail and `Logic GND`; NC signal wired to **`A0`** (`INPUT_PULLUP`).
- **Fail-Safe Behaviour:** A broken wire or blocked beam reads `HIGH` (`OBSTRUCT_ACTIVE_LEVEL = HIGH`), holding the gate open or reversing it if closing.
- **NPN Alternative:** If using an NPN sensor that pulls `LOW` when blocked, change `#define OBSTRUCT_ACTIVE_LEVEL LOW` in [`rfid_barrier_gate.ino`](../firmware/rfid_barrier_gate/rfid_barrier_gate.ino).

---

## 7. LEDs and Active Buzzer (`2N2222` Driver)

| Part | Wiring |
|---|---|
| **Green LED** | **`D4`** $\rightarrow$ `220 Ω` resistor $\rightarrow$ LED anode (`+`); cathode (`-`) $\rightarrow$ `GND` |
| **Red LED** | **`D7`** $\rightarrow$ `220 Ω` resistor $\rightarrow$ LED anode (`+`); cathode (`-`) $\rightarrow$ `GND` |
| **Active Buzzer (`5 V`)** | **`D8`** $\rightarrow$ `1 kΩ` resistor $\rightarrow$ **`2N2222` base**; emitter $\rightarrow$ `GND`; collector $\rightarrow$ buzzer (`-`); buzzer (`+`) $\rightarrow$ **`5 V` rail** |

---

## 8. Complete Arduino Nano Pin Map

| Nano Pin | Function | Interface / Hardware Note |
|---|---|---|
| `D0` / `D1` | USB Serial (`115200` baud) | Reserved for programming & debug logging |
| `D2` | Limit switch — Closed (`0°`) | `NC` to `D2`, `COM` to `GND`, `100 nF` to `GND`, `INPUT_PULLUP` |
| `D3` | Limit switch — Open (`90°`) | `NC` to `D3`, `COM` to `GND`, `100 nF` to `GND`, `INPUT_PULLUP` |
| `D4` | Green status LED | Via `220 Ω` resistor to `GND` |
| `D5` | BTS7960 `RPWM` (Open) | `10 kΩ` pull-down to `GND` |
| `D6` | BTS7960 `LPWM` (Close) | `10 kΩ` pull-down to `GND` |
| `D7` | Red status LED | Via `220 Ω` resistor to `GND` |
| `D8` | Active buzzer driver | Via `1 kΩ` to `2N2222` base |
| `D9` | RC522 `RST` | Via `1 kΩ / 2 kΩ` divider (`5 V -> 3.3 V`) |
| `D10` | RC522 `SDA` (`SS`) | Via `1 kΩ / 2 kΩ` divider (`5 V -> 3.3 V`) |
| `D11` | RC522 `MOSI` | Via `1 kΩ / 2 kΩ` divider (`5 V -> 3.3 V`) |
| `D12` | RC522 `MISO` | Direct `3.3 V` input to Nano |
| `D13` | RC522 `SCK` | Via `1 kΩ / 2 kΩ` divider (`5 V -> 3.3 V`) |
| `A0` | Obstruction sensor | `NC` fail-safe output, `INPUT_PULLUP` |
| `A1` | BTS7960 `R_EN` | `10 kΩ` pull-down to `GND` |
| `A2` | BTS7960 `L_EN` | `10 kΩ` pull-down to `GND` |
| `A3` | BTS7960 `IS` (`R_IS` + `L_IS`) | Optional stall current sense (`USE_CURRENT_SENSE = 0` default) |

---

## 9. Grounding & Supply Rules

1. **Star Ground at Battery Negative:** High-current motor return current must flow directly between BTS7960 `[B-]` and the battery negative terminal — never through the Arduino Nano's ground traces.
2. **Never Backfeed USB Against the `5 V` Rail:** Do **not** connect USB to a PC while the LM2596 feeds the Nano `5V` pin. Disconnect one supply first.
3. **Mutually Exclusive PWM:** Never drive `RPWM` and `LPWM` high simultaneously (enforced in firmware).
