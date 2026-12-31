---
schema: monograph.findings.v1
slug: garage-encoding-and-hybrid-mechanics
title: Garage encoding, hybrid car hydration, and integer dyno pipelines
kind: mechanics
status: evidenced
basis: [source, build-diff]
builds: [japan-arcade, usa-arcade, japan-sim, europe-arcade, europe-sim, usa-sim]
order: 60
---

# Garage encoding, hybrid car hydration, and integer dyno pipelines

Every car stored in Gran Turismo 2's 100-slot Home Garage or Guest Garage is a fixed 164-byte
`GarageEntry` whose inner 132-byte `CarRecord` (`CarDatabaseRecord`) references parts exclusively
by raw 16-bit global row indices into 29 packed tables. Because the resident hydration pipeline
resolves those 27 part indices through unchecked stride arithmetic, runs a 32-bit bytecode virtual
machine over the assembled spec, and never enforces Tuning Shop exclusivity rules inside
`buildCarSettingsTable()`, arbitrary cross-car "hybrid" builds work natively on unmodified retail
hardware. The same integer assembly and dyno pipeline also contains a `bonus == 255` developer
escape sentinel (`5.19x`), a 16-bit `performance_scale` wraparound past `65,535`, a `9.75x` power
cliff between `override_setting` `25` and `26`, and a Tuning Shop turbo-preview bug that silently
resets LSD settings to stock.

## Binary layouts of GarageEntry and CarRecord

The 16,424-byte garage section inside `g_race_block_base` holds a 24-byte header followed by 100
contiguous 164-byte `GarageEntry` slots (`include/game_state.h`, `include/gtmenu/gtgarage.h`,
`include/car/car_prep_entry.h`). No per-car odometer or mileage field exists anywhere in either
`GarageEntry` or `CarRecord`; Gran Turismo 2 tracks only a single global career day counter and a
per-car Q12 wash-dirt accumulator (`washDirt`).

```bytefield
v1
bytes 164 endian=little title="GarageEntry binary layout (164 B, Home and Guest Garage slot)"
caption "Each garage slot wraps a 132-byte CarRecord (offset +0x08..+0x8B) inside cached display identity, mass/drivetrain/power bitfields, 56-bit part ownership, and Q12 wash dirt; zero odometer field exists."
field name="car_id" offset=0x00 size=4 type="u32" value="5x6-bit code" fill=solid
field name="variant" offset=0x04 size=4 type="u32" value="paint / body variant" fill=light
field name="setup.id (wheel_code)" offset=0x08 size=4 type="u32" value="packed wheel/lug ID" fill=white
field name="setup.fields[0..26]" offset=0x0C size=54 type="u16[27]" value="27 global part row indices" fill=solid
field name="setup.fields[27..56]" offset=0x42 size=60 type="u16[30]" value="tuning sliders & gear ratios" fill=light
field name="setup.derived" offset=0x7E size=6 type="CarPartSettingValues" value="sel/first/color/flags/auto" fill=white
field name="setup.saved_*" offset=0x84 size=6 type="u16[3]" value="final_drive, F/R tire" fill=white
field name="model_id" offset=0x8C size=4 type="u32" value="body model index" fill=light
field name="total_cost" offset=0x90 size=4 type="u32" value="cached value Cr" fill=white
field name="weight_and_drive" offset=0x94 size=2 type="u16" value="bits 0..12 kg, 13..15 drive" fill=solid
field name="torque" offset=0x96 size=2 type="u16" value="cached peak 0.1 kgf.m" fill=white
field name="power" offset=0x98 size=2 type="u16" value="bits 0..13 PS, 14 trans, 15 RM" fill=solid
field name="part_flags[7] + pad" offset=0x9A size=8 type="u8[8]" value="56-bit owned parts + 1B align" fill=light
field name="washDirt" offset=0xA2 size=2 type="u16" value="Q12 dirt 0..3276 (no odometer)" fill=white
```

### GarageEntry packs identity, wheel codes, and display stats with zero odometer field

