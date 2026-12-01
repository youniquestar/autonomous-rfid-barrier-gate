# Changelog, Revision History & Incident Log

---

## Revision Timeline

| Revision | Date | Summary |
|---|---|---|
| **Rev 0** | Original spec | Arduino Nano, BTS7960, `12 V` motor, RC522, LM2596, `2 × V-156-1C25` switches (**NO** contacts), `10 A` fuse, `R_EN`/`L_EN` tied directly to `5 V`, RC522 powered by Nano `3V3` with direct `5 V` SPI/RST lines, LEDs & buzzer not yet wired in early spec; firmware used blocking `softStart` and hardcoded 4-byte UID array at `9600` baud. |
| **Design Review** | — | Identified **7 must-fix items**: missing LED/buzzer pins, `5 V` logic overstress on `3.3 V` RC522 data pins, weak Nano `3V3` rail, dangerous `NO` limit contacts, undersized `10 A` fuse, missing obstruction sensor and manual release, and missing supply/driver input protection. |
| **Rev 2 + Firmware `v1.0`** | `2026-11-30` / `2026-12-01` | Full hardware/wiring redesign resolving all review items plus **v1.0 non-blocking firmware**: 5-state machine, EEPROM Master + 50 cards (4/7-byte UIDs), learn mode, learned-travel creep, `2 s` WDT, `NC` limits (swapped to `D2=Closed`, `D3=Open`) + `100 nF` noise caps, `NC` obstruction input (`A0`), firmware-driven `R_EN`/`L_EN` (`A1`/`A2`) + `10 kΩ` pull-downs, `AMS1117-3.3` + `1 kΩ / 2 kΩ` SPI dividers, `2N2222` buzzer stage, `15 A` fuse + `SMBJ15A` TVS + reverse-polarity protection + `1000 µF` cap + `5 V` crowbar/polyfuse. |
| **Scope Decision** | `2026-12-01` | Confirmed barrier arm stays at **`100 cm`** and damaged BTS7960 will be replaced with a BTS7960-class H-bridge. Evaluated and rejected `200 cm` arm and 2-channel relay driver for now. |
| **Motor Diagnosis** | `2026-12-01` | Recorded Toyota `85110-48080` / DENSO `159200-5542` `200 Ω` workshop resistance baseline (correcting earlier `"85110-48070"` photo reading as unverified against label) and confirmed **Toyota Layout A** (`1=+1` light green, `2=B` black, `3=S` blue, `4=+2` red, `5=E` white/black). Powered motor test and BTS7960 replacement still pending. |
| **Repository Restructure & Rename** | `2026-12-01` | Renamed repository `rfid-barrier-gate` $\rightarrow$ **`autonomous-rfid-barrier-gate`**, moved sketch to `firmware/rfid_barrier_gate/rfid_barrier_gate.ino`, updated `platformio.ini` to `115200` baud, and created structured `/docs/` documentation. |

---

## Incident: BTS7960 Module Damaged

* **Observation:** Burn mark on the BTS7960 module adjacent to the signal header and logic chips.
* **Root Cause *(Owner's Analysis)*:** The LM2596 buck converter potentiometer was not adjusted down to `5.0 V` prior to connecting it to BTS7960 `VCC`. An unadjusted module can output close to full input voltage (`~12 V`), subjecting the `5 V` logic stage to overvoltage.
* **Corrective Actions:**
  1. Replace the damaged BTS7960 module (verify replacement per [`COMMISSIONING_AND_TESTING.md`](COMMISSIONING_AND_TESTING.md#2-verifying-a-replacement-bts7960-module)).
  2. Test all other devices that shared the `5 V` rail (Nano, RC522, LEDs, buzzer, sensors) and verify the LM2596 still regulates stably.
* **Preventive Measures (**RECOMMENDED**):**
  - Pre-set and physically mark the LM2596 adjustment pot **under no load** before connecting anything.
  - Add a removable jumper/link on the `5 V` output, plus a **`5.6 V` zener or `SMAJ5.0A` crowbar diode** across `5 V`/`GND` and a **`500 mA` series polyfuse** (or consider a fixed `5 V` regulator).
  - Power up in stages: buck converter only $\rightarrow$ Nano $\rightarrow$ BTS7960 logic $\rightarrow$ `12 V` motor rail.
* **Damaged Module Status:** Owner performed continuity/response checks on signal pins, though specific test results were not recorded.

---

## Superseded Rev 0 Content Removed / Replaced

To keep the repository aligned with **Hardware Rev 2** and **Firmware `v1.0`**, the following conflicting `rev 0` artifacts were removed or replaced:

1. **Legacy Sketch (`rfid_barrier_gate/rfid_barrier_gate.ino`):** Replaced blocking `softStart()` and hardcoded 4-byte `AUTHORIZED_UIDS` (`9600` baud) with `v1.0` (`firmware/rfid_barrier_gate/rfid_barrier_gate.ino`, `115200` baud).
2. **NO Limit Switch Wiring & Swapped Pins:** Replaced old `NO` wiring (`D2 = Open 90°`, `D3 = Closed 0°`) with fail-safe `NC` wiring (`D2 = Closed 0°`, `D3 = Open 90°`) + `100 nF` noise caps.
3. **Permanent 5 V BTS7960 Enables & Swapped PWM Pins:** Replaced `L_EN`/`R_EN` tied to `5 V` and `LPWM=D5 / RPWM=D6` with firmware-driven `R_EN=A1`, `L_EN=A2`, `RPWM=D5` (Open), `LPWM=D6` (Close), and `4 × 10 kΩ` pull-downs.
4. **Unsafe RC522 Power & 5 V SPI Signals:** Replaced direct Nano `3V3` power and direct `5 V` SPI/RST lines with `AMS1117-3.3` + `4 × (1 kΩ / 2 kΩ)` voltage dividers.
5. **Direct Pin D8 Buzzer & 10 A Fuse:** Replaced direct `D8` drive and `10 A` fuse with a `2N2222 + 1 kΩ` driver and `15 A` fuse + TVS/reverse-polarity/crowbar protection.
6. **Unverified Rev 0 Claims:** Removed the `Status: Production Ready` badge, generic `5840-31ZY` motor torque figures, `1.2 kg` hollow-box ACP calculations (replaced with actual `100 cm × 5 cm` solid yellow ACP specs and `< 0.5 kg` unweighed estimate), unverified Naira/USD BOM pricing table, and 80 cm pipe layout claims.
