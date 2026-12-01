# Wiper Motor Identification & Electrical Diagnosis (Appendix A)

> **Source:** Owner's *"Technical Workshop Report — Identification, Electrical Diagnosis and Testing of a Toyota 12V Windshield Wiper Motor"* and confirmed terminal conclusion (`1 December 2026`).  
> **Motor Status:** **Layout A confirmed; powered low/high-speed functional tests still pending.** The motor has **not** yet been declared functional or faulty.

---

## A.1 Identification

| Field | Value |
|---|---|
| **Manufacturer / Motor OEM** | Toyota / **DENSO** |
| **Toyota Part Number** | **`85110-48080`** *(per Workshop Report; an earlier photo read `"85110-48070"` — verify against the physical housing label)* |
| **DENSO Reference** | **`159200-5542`** |
| **Rated Voltage** | `12 V DC` |
| **Connector** | Five-terminal connector with moulded terminal numbers `1–5` |
| **Mechanical Assembly** | Brushed DC motor, worm gearbox, internal parking mechanism, splined output shaft |
| **Vehicle Application** | Unknown / not yet confirmed |

---

## A.2 Five-Terminal Connector Mapping

| Terminal # (Moulded) | Wire Colour | Source Confidence |
|---|---|---|
| `1` | Light green | From connector photographs — verify against moulded `#1` |
| `2` | Black | From connector photographs — verify against moulded `#2` |
| `3` | Blue | From connector photographs — verify against moulded `#3` |
| **`4`** | **Red** | **Explicitly confirmed by owner** |
| `5` | White with black markings | From connector photographs — verify against moulded `#5` |

---

## A.3 Multimeter Resistance Measurements (`200 Ω` Range)

### Wire to Motor Metal Casing

| Wire | Measured Resistance to Casing |
|---|---|
| Red (`T4`) | `72.3 Ω` |
| White w/ black markings (`T5`) | **`0.8 Ω`** |
| Light green (`T1`) | `18.5 Ω` |
| Blue (`T3`) | `OL` |
| Black (`T2`) | `OL` |

### Wire-to-Wire Pairs

| Wire Pair | Measured Resistance |
|---|---|
| Red – White | `49.1 Ω` |
| Red – Light green | `65.8 Ω` |
| White – Light green | `19.4 Ω` |
| Blue – Black | **`0.8 Ω`** |
| Red – Blue, Red – Black | `OL` |
| White – Blue, White – Black | `OL` |
| Blue – Light green, Black – Light green | `OL` |

---

## A.4 Toyota Five-Terminal Conventions Researched

Toyota service manuals use at least two distinct terminal numbering layouts for 5-pin wiper motors:

| Terminal # | Layout A *(Corolla 141 Diagram)* | Layout B *(Alternate Toyota Manual)* |
|---|---|---|
| `1` | **`+1` (Low speed)** | `+S` (Park signal) |
| `2` | **`B` (Battery, park circuit)** | `B` (Battery, park circuit) |
| `3` | **`S` (Park signal)** | `+2` (High speed) |
| `4` | **`+2` (High speed)** | `E` (Ground) |
| `5` | **`E` (Ground)** | `+1` (Low speed) |

---

## A.5 Conclusion: Confirmed Terminal Configuration

Confirmed by the owner on **1 December 2026**: the **Red wire is Terminal `4`** and serves as the **high-speed (`+2`)** input. This eliminates Layout B (`E` on Terminal `4`) and confirms **Toyota Layout A**:

| Terminal # | Function | Wire Colour | Gate Connection |
|---|---|---|---|
| **`1`** | `+1` — Low-speed input | Light green | **BTS7960 `[M+]`** |
| `2` | `B` — Battery supply (parking circuit) | Black | Unconnected (insulate separately) |
| `3` | `S` — Parking-switch signal | Blue | Unconnected (insulate separately) |
| `4` | `+2` — High-speed input | Red *(confirmed)* | Unconnected (insulate separately) |
| **`5`** | `E` — Motor ground | White with black markings | **BTS7960 `[M-]`** |

---