Vehicle identity (`car_id`, `+0x00`) encodes a 5-character base-64 alphanumeric model key in 30
bits (five 6-bit indices into `g_five_character_decode_table[64]`). Inside the embedded 132-byte
`CarRecord` (`+0x08..+0x8B`), offset `+0x00` (`setup.id`) stores the packed aftermarket wheel code
decoded by `GTMenuGetWheelFilenameKey()` (`src/OVL4_GTMENU/gtmenu_entries.c`) and masked by
`load_wheel_file_by_code()` (`& 0xFFFFE0FF`): bits `28..31` encode the wheel brand (`0..8`), bits
`16..27` pack a 3-digit wheel number, bits `13..15` encode lug/type (`0..3`), and bits `0..12` carry
the trailing character tag.

At the tail of `GarageEntry`, `gtmenu_init_car_entry()` (`src/OVL4_GTMENU/gtmenu_entries.c`) caches
two 16-bit packed display words alongside the 56-bit owned-parts bitmap (`part_flags[7]`, `+0x9A`)
and the Q12 dirt level (`washDirt`, `+0xA2`, capped at `3276` = `0.80` in Q12). In
`weight_and_drive` (`+0x94`), bits `0..12` store vehicle mass in kilograms (`0..8191`) and bits
`13..15` store the drivetrain code (`0 = FR`, `1 = FF`, `2 = 4WD`, `3 = MR`, `4 = RR`). In `power`
(`+0x98`), bits `0..13` store cached peak horsepower in PS (`0..16383`), bit `14` flags a
transmission stage below `3`, and bit `15` flags Racing Modification (`[R]`).

```bitfield
v1
word bits=32 endian=little title="Packed GarageEntry display words (weight_and_drive @ +0x94, power @ +0x98)"
caption "Low halfword (+0x94) packs mass in kg and 3-bit drivetrain class; high halfword (+0x98) packs cached PS, transmission flag, and [R] Racing Modification flag."
field name="weight_kg" bits=0..12 role="mass in kg (0..8191)" fill=light
field name="drivetrain" bits=13..15 role="layout code" fill=solid enum={0: FR, 1: FF, 2: 4WD, 3: MR, 4: RR}
field name="power_ps" bits=16..29 role="cached peak PS (0..16383)" fill=light
field name="trans_lt3" bits=30..30 role="gearbox < stage 3" fill=white enum={0: stage 3+, 1: stage < 3}
field name="race_mod" bits=31..31 role="[R] body flag" fill=solid enum={0: road, 1: racing mod}
```

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/game_state.h`, `include/gtmenu/gtgarage.h`, `include/car/car_prep_entry.h`, `src/OVL4_GTMENU/gtmenu_entries.c`, `gtmenu_init_car_entry()`, `GTMenuGetWheelFilenameKey()`, `src/RESIDENT/car/resident_car_settings.c`, `load_wheel_file_by_code()`.

## Structural mechanics of cross-car hybrids and the 32-bit spec VM

Whenever a car enters a race, dyno preview, or settings menu, `buildCarSettingsFromRecord()`
(`src/RESIDENT/car/table_hook.c`) hydrates the 132-byte `CarRecord` into a `CarPartRows` pointer
block via `PackedTable_BuildCarSettingsInput()` (`src/RESIDENT/car/packed_table.c`) and then
collapses every active part table into a flat `CarSettingsSpec` via `buildCarSettingsTable()`. Four
architectural properties make arbitrary cross-car part swaps work natively without crashes or
ownership checks.

```mermaid
flowchart TD
%% caption: Resident vehicle hydration pipeline from a 132-byte CarRecord to integer dyno curves, highlighting unchecked row indexing and unconditional NA + Turbo stacking.
    REC["CarRecord (132 B): 27 u16 global row indices + sliders + derived flags"] --> INP["PackedTable_BuildCarSettingsInput(): 52-op copy + car_settings_row_lookup_map[0..23]"]
    INP --> STRIDE["table_lookup_row() -> stride_table_get_entry(): base + stride * index (zero car_id or bounds check)"]
    STRIDE --> BUILD["buildCarSettingsTable(): applyPackedTableOperations() 32-bit bytecode VM"]
    BUILD --> STACK["Unconditional 8-stage power stack (NA + Turbo + all 6 stages) -> bonus == 255 -> 519 -> u16 performance_scale"]
    STACK --> OVR["status_flags & 1 -> scaled_override_setting = override_setting * 10"]
    OVR --> CURVE["build_engine_curve(): if (mult < 256) mult *= 10; integer torque array"]
    CURVE --> DYNO["compute_dyno_curve(): integer PS & torque display (392/10, /40141, /2864)"]
