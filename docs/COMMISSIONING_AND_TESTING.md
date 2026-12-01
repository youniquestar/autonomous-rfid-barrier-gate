# Commissioning & Test Plan (Hardware Rev 2)

> **Important:** Firmware `v1.0` has **not yet been compiled or tested on hardware**, and the wiper motor has **not yet undergone powered testing**. Complete Sections 1–4 before running the full functional test matrix in Section 5.

---

## 1. Before First Power-Up (Mandatory Checklist)

- [ ] **LM2596 output set to `5.0 V` with no load connected**, potentiometer marked.
- [ ] **RC522 `3.3V` supply pin** (`AMS1117-3.3` output) measures **`3.3 V`** (not `5 V`).
- [ ] **No continuity** between the `12 V` bus and the `5 V` rail.
- [ ] **Ground continuity** verified across all `GND` points (star-ground block, Nano, BTS7960, AMS1117, RC522, limit switches, sensor, LEDs, `2N2222`).
- [ ] **`15 A` fuse** fitted and battery polarity verified before connection.
- [ ] **Motor casing electrically isolated** — confirm motor housing/gearbox/shaft have **no continuity** to battery negative or Nano ground (since Terminal `5` is bonded to the motor case at `0.8 Ω`).
- [ ] **Limit switches verified unpowered/logic-only:** idle (`NC` closed to `GND`) inputs read `LOW`; pressed switches read `HIGH`; unplugging a limit wire reads `HIGH`.

---

## 2. Verifying a Replacement BTS7960 Module

1. **Unpowered Diode Mode:**
   - `B+` to `B-`: high impedance or slowly rising (not a dead short).
   - `B-` to `M+` and `B-` to `M-`: $\approx 0.4\text{--}0.6\text{ V}$ one polarity, `OL` reversed.
   - `M+` and `M-` to `B+`: same diode drop behaviour.
   - No dead short from `VCC`, `RPWM`, `LPWM`, `R_EN`, or `L_EN` to `GND`.
2. **Logic-Only Power (`5 V` Only, No `12 V`):**
   - Supply `5.0 V` to `VCC` and `GND` only; confirm idle draw is a few milliamperes with zero heating.
3. **12 V Bulb Load Bench Test (Disconnect `12 V` While Uploading):**
   - Connect a `12 V` automotive bulb (`5–21 W`) across `M+` / `M-` using a `5 A` inline fuse on the `12 V` feed, and upload this minimal bench sketch:

```cpp
void setup() {
  pinMode(A1, OUTPUT); pinMode(A2, OUTPUT);
  pinMode(5, OUTPUT);  pinMode(6, OUTPUT);
  digitalWrite(A1, HIGH); digitalWrite(A2, HIGH); // enables
}
void loop() {
  analogWrite(6, 0); analogWrite(5, 120); delay(3000); // forward
  analogWrite(5, 0); delay(1000);                      // stop
  analogWrite(6, 120); delay(3000);                    // reverse
  analogWrite(6, 0); delay(1000);
}
```

   - **Expected result:** bulb glows steadily with `M+` positive (forward), glows with `M+` negative (reverse), and is completely dark (`0 V`) during each `1 s` stop interval.

---

## 3. Checking the Wiper Motor Before Connecting to the BTS7960

Toyota **Layout A** is confirmed ([`MOTOR_DIAGNOSIS.md`](MOTOR_DIAGNOSIS.md#a5-conclusion-confirmed-terminal-configuration)): Terminal `5` = Ground (`E`), Terminal `1` = Low speed (`+1`), Terminal `4` = High speed (`+2`, Red), Terminals `2` & `3` = Parking circuit (`B`, `S`). Because wire colours other than Red (`T4`) were read from photographs, perform this short **`5 A` fused** bench check before wiring the BTS7960:

1. Disconnect the motor from all other circuits and secure it firmly on a workbench; keep hands, clothing, and tools clear of the output shaft.
2. Connect a **`5 A` inline fuse** on the `12 V` battery positive test lead.
3. Connect battery negative `(-)` to **Terminal `5` (white with black markings)**.
4. Briefly touch battery positive `(+)` for about **`1 s`** to **Terminal `1` (light green)**, then to **Terminal `4` (red)**.
   - **Expected:** Terminal `1` (`+1`) must spin the output shaft **noticeably slower** than Terminal `4` (`+2`).
5. **Do not connect** Terminals `2` or `3` (black, blue); leave them insulated.
6. If Terminal `1` does not run slower than Terminal `4`, recheck the physical wire colours against the **moulded connector numbers** before wiring the BTS7960.
7. Disconnect immediately if excessive heating, smoke, or abnormal noise occurs.
8. Record the observed speeds and measured current draw in this document / [`KNOWN_ISSUES_AND_OPEN_ITEMS.md`](KNOWN_ISSUES_AND_OPEN_ITEMS.md).

---

## 4. Mechanical and PWM Tuning

1. **Free-Run RPM Check:** Run the motor at `12 V` unloaded (no arm attached) and count output shaft rotations in `10 s` to determine free-run RPM.
2. **Arm Tuning *(and Optional Counterweight)*:** With the `100 cm` arm mounted (plus optional counterweight and support bearing if needed for the arm's weight, length, and material), tune `PWM_MIN`, `PWM_CRUISE`, and `PWM_CREEP` for a **`3–5 s`, `90°` stroke**.
   - Measure **both open and close directions**, as reverse brush timing can produce slightly different speed/torque ([`MOTOR_DIAGNOSIS.md`](MOTOR_DIAGNOSIS.md#a7-consequences-for-this-project)).
   - If even `PWM_MIN` turns the arm faster than $\approx 2\text{ s}$, add a `4–6:1` chain or belt reduction (relocating limit switches to the arm shaft).
3. **Current Measurement:** Measure normal running current and peak inrush/stall current with a clamp meter; retain the `15 A` main supply fuse.

---

## 5. Functional Test Matrix *(To Be Completed by Owner)*

| # | Test | Expected Behaviour | Result |
|---|---|---|---|
| `1` | First card tapped becomes Master | `3` long beeps; Master saved in EEPROM | |
| `2` | Add a card in Learn Mode | `2` short beeps | |
| `3` | Stored card opens gate | Gate opens smoothly, stops cleanly at Open Limit (`D3`) | |
| `4` | Unknown card presented | `3` fast beeps, no motor movement | |
| `5` | Auto-close sequence | `3` warning beeps (`1.5 s`), then closes with `1 s` periodic beep | |
| `6` | Obstruction while closing | Immediate stop and reopen (`reverseToOpen()`) | |
| `7` | Obstruction while open | Gate stays open and `AUTO_CLOSE_MS` timer restarts | |
| `8` | Unplug either limit switch wire | Enters `ST_FAULT` (`F_LIMITS`), motor off | |
| `9` | Power loss mid-travel, then power on | `4` homing warning beeps (`2 s`), then slow close at `PWM_CREEP` | |
| `10` | Mechanically block arm (stall) | Stops on `TRAVEL_TIMEOUT` (`15 s`) or `F_STALL` (if `USE_CURRENT_SENSE = 1`) | |
| `11` | Remove a card in Learn Mode | `1` long beep; card subsequently denied (`3` fast beeps) | |
| `12` | Tap Master Card while in `ST_FAULT` | Clears fault and re-homes gate (`homeGate()`) | |
| `13` | Endurance: `100` open/close cycles | No overheating, missed limits, or unexpected faults | |