## A.6 Agreement Check Against Bench Measurements

| Bench Observation | Consistent with Layout A? |
|---|---|
| White (`T5`) is `0.8 Ω` to metal casing | **Yes:** Terminal `5` is `E` (ground) and is bonded to the housing. |
| Blue & Black (`T3`, `T2`) are `OL` to casing and windings, and `0.8 Ω` to each other | **Yes:** `S` and `B` form the isolated internal parking switch closed in the rest position. |
| Red (`T4`) and Light green (`T1`) have measurable paths to White (`T5`) and to each other | **Yes:** Terminals `4` (`+2`) and `1` (`+1`) are the dual speed brush inputs sharing ground `E`. |
| Red (`T4`) is `72.3 Ω` to casing | **Yes:** Layout B would require a near-`0 Ω` ground reading on Terminal `4`, ruling Layout B out. |

> **Caution on `19–66 Ω` Values:** These resistances are significantly higher than a typical wiper armature winding path (normally $\le 1\ \Omega$) and can vary with shaft angle, brush/commutator oxidation, probe contact, or an internal thermal protector. The readings corroborate Layout A, but do **not** confirm healthy winding conduction under load—powered testing is still mandatory.

---

## A.7 Consequences for This Project

1. **Power Supply Exclusion (`LM2596`):** The Workshop Report confirms the `LM2596` (`~3 A` rating) cannot power or test the wiper motor without current overload, voltage sag, heating, or module damage. The motor is powered strictly from the fused `12 V` battery through the BTS7960; the `LM2596` supplies `5 V` logic only.
2. **Low-Speed Winding Selected:** Only Terminal `5` (`E` $\rightarrow$ `M-`) and Terminal `1` (`+1` low speed $\rightarrow$ `M+`) are used. High speed (`+2`) has lower torque and moves the arm too quickly.
3. **Parking Circuit Unused:** Terminals `2` (`B`) and `3` (`S`) remain disconnected and insulated; gate travel limits are enforced externally by the `0°` and `90°` `NC` switches.
4. **Casing Bonded to Terminal `5` (`E`):** When the BTS7960 reverses to close the gate, it drives `[M-]` (Terminal `5`) to **`+12 V`**. Therefore, the motor casing, gearbox, and attached conductive brackets can rise to `+12 V`—**insulating motor mounts are required**.
5. **Reverse Operation Brush Timing:** Automotive wiper motors have brush advance tuned for single-direction rotation. Reversing works on a brushed DC motor, but expect somewhat greater brush sparking and asymmetric speed/torque in reverse. Measure both directions during [`COMMISSIONING_AND_TESTING.md`](COMMISSIONING_AND_TESTING.md).

---

## A.8 Current Investigation Status

| Investigation Stage | Status |
|---|---|
| Motor & OEM identification (`85110-48080` / `159200-5542`) | Completed |
| Rated voltage (`12 V DC`) | Completed |
| Five-terminal connector identification | Completed *(from photographs)* |
| Preliminary `200 Ω` multimeter measurements | Completed |
| Terminal configuration (`Toyota Layout A`) | **Confirmed by owner** |
| `Red` = Terminal `4` = High speed (`+2`) | **Confirmed by owner** |
| Remaining wire colours (`1, 2, 3, 5`) vs moulded numbers | Provisional from photos — verify physically |
| Low-speed (`T1`) and high-speed (`T4`) `12 V` powered tests | **Pending** (perform Section 3 `5 A` fused check before connecting BTS7960) |
| Automatic parking mechanism test | **Not required** for barrier gate (`B`/`S` unused); optional |

---

## A.9 Safety Precautions for Powered Bench Tests

1. Disconnect the motor from all other circuits and clamp/mount it securely.
2. Keep hands, clothing, and loose objects clear of the output shaft and crank arm.
3. Use a `5 A` inline fuse on the positive lead for initial `1 s` touch tests and proper test leads.
4. Never connect parking terminals `2` (black) or `3` (blue) to the `12 V` battery.
5. Disconnect immediately on heating, smoke, or abnormal noise.