```

### Unchecked global stride-table indexing and 32-bit bytecode execution enable native hybrids

`PackedTable_BuildCarSettingsInput()` (`src/RESIDENT/car/packed_table.c`) first executes the 52
copy operations in `packed_car_settings_input_ops[53]` to transfer sliders and gear ratios, then
loops across `car_settings_row_lookup_map[0..23]` (plus the front and rear tire subtables
resolving slots `22 -> 24, 25, 26` and `23 -> 24, 25`), converting each 16-bit part slot into a
direct pointer via `table_lookup_row()` and `stride_table_get_entry()`
(`src/RESIDENT/car/stride_table.c`). `stride_table_get_entry()` computes
`table->base + table->stride * index` with zero verification that the row's owning `car_id` matches
`GarageEntry.car_id` and zero upper-bounds check against `table->count`. Any 16-bit index in
`setup.fields[0..26]`—an engine from one car, a chassis from a second, a drivetrain from a third,
and racing tires from a fourth—dereferences cleanly into a valid packed part record so long as the
index stays within that table's row count.

`buildCarSettingsTable()` then folds each resolved part record into `CarSettingsSpec` using a
compact 32-bit bytecode interpreter, `applyPackedTableOperations()` (`src/RESIDENT/car/table_hook.c`),
driven by zero-terminated operation arrays:

```bitfield
v1
word bits=32 endian=little title="Spec-assembler bytecode instruction word (applyPackedTableOperations)"
caption "Each 32-bit word encodes destination and source byte offsets, element width/array shape (0..8), and one of five arithmetic or copy opcodes."
field name="dst_offset" bits=0..9 role="dest byte offset (0..1023)" fill=light
field name="src_offset" bits=10..19 role="source byte offset (0..1023)" fill=light
field name="shape" bits=20..23 role="data layout" fill=white enum={0: 1B, 1: 2B, 2: 4B, 3: 4x1B, 4: 6x1B, 5: 8x1B, 6: 16x1B, 7: 8x2B, 8: 16x2B}
field name="opcode" bits=24..31 role="operation" fill=solid enum={0: SCALE_100, 1: SCALE_1000, 2: ADD_ARRAY, 3: ADD_SCALAR, 4: COPY}
```

Opcode `0` multiplies destination elements by `src / 100`, opcode `1` scales by `src / 1000`,
opcode `2` broadcasts a scalar source across a destination array, opcode `3` performs scalar
addition, and opcode `4` copies raw bytes via `bcopy()`. Because `buildCarSettingsTable()` iterates
over all eight multiplicative power tables unconditionally—`PORT_POLISH`, `ENGINE_BALANCE`,
`DISPLACEMENT`, `COMPUTER`, `NA_TUNING` (also applying `gTableType11AddMap`), `TURBO`,
`INTERCOOLER`, and `MUFFLER`—without checking mutual exclusion, installing both an NA Tune row and
a Turbo Kit row in `CarRecord` compounds both multipliers. The Tuning Shop exclusion between NA
Tuning and Turbo Kits lives solely in the UI write path `apply_car_part_selection()`
(`src/RESIDENT/save/save_records_and_garage.c`), never in the physics builder.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/car/packed_table.c`, `buildCarSettingsFromRecord()`, `PackedTable_BuildCarSettingsInput()`, `car_settings_row_lookup_map`, `packed_car_settings_input_ops`, `src/RESIDENT/car/stride_table.c`, `stride_table_get_entry()`, `src/RESIDENT/car/table_hook.c`, `buildCarSettingsTable()`, `applyPackedTableOperations()`, `src/RESIDENT/save/save_records_and_garage.c`, `apply_car_part_selection()`.

