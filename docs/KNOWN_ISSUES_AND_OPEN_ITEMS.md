# Known Limitations, Risks & Open Items

---

## 1. Known Limitations & Risks

1. **Firmware Not Compiled or Tested on Hardware:** `firmware/rfid_barrier_gate/rfid_barrier_gate.ino` (`v1.0`) has not yet been tested on the target hardware. Expect to tune PWM constants and verify build output against the target Arduino IDE / library setup.
2. **Motor Performance Characteristics Unknown:** Although **Toyota Layout A** is confirmed ([`MOTOR_DIAGNOSIS.md`](MOTOR_DIAGNOSIS.md)), free-run RPM, torque, running/stall current, and behaviour when driven in reverse have **not yet been measured**, and no powered bench test has been recorded (`functional/faulty` undetermined).
3. **Speed / Mechanical Reduction Risk:** Even at `PWM_MIN` (`60`), direct drive from a `12 V` wiper motor may swing the `100 cm` arm faster than the `3–5 s` target (`< ~2 s`), requiring a `4–6:1` chain/belt reduction.
4. **Casing Live at `+12 V` in Reverse:** Because Terminal `5` (`E`) measured `0.8 Ω` to the housing, reversing drives the motor case to `+12 V`. Operation without insulating motor mounts risks shorting `+12 V` through any grounded frame.
5. **Access Control Security:** UID-only MIFARE Classic cards/tags can be cloned. Adequate for service bays or labs, **not** recommended for high-security residential perimeters (use `DESFire` or server-side verification if high security is needed).
6. **RFID Read Range:** The RC522 reads at roughly `3–5 cm` (requires close tap; hands-free vehicle reading would require a `UHF` reader at `3–8 m`).
7. **Power Management Gaps:** No battery charger, solar input, low-voltage cutoff, or defined power-loss behaviour is implemented yet. Because the worm gearbox holds position without power, a physical manual release is essential.
8. **Enclosure & Thermal Environment:** IP-rated enclosure and cooling/ventilation for dusty or warm service bays are not yet specified.
9. **Old Nano Bootloader Watchdog Issue:** Clone Arduino Nanos flashing the old bootloader can get stuck in a boot loop on a `2 s` WDT reset. If this happens, set `#define USE_WATCHDOG 0` or burn the updated Optiboot bootloader.
10. **Current-Sense Stall Detection Off by Default:** `USE_CURRENT_SENSE` is `0` until `STALL_ADC` (`600` placeholder) is calibrated against measured BTS7960 `IS` voltage under real load.

---

## 2. Open Action Items

| # | Open Item | Context / Reference |
|---|---|---|
| `1` | Confirm exact **replacement BTS7960-class driver** and pass diode/logic/bulb tests | [`COMMISSIONING_AND_TESTING.md`](COMMISSIONING_AND_TESTING.md#2-verifying-a-replacement-bts7960-module) |
| `2` | Audit and confirm which **rev 2 recommended additions** are actually fitted | [`BILL_OF_MATERIALS.md`](BILL_OF_MATERIALS.md#2-rev-2-additions-recommended) |
| `3` | Perform the **`5 A` fused bench test** on terminals `1, 4, 5` (verify moulded numbers & colours) and confirm housing part number (`85110-48080` vs `85110-48070`) | [`MOTOR_DIAGNOSIS.md`](MOTOR_DIAGNOSIS.md), [`COMMISSIONING_AND_TESTING.md`](COMMISSIONING_AND_TESTING.md#3-checking-the-wiper-motor-before-connecting-to-the-bts7960) |
| `4` | Measure motor **free-run RPM, running current, peak current**, and forward/reverse symmetry; tune `PWM_MIN`, `PWM_CRUISE`, `PWM_CREEP` | [`COMMISSIONING_AND_TESTING.md`](COMMISSIONING_AND_TESTING.md#4-mechanical-and-pwm-tuning) |
| `5` | Select, install, and bench-verify **obstruction sensor** and confirm active output polarity (`OBSTRUCT_ACTIVE_LEVEL`) | [`WIRING.md`](WIRING.md#6-obstruction-sensor-a0) |
| `6` | Measure **ACP thickness and actual arm mass**; confirm whether optional **counterweight** and **support bearing** are needed based on the weight, length, and nature of the barrier material | [`DESIGN_METHODOLOGY.md`](DESIGN_METHODOLOGY.md#3-mechanical-design-notes) |
| `7` | Decide mechanical drive arrangement (direct crank, 4-bar linkage, or `4–6:1` chain/belt reduction) | [`DESIGN_METHODOLOGY.md`](DESIGN_METHODOLOGY.md#3-mechanical-design-notes) |
| `8` | Confirm battery charging / UPS, low-voltage cutoff, and physical manual arm release (battery confirmed as `12 V 7Ah` SLA) | [`BILL_OF_MATERIALS.md`](BILL_OF_MATERIALS.md) |
| `9` | Verify all `5 V`-rail hardware (**Nano, RC522, LEDs, buzzer, sensors**) survived the earlier LM2596 overvoltage incident | [`CHANGELOG.md`](CHANGELOG.md#incident-bts7960-module-damaged) |
| `10` | Execute and record results for all **13 cases in the Functional Test Matrix** | [`COMMISSIONING_AND_TESTING.md`](COMMISSIONING_AND_TESTING.md#5-functional-test-matrix-to-be-completed-by-owner) |