### Shop turbo preview corrupts LSD state by invoking CAR_TABLE_LSD on the NA slot

A copy-paste defect inside `build_car_part_refs_with_override()`
(`src/RESIDENT/save/save_records_and_garage.c`) corrupts limited-slip differential preview state
whenever a player previews a Turbo Kit in the Tuning Shop. Under `case CAR_PART_KIND_TURBO`, the
function clears the opposing NA Tuning reference (`refs->slot[20] = &parts->na_tuning[0]`) to
preview the turbo without NA stacking, then mistakenly calls
`PackedTable_ProcessPartReference(CAR_TABLE_LSD, (int)&parts->lsd[0], ...)` instead of passing
`CAR_TABLE_NA_TUNING` and `&parts->na_tuning[0]`. As a result, previewing any Turbo Kit temporarily
resets the car's LSD row to stock during spec calculation rather than re-processing the cleared NA
Tuning slot.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/save/save_records_and_garage.c`, `build_car_part_refs_with_override()`, `src/RESIDENT/car/packed_table.c`, `PackedTable_ProcessPartReference()`.

## Power-scale sentinels, wraparound, and the integer dyno pipeline

After resolving all eight power-upgrade tables, `buildCarSettingsTable()` accumulates a single
16-bit multiplier `out->performance_scale` (starting at `1000` = `1.000x`), passes any active
engine-power override through `out->scaled_override_setting`, and feeds both into
`build_engine_curve()` and `compute_dyno_curve()` (`src/RESIDENT/car/engine_curve.c`).

```math
v1
factor_normal: factor = b + 100
factor_sentinel: factor_255 = 519
scale_step: scale_next = floor(frac(scale * factor, 100))
u16_store: performance_scale = scale_final % 65536
override_low: mult_eff = (override * 10) * 10
override_high: mult_eff = override * 10
torque_scale: y_scaled = floor(frac(floor(frac(raw_torque * 392, 10)) * performance_scale, 100000))
display_torque: disp_tenths = floor(frac(y_scaled * 10, 39))
dyno_power: power_ps = floor(frac(floor(frac(floor(frac(y_scaled * 4096, 40141)) * rpm, 4096)) * 4096, 2864))
```

### Bonus sentinel 255 jumps to 5.19x, wraps u16 past 65,535, and override 26 drops power 9.75x

Three sharp discontinuities govern extreme hybrid and developer-tuned power outputs:

1. **The `bonus == 255 -> 519` developer escape sentinel (`src/RESIDENT/car/table_hook.c`):** For
   each of the eight multiplicative power tables, a non-zero byte `bonus` normally contributes a
   percentage factor of `bonus + 100` (`scale = scale * (bonus + 100) / 100`), peaking at `354`
   (`3.54x`) when `bonus == 254`. An explicit branch intercepts `bonus == 255` and substitutes `519`
   (`5.19x`), a 46.6% single-step jump above `254`.
2. **Silent `u16` `performance_scale` wraparound past `65,535`:** Although intermediate scaling runs
   in 32-bit signed integers, `buildCarSettingsTable()` stores the final product into the unsigned
   16-bit field `out->performance_scale` (`CarSettingsSpec`) without clamping. Stacking two
   `bonus == 255` stages (`1000 -> 5190 -> 26936`) with a `+150` stage (`26936 * 250 / 100 = 67340`)
   overflows `65,535` and wraps modulo `65,536` down to `1804` (`1.804x`), collapsing a theoretical
   `13,000+` PS build to `451` PS.
3. **The `override_setting` `25 -> 26` (`9.75x`) power cliff (`src/RESIDENT/car/table_hook.c`,
   `src/RESIDENT/car/engine_curve.c`):** When `CarRecord.derived.status_flags & 1` is set (the
   hybrid / special power-multiplier bit), `buildCarSettingsTable()` writes
   `out->scaled_override_setting = in->override_setting * 10`, which maps to
   `EngineCarSpec.torque_mult`. Inside `build_engine_curve()`, a legacy Q-scale normalization check
   executes `if (mult < 256) mult *= 10;`. An `override_setting` of `25` yields `250 < 256`, which
   rescales to `2500` (`2.50x`), whereas incrementing `override_setting` by one to `26` produces
   `260 >= 256`, bypassing the `* 10` rescale and delivering `0.26x`—an abrupt `9.75x` collapse in
   engine output (`624` PS down to `64` PS on the baseline curve below).

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/car/table_hook.c`, `buildCarSettingsTable()`, `src/RESIDENT/car/engine_curve.c`, `build_engine_curve()`.

### Integer dyno truncation loses 3.33 PS on stock curves and adds a +0.51% torque bias

`build_engine_curve()` converts each raw table torque point (`0.01 kgf·m` units) into scaled
Newton-meter tenths via `base = raw_torque * 392 / 10` (representing `9.80 * 4 = 39.2`), multiplies
by `performance_scale / 100000`, and applies `torque_mult / 1000`. `compute_dyno_curve()` then
extracts display torque as `y_scaled * 10 / 39`—dividing by `39` instead of `39.2002`, which
introduces a systematic `+0.51%` upward display bias—and computes metric horsepower through three
cascaded truncating integer steps: `d1 = (y_scaled << 12) / 40141`, `m1 = (d1 * rpm) >> 12`, and
`power_ps = (m1 << 12) / 2864`. Because each stage drops its remainder before the next multiply,
even a stock curve loses multiple horsepower relative to exact SI arithmetic (`PS = T_kgfm * RPM / 716.20`).

*Constructed worked trace:* evaluating `build_engine_curve()` and `compute_dyno_curve()` on a
baseline torque point of `raw_torque = 3000` (`30.00 kgf·m` at `6,000 RPM`, exact SI `251.33 PS`):

| Configuration | `performance_scale` | Effective `torque_mult` | `y_scaled` | Display torque (`0.1 kgf·m`) | `d1` | `m1` | Dyno `power_ps` | Analytical note |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| Stock (`1.000x`) | `1000` | `1000` | `1176` | `301` (`30.1`, `+0.51%`) | `119` | `174` | `248 PS` | `d1` truncates `119.9994 -> 119`; `-3.33 PS` vs SI `251.33` |
| Hybrid stacked (`4.301x`) | `4301` | `1000` | `5057` | `1296` (`129.6`) | `516` | `755` | `1079 PS` | Unchecked NA + Turbo + 6 stages compound cleanly |
| Single stage `bonus = 254` | `3540` | `1000` | `4163` | `1067` (`106.7`) | `424` | `621` | `888 PS` | Maximum ordinary `bonus + 100` (`3.54x`) |
| Single stage `bonus = 255` | `5190` | `1000` | `6103` | `1564` (`156.4`) | `622` | `911` | `1302 PS` | Developer sentinel `519` (`+414 PS` jump over `254`) |
| `u16` wrap (`255 + 255 + 150`) | `1804` (`67340 mod 65536`) | `1000` | `2121` | `543` (`54.3`) | `216` | `316` | `451 PS` | Silent 16-bit wrap collapses `67.34x` to `1.804x` |
| `override_setting = 25` | `1000` | `2500` (`250 < 256`) | `2940` | `753` (`75.3`) | `300` | `439` | `624 PS` | Below `256` threshold: `* 10` rescale triggers (`2.50x`) |
| `override_setting = 26` | `1000` | `260` (`260 >= 256`) | `305` | `78` (`7.8`) | `31` | `45` | `64 PS` | At/above `256`: rescale skipped (`0.26x`, `9.75x` cliff) |

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/car/table_hook.c`, `buildCarSettingsTable()`, `src/RESIDENT/car/engine_curve.c`, `build_engine_curve()`, `compute_dyno_curve()`, `src/RESIDENT/car/curve_interp.c`.
