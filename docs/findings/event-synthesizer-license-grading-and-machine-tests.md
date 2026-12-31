---
schema: monograph.findings.v1
slug: event-synthesizer-license-grading-and-machine-tests
title: Event Synthesizer, license grading, and Machine Tests
kind: mechanics
status: evidenced
basis: [source, build-diff]
builds: [japan-arcade, usa-arcade, japan-sim, europe-arcade, europe-sim, usa-sim]
order: 90
---

# Event Synthesizer, license grading, and Machine Tests

Gran Turismo 2's three non-championship career pillars—the Event Synthesizer (`FREERACE` and
`FREECHAMP`), the 60-test License Center (`LIS`, `LIA`, `LIB`, `LIC`, `LJA`, `LJB`), and the
three Machine Tests (`G400`, `G1000`, `GMAX`)—share `OVL4_GTMENU`'s session dispatcher and
`OVL0_RACE`'s test-timing engine yet operate under distinct rules, record layouts, and regional
thresholds. Code-level inspection across all six retail discs exposes six concrete mechanics:
an Event Synthesizer matchmaker that ranks cars by `300,000 * mass / power^2`, unconditionally
filters out every race-modified opponent (`racing_flag = 0`), shifts difficulty windows 20 to 80
slots *faster* than the player's car, and double-counts the boundary slot when clamping at index
`0`; a 39-track random course table whose entry `7` misspells Apricot Hill (`"new_parmaS"`) as
`"new_paramaS"`, missing `find_course_index()` and falling back to course index `0` on `1/39`
(`2.56%`) of rolls; Machine Tests that bypass the career-day counter (`stats[16]++`) and write
three 164-byte ranking tables immediately ahead of Player 1's Garage; a five-tier License grading
and Kid/mercy-pass state machine (`rank 0..4`) where an unpassed test's N-th attempt under the
hidden fourth time target grants full license eligibility; a two-byte base-100 record-time
encoding capped at `2m55.99s`; and a stop-zone validator whose speed gate widens by **50%** on
European PAL discs (`GT2_SPEED_TIME_LIMIT = 1707` vs `1138` on NTSC).

## Summary of findings

| Subsystem | Key mechanism or defect | Quantitative impact / contract | Scope |
| --- | --- | --- | --- |
| Event Synthesizer matchmaking | `battle_compute_car_sort_key()` ranks by `300,000 * mass / power^2`; `GTMenuConfigureBattleMenu()` hardcodes `racing_flag = 0` | Race-modified opponents are always excluded; Easy / Normal / Hard shift `-20 / -50 / -80` slots faster (`30 / 30 / 40` pool) and clamp player cap to `power + 5 PS` | All 6 discs |
| Random `"none"` course fallback | Entry `7` of `g_gtmenu_random_course_names_and_license_formats` stores `"new_paramaS"` (`0xAD436BB2`) instead of `"new_parmaS"` (`0x7EB5CA9F`) | `1/39` (`2.56%`) chance per `"none"` roll misses `find_course_index()` and silently loads course index `0`; reverse entry `27` (`"new_parmaS_rev"`) is spelled correctly | All 6 discs |
| Machine Tests (`G400`/`G1000`/`GMAX`) | `GTMenuGetGEventIndex()` maps to race modes `7`/`8`/`9` with `event_index = -1` and skips `stats[16]++` in `GTMenuRunAndDispatchSession()` | Zero career days elapsed; ranking tables occupy `g_race_block_base + 14984..15475`, directly abutting Player 1's Garage at `+15476` | All 6 discs |
| 5-tier License & Kid/mercy-pass FSM | `race_update_license_test_rank()` grades `0` fail, `1` Kid/mercy (`attempts >= testSetup[48]`), `2` Bronze, `3` Silver, `4` Gold | `race_license_group_all_passed()` accepts any `rank != 0` (including mercy pass `1`); `race_hud_draw_finish_results()` previews `"GET KIDS PRIZE!"` when `attempts + 1 == testSetup[48]` | All 6 discs |
| Packed 2-byte target-time format | `race_decode_record_time_ms()` decodes `packed[0] = 100 * M + S` (`u8`) and `packed[1]` hundredths (`* 10 ms`) at `testSetup + 38` | `10 ms` resolution, strict `<` test, hard upper ceiling `2m55.99s` (`175,990 ms`) from `255 = 2 * 100 + 55` | All 6 discs |
| Stop-zone interpolation & PAL delta | `car_check_test_failure_and_stop_zone()` checks 4-wheel range, `surface_type < 2`, and `speed < GT2_SPEED_TIME_LIMIT` | NTSC stop gate `1138` (`1.00 km/h`), PAL stop gate `1707` (`1.50 km/h`, **+50% wider**); sub-tick penalty `speed * scale / GT2_SPEED_TIME_LIMIT` (`scale = 100` NTSC, `120` PAL) | NTSC vs PAL |

## Event Synthesizer matchmaking, random course table, and the 1/39 Apricot Hill typo

Event Synthesizer events are recognized in `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`
by `GTMenuIsFreeRaceOrChampionship()`, which compares the first eight characters against
`"FREERACE"` and the first nine against `"FREECHAMP"`. `GTMenuGetFreeRaceIndex()` then maps
`"FREERACE01"` -> `0`, `"FREERACE02"` -> `1`, `"FREERACE03"` -> `2`, and any other matching code
(including `"FREECHAMP0501"`) -> `3`. When `GTMenuRunAndDispatchSession()`
(`src/OVL1_TITLE/race/menu_car_parts.cpp`) launches one of these four events, it runs
`GTMenuBuildEventList()` to populate the series grid, configures `GTBattleMenu` with the two-short
window pair from `g_gtmenu_free_race_battle_params[index]` (`src/OVL4_GTMENU/gtmenu_state_accessor.c`),
executes the full opponent-ranking menu, and passes the resulting candidate pool into
`GTMenuBuildEventSessionConfig()` with `flags = 1`.

```math
v1
battle_key: key(P, m) = min(floor(frac(300000 * m, P^2)), 65534)
pool_size: max_candidates = limit - offset
name_hash_step: h_{k+1} = ((h_k << 6) | (h_k >> 26)) + c_k
record_time_ms: T_ms = 60000 * floor(frac(b_0, 100)) + 1000 * (b_0 % 100) + 10 * b_1
stop_zone_lo: z_min = (target * 10) << 16
stop_zone_hi: z_max = (target * 10 + length) << 16
stop_finish_ms: t_finish = floor(frac(t_elapsed + floor(frac(v * scale, GT2_SPEED_TIME_LIMIT)), 3)) - t_start
```

### Quadratic power-to-weight ranking excludes race-modified AI and shifts difficulty windows faster

During `GTBattleMenu::on_update()` (`src/OVL4_GTMENU/gt_battle_menu.cpp`), `battle_step_load()`
(`src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`) iterates over every car row in
`override_table_directory`, runs `buildCarSettingsFromRecord()` and `compute_car_max_power()`,
extracts the car's racing-modification flag from part-table 5 (`table_lookup_row(5, settings[14])[14] != 0`),
and computes `battle_compute_car_sort_key(dyno[0], spec.mass_kg)`. Because `power` enters the
denominator *squared* (`300,000 * mass_kg / power^2`, defaulting to `35,001` if `power == 0` and
clamping to `0xFFFE`), **smaller sort keys represent faster cars**. `battle_step_prepare()` builds
an ascending sorted index array `work->slots[0..total_steps-1]` with the fastest cars at index `0`.

`battle_step_finalize(work, res_a, res_b, limit, offset)` locates the first index `pos` whose key
exceeds the player's key, shifts `pos -= offset` (clamping to `[0, total_steps - 1]`), and scans
**downward** (`i = pos; i >= 0; i--`) toward even smaller (faster) keys until it collects
`max = limit - offset` matching entries. Three structural quirks fall out of this implementation:

1. **Unconditional exclusion of race-modified AI:** `GTMenuConfigureBattleMenu()`
   (`src/OVL4_GTMENU/gt_battle_menu.cpp`) reads the player's current garage power (`& 0x3FFF`) and
   weight (`& 0x1FFF`), but sets `g_battle_res_a.racing_flag = 0` unconditionally. Inside
   `battle_step_finalize()`, `flag = req->racing_flag != 0` is therefore always `0`, so the filter
   `!(work->entries[index].flags & 1)` rejects every race-modified vehicle in the database even
   when the player enters in a full race car.
2. **Faster-shifted windows with boundary duplication:** Across the four entries of
   `g_gtmenu_free_race_battle_params`, `FREERACE01` shifts `20` slots faster (`limit = 50, offset = 20`,
   `max = 30`), `FREERACE02` shifts `50` slots faster (`limit = 80, offset = 50`, `max = 30`), and
   both `FREERACE03` and `FREECHAMP0501` shift `80` slots faster (`limit = 120, offset = 80`,
   `max = 40`). Whenever a high-powered player car lands close to index `0` and the downward pass
   reaches `i == 0` before collecting `max` cars, the fallback loop scans upward starting at
   `i = pos` instead of `pos + 1`, inserting `work->slots[pos]` into `res_b->slots` a second time
   whenever `slots[pos]` passes the non-racing filter.
3. **With-replacement opponent draws and dynamic power cap:** `GTMenuBuildEventSessionConfig()`
   invokes `GTMenuBuildRandomCarEntry()` six times against that pool, drawing
   `list->models[next_seeded_random(seed) % count % count]` (a redundant double modulo) and
   retrying until `is_car_available_in_current_region(car_id) == 1`. It then sets
   `setup->power_limit = (garage_entry->flags & 0x3FFF) + 5`, capping the synthesized grid
   dynamically at five PS above the player's current car.

*Constructed worked trace:* comparing `battle_compute_car_sort_key()` values and candidate windows
across the four Event Synthesizer entries:

| Event code | `GTMenuGetFreeRaceIndex()` | `(limit, offset)` | Pool cap `max = limit - offset` | Starting shift `pos - offset` | Sample `key` (`150 PS, 1000 kg`) | Sample `key` (`500 PS, 1000 kg`) |
| --- | ---: | --- | ---: | ---: | ---: | ---: |
| `FREERACE01` | `0` | `(50, 20)` | `30` non-racing cars | `-20` slots (faster) | `13,333` | `1,200` |
| `FREERACE02` | `1` | `(80, 50)` | `30` non-racing cars | `-50` slots (faster) | `13,333` | `1,200` |
| `FREERACE03` | `2` | `(120, 80)` | `40` non-racing cars | `-80` slots (faster) | `13,333` | `1,200` |
| `FREECHAMP0501` | `3` | `(120, 80)` | `40` non-racing cars | `-80` slots (faster) | `13,333` | `1,200` |

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `GTMenuIsFreeRaceOrChampionship()`, `GTMenuGetFreeRaceIndex()`, `src/OVL4_GTMENU/gtmenu_state_accessor.c`, `g_gtmenu_free_race_battle_params`, `src/OVL4_GTMENU/gt_battle_menu.cpp`, `GTMenuConfigureBattleMenu()`, `GTMenuGetBattleModelList()`, `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`, `battle_work_init()`, `battle_step_load()`, `battle_step_prepare()`, `battle_step_finalize()`, `battle_compute_car_sort_key()`, `src/OVL1_TITLE/race/menu_car_parts.cpp`, `GTMenuRunAndDispatchSession()`, `GTMenuBuildEventSessionConfig()`, `GTMenuBuildRandomCarEntry()`.

### Entry 7 of the 39-track random table misspells Apricot Hill and falls back to course index 0

Whenever an event row's course string in the packed event directory equals `"none"`, both
`GTMenuBuildEventList()` (`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`) and
`GTMenuBuildEventSessionConfig()` (`src/OVL1_TITLE/race/menu_car_parts.cpp`) call
`GTMenuPickRandomEventFallbackName(&state)`. That routine walks the NULL-terminated prefix of
`g_gtmenu_random_course_names_and_license_formats[46]`—39 course strings at indices `0..38`,
followed by a `NULL` terminator at index `39` and the six license format strings
(`"LIS%02d"`..`"LJB%02d"`) at indices `40..45`—and returns entry
`next_seeded_random(state) % 39`.

At index `7`, the string table contains `s_gtmenu_course_name_new_parama_s[] = "new_paramaS"`,
inserting a stray `'a'` into Apricot Hill Speedway's internal course identifier `"new_parmaS"`
(index `27`, its reverse layout, is spelled correctly as `"new_parmaS_rev"`). Both callers convert
the chosen string via `compute_name_key()` (`src/RESIDENT/render/debug_text_and_gpu_utils.c`),
which rotates the 32-bit accumulator left by 6 bits before adding each ASCII byte:

| Table index | Literal string | Exact `compute_name_key()` hash | `find_course_index()` result |
| ---: | --- | --- | --- |
| `7` (retail typo) | `"new_paramaS"` | `0xAD436BB2` | Misses every entry in `g_course_table` -> returns `0` |
| Expected forward | `"new_parmaS"` | `0x7EB5CA9F` | Matches Apricot Hill Speedway |
| `27` (reverse) | `"new_parmaS_rev"` | `0xA101EF80` | Matches Apricot Hill Reverse |

When `set_session_course_by_name()` -> `set_session_course_by_key()`
(`src/RESIDENT/save/save_records_and_garage.c`) passes `0xAD436BB2` into `find_course_index()`
(`src/RESIDENT/car/resident_car_settings.c`), the linear scan over `g_course_table` finds no
matching `entry->id` and executes its fallback `return 0;`. Consequently, `1/39` (`2.56%`) of all
Event Synthesizer random track rolls silently substitute course index `0` instead of Apricot Hill
Speedway.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `GTMenuBuildEventList()`, `GTMenuPickRandomEventFallbackName()`, `g_gtmenu_random_course_names_and_license_formats`, `s_gtmenu_course_name_new_parama_s`, `src/OVL1_TITLE/race/menu_car_parts.cpp`, `GTMenuBuildEventSessionConfig()`, `src/RESIDENT/render/debug_text_and_gpu_utils.c`, `compute_name_key()`, `src/RESIDENT/save/save_records_and_garage.c`, `set_session_course_by_name()`, `set_session_course_by_key()`, `src/RESIDENT/car/resident_car_settings.c`, `find_course_index()`, `get_course_entry()`.

## Machine Tests (`G400`, `G1000`, `GMAX`) and save-block adjacency

Machine Tests enter through `GTMenuGetGEventIndex()` (`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`),
which maps `"G400"` (0–400 m) -> `7`, `"G1000"` (0–1000 m) -> `8`, and `"GMAX"` (Max Speed) -> `9`.
Inside `GTMenuRunAndDispatchSession()` (`src/OVL1_TITLE/race/menu_car_parts.cpp`), the dispatch
branch for `GTMenuGetGEventIndex(name) >= 0` calls `GTMenuBuildGEventSessionConfig(name, mode)`
and **omits `stats[16]++`** (`GTMenuCareerStatBlock.total_days` at `g_race_block_base + 0xF8`),
unlike both the License branch (`GTMenuHasLEventPrefix`) and normal/Event Synthesizer races. Running
any number of Machine Tests therefore advances zero career days and never rotates the 600-day used
car dealership cycle.

```memory-map
v1
title "Save-snapshot adjacency of Machine Test rankings, License banks, and Player 1 Garage"
caption "Offsets relative to g_race_block_base (31,900 B *GAME snapshot). The three 164-byte Machine Test ranking tables (+0x3A88..+0x3C73) terminate immediately before Player 1's Garage header at +0x3C74."
region 0x00B8..0x0218 label="GTMenuCareerStatBlock (352 B)" note="+0xF8 = total_days (skipped by G400/G1000/GMAX)" fill=light
region 0x1418..0x3A88 label="License records: 6 classes x 10 tests x 164 B (9,840 B)" note="Per-test rank (+1), attempts (+2), and ranking slots" fill=white
region 0x3A88..0x3B2C label="G400 0-400m ranking table (164 B)" note="mode 7 -> g_race_block_base + 14984" fill=solid
region 0x3B2C..0x3BD0 label="G1000 0-1000m ranking table (164 B)" note="mode 8 -> g_race_block_base + 15148" fill=solid
region 0x3BD0..0x3C74 label="GMAX Max Speed ranking table (164 B)" note="mode 9 -> g_race_block_base + 15312 (0 B before Garage)" fill=solid
region 0x3C74..0x7C9C label="Player 1 Home Garage (16,424 B)" note="current_index + 100 x 164 B GarageEntry" fill=light
marker at=0x00F8 label="total_days (+0xF8)"
marker at=0x3C74 label="P1 Garage (+15476)"
```

`GTMenuBuildGEventSessionConfig()` sets `setup->event_index = -1` (excluding Machine Tests from
GT Mode completion accounting), forces single-car mode (`setup->count = 1`, `setup->kind[2] = mode`),
hydrates the player's currently selected garage car, and binds the session's leaderboard buffer at
`g_race_block_base + 0xC6C0` to the matching 164-byte ranking slice: `+14984` (`G400`), `+15148`
(`G1000`), or `+15312` (`GMAX`). Because `15312 + 164 = 15476` (`0x3C74`), the final byte of the
`GMAX` table sits directly against Player 1's Garage header—the physical layout that enabled the
unbounded ranking-slot overflow fixed on late-December discs (`GT2_BOUNDED_RANKING_SLOTS`).

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `GTMenuGetGEventIndex()`, `src/OVL1_TITLE/race/menu_car_parts.cpp`, `GTMenuRunAndDispatchSession()`, `GTMenuBuildGEventSessionConfig()`, `src/OVL4_GTMENU/gtmenu_hooks_internal.h`.

## Five-tier License grading, Kid/mercy-pass FSM, and 2-byte time decoding

License tests span six classes (`0 = LIS` Super, `1 = LIA` International A, `2 = LIB` International
B, `3 = LIC` International C, `4 = LJA` Domestic A, `5 = LJB` Domestic B), each holding 10 tests
indexed `1..10` (`race_configure_license_test_session()` in
`src/OVL0_RACE/results/race_license_ui_and_result_transition.c`, mirrored on menu launch by
`GTMenuBuildLicenseTestSessionConfig()` in `src/OVL4_GTMENU/menu_name.c` and
`GTMenuPrepareLEventSession()` in `src/OVL4_GTMENU/menu_race_setup.c`). Each test's packed spec row
in `g_license_test_table_directory` places a 49-byte `testSetup` payload at byte offset `+68`:
a 38-byte `struct RaceOptions` (`include/race_ui/race_options.h`) followed immediately by five
2-byte packed time slots (`+38..+47`) and the single-byte mercy-pass attempt threshold
`testSetup[48]`.

```bytefield
v1
bytes 49 endian=little title="License testSetup payload layout (packed directory row + 68, 49 B)"
caption "Bytes +0x00..+0x25 map directly onto struct RaceOptions (38 B); +0x26..+0x2F store indexed two-byte record times decoded by race_decode_record_time_ms(); byte +0x30 sets the Kid/mercy-pass attempt gate."
field name="rolling_start / lap_count / mode / flags" offset=0x00 size=4 type="u8[4]" value="mode=2 stop, 5 lap" fill=light
field name="grip, scale, rate, catchup, wear" offset=0x04 size=32 type="u8[32]" value="RaceOptions body" fill=white
field name="target" offset=0x24 size=1 type="u8" value="stop start (x10 m)" fill=solid
field name="length" offset=0x25 size=1 type="u8" value="stop zone len (m)" fill=solid
field name="slot[0] (base)" offset=0x26 size=2 type="u8[2]" value="record + 38" fill=white
field name="slot[1] Gold" offset=0x28 size=2 type="u8[2]" value="rank = 4 target" fill=solid
field name="slot[2] Silver" offset=0x2A size=2 type="u8[2]" value="rank = 3 target" fill=light
field name="slot[3] Bronze" offset=0x2C size=2 type="u8[2]" value="rank = 2 target" fill=light
field name="slot[4] Kid/mercy" offset=0x2E size=2 type="u8[2]" value="rank = 1 target" fill=solid
field name="requiredAttempts" offset=0x30 size=1 type="u8" value="testSetup[48]" fill=solid
```

### Base-100 packed 2-byte times resolve 10 ms increments up to 2m55.99s

`race_decode_record_time_ms(unsigned char *record, int index)`
(`src/OVL0_RACE/physics/car_update_control_and_recording.c`) advances `record += 38`, reads the
two-byte pair `packed_time = times[index]`, and decodes:

`minutes = packed_time[0] / 100`, `seconds = packed_time[0] - minutes * 100`,
`time_ms = minutes * 60000 + seconds * 1000 + packed_time[1] * 10`.

Because `packed_time[0]` is an unsigned byte (`0..255`), the format splits decimal hundreds as
minutes (`0..2`) and the remaining tens/ones as seconds (`0..99`, capped at `55` when
`minutes == 2`), while `packed_time[1]` encodes hundredths of a second (`0..99` -> `0..990 ms`).
The largest strictly valid representation is `{ 255, 99 } -> 2 * 60,000 + 55 * 1,000 + 99 * 10 = 175,990 ms`
(`2:55.990`), and every license target check uses strict `<` comparison against `result->time`
(matching the target down to the exact millisecond fails to qualify for that tier).

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `race_decode_record_time_ms()`, `src/OVL0_RACE/results/race_license_ui_and_result_transition.c`, `race_load_license_test_info()`, `race_update_license_test_rank()`, `include/race_ui/race_options.h`.

### Kid/mercy pass (`rank == 1`) grants full license completion after `testSetup[48]` attempts

```mermaid
flowchart LR
%% caption: Five-tier License grading and Kid/mercy-pass state machine across race_hud_draw_finish_results() and race_update_license_test_rank().
    RUN["Finished test (mode == 1, time_ms)"] --> CMP["Strict '<' check against decoded targets 4, 3, 2, 1"]
    CMP -->|"time >= T_kid"| R0["provisional rank = 0 (Fail)"]
    CMP -->|"T_bronze <= time < T_kid"| R1["provisional rank = 1 (Kid band)"]
    CMP -->|"time < T_bronze / T_silver / T_gold"| MEDAL["rank = 2 (Bronze) / 3 (Silver) / 4 (Gold)"]
    R1 -->|"record->rank == 0"| ATT["attempts = min(attempts + 1, 255)"]
    ATT -->|"attempts < testSetup[48]"| DENY["rank reset to 0 (no pass yet)"]
    ATT -->|"attempts >= testSetup[48]"| MERCY["record->rank = 1 (Kid/mercy pass)"]
    MEDAL --> MAX["record->rank = max(record->rank, rank)"]
    MERCY --> PASS["race_license_group_all_passed(): all 10 rank != 0 -> License awarded"]
    MAX --> PASS
    MAX --> GOLD["race_license_group_all_gold(): all 10 rank >= 4 -> race_check_license_all_gold_prize()"]
```

Grading executes in two synchronized passes across `OVL0_RACE`:

1. **Finish-banner lookahead (`race_hud_draw_finish_results()` in
   `src/OVL0_RACE/hud/race_hud_countdown_results_and_gauges.c`):** Before the save block is mutated,
   the HUD inspects `record->rank` (`entry[1]`) and `record->attempts` (`entry[2]`). If
   `time < T_kid`, `entry[1] == 0`, and **`entry[2] + 1 == testSetup[48]`**, it displays the
   84×84 square trophy (`g_race_finish_square_banner`) with `RACE_HUD_KIDS_PRIZE_LABEL`
   (`"GET KIDS PRIZE!"`) tinted in bronze. Higher tiers overwrite the banner in ascending order
   (`Bronze -> Silver -> Gold`).
2. **Persistent rank update (`license_test_step_result_transition()` -> `race_update_license_test_rank()`
   in `src/OVL0_RACE/results/race_license_ui_and_result_transition.c`):** After the one-third-second
   countdown (`RACE_FPS / 3`), `race_update_license_test_rank()` evaluates `rank` across targets
   `4 -> 3 -> 2 -> 1`. When `(record->rank == 0) & (rank == 1)`, it increments `record->attempts`
   (saturating at `255`), commits `record->rank = 1` if `attempts >= testSetup[48]`, or clears
   `rank = 0` otherwise; finally `if (record->rank < rank) record->rank = rank;` guarantees
   monotonic progression. Crucially, `race_license_group_all_passed()` (and `GTMenuIsLicenseGroupComplete()`
   in `OVL4_GTMENU`) tests only `p->rank != 0` across all 10 tests, meaning a Kid/mercy pass
   (`rank == 1`) unlocks the license identically to Bronze. By contrast, `race_license_group_all_gold()`
   requires `entry->rank >= 4` across all 10 tests before invoking `race_check_license_all_gold_prize()`
   (`append_ranking_table(base + 0x3C74, base + 0xBCEC)`) to award the class prize car (`"gt-sn"`..`"gt-bn"`).

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/results/race_license_ui_and_result_transition.c`, `race_configure_license_test_session()`, `race_load_license_test_info()`, `race_license_group_all_passed()`, `race_license_group_all_gold()`, `race_update_license_test_rank()`, `race_check_license_all_gold_prize()`, `license_test_step_result_transition()`, `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `race_decode_record_time_ms()`, `src/OVL0_RACE/hud/race_hud_countdown_results_and_gauges.c`, `race_hud_draw_finish_results()`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `GTMenuIsLicenseGroupComplete()`, `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`, `GTMenuCountLicenseTestsByGrade()`, `src/OVL4_GTMENU/menu_name.c`, `GTMenuBuildLicenseTestSessionConfig()`, `src/OVL4_GTMENU/menu_race_setup.c`, `GTMenuPrepareLEventSession()`, `include/race_ui/race_options.h`.

## Stopping-zone validation and the 50% wider PAL speed gate

Braking and acceleration-stop license tests set `setup->mode = RACE_OPTIONS_TEST_STOP_ZONE` (`2`).
Every physics tick, `car_check_test_failure_and_stop_zone()`
(`src/OVL0_RACE/physics/car_update_control_and_recording.c`) enforces failure conditions and stop
completion in strict priority order:

1. **Instant disqualifications:** `CAR_PENALTY_OFF_COURSE` fails with `CAR_TEST_RESULT_OFF_COURSE`
   (`4`); `CAR_PENALTY_HARD_IMPACT` fails with `CAR_TEST_RESULT_IMPACT` (`5`).
2. **Four-wheel course-distance envelope:** `car_get_wheel_course_position_range()` projects all
   four wheel world positions along the track spline via `race_interpolate_distance_along_track()`,
   wrapping coordinates beyond `7/8` of `course_length` into negative pre-start distances, and
   returns `[min_pos, max_pos]` in Q16 meters. If `max_pos > ((setup->target * 10 + setup->length) << 16)`,
   even a single leading tire past the far line immediately triggers `CAR_TEST_RESULT_OVERSHOT` (`3`).
   If `min_pos < ((setup->target * 10) << 16)`, the car has not yet brought all four wheels inside
   the box and the check returns without concluding.
3. **Speed gate (`GT2_SPEED_TIME_LIMIT`):** The routine computes the car's octal-approximation 3D
   speed via `race_compute_speed_from_velocity()` (`max(|x|,|y|,|z|) + (mid + min) >> 2` in Q12
   m/s, where `1.0 km/h = 4096 / 3.6 = 1137.78 ≈ 1138`). Until `speed < GT2_SPEED_TIME_LIMIT`, the
   test remains live.
4. **Surface validity & sub-tick finish interpolation:** Once below `GT2_SPEED_TIME_LIMIT`,
   `car_count_wheels_on_invalid_surface()` fails the run (`CAR_TEST_RESULT_OFF_COURSE`) if any wheel
   rests on `surface_type >= 2`. Otherwise, the routine adds a proportional sub-tick penalty for the
   residual creep speed before dividing `g_race_elapsed_time` by `3`:
   `speed_time_adjustment = speed * scale / GT2_SPEED_TIME_LIMIT`, where `scale` is
   `GT2_LAP_TIME_SCALE_HALF` (`frame_interval == 1`) or `GT2_LAP_TIME_SCALE_NUM` (`frame_interval == 2`,
   the standard 30 Hz NTSC / 25 Hz PAL license cadence).

### PAL discs widen the stopping-speed threshold by 50% (1707 vs 1138)

In `include/gt2_timing.h`, European 50 Hz PAL builds (`europe/arcade`, `europe/sim`) define
`GT2_SPEED_TIME_LIMIT = 1707` instead of NTSC's `1138`, paired with `GT2_LAP_TIME_SCALE_NUM = 120`
(vs NTSC `100`) and `GT2_LAP_TIME_SCALE_HALF = 60` (vs NTSC `50`). Because one physics tick on PAL
spans `40 ms` (`120 / 3`) versus `33.33 ms` (`100 / 3`) on NTSC—a `1.20×` longer tick—scaling the
speed threshold by `1.50×` (`1707 / 1138 = 1.5000`) overshoots the frame-rate ratio by 25%,
allowing PAL players to trigger stop-zone completion while still rolling `50%` faster (`1.50 km/h`
instead of `1.00 km/h`) while also paying a proportionally smaller sub-tick penalty at identical
physical creep speeds.

*Constructed worked trace:* comparing stop-zone completion and sub-tick finish penalties at
`frame_interval = 2` (`30 Hz` NTSC vs `25 Hz` PAL) across residual rolling speeds:

| Physical speed | Q12 speed (`m/s * 4096`) | NTSC (`limit = 1138`, `scale = 100`) | PAL (`limit = 1707`, `scale = 120`) | Regional advantage |
| ---: | ---: | --- | --- | --- |
| `0.50 km/h` | `569` | Passes; `adj = 50` (`+16.67 ms`) | Passes; `adj = 40` (`+13.33 ms`) | PAL saves `3.33 ms` |
| `0.99 km/h` | `1,126` | Passes; `adj = 98` (`+32.67 ms`) | Passes; `adj = 79` (`+26.33 ms`) | PAL saves `6.33 ms` |
| `1.00 km/h` | `1,138` | **Still running** (`1138 >= 1138`) | **Passes**; `adj = 80` (`+26.67 ms`) | PAL finishes 1+ tick earlier |
| `1.49 km/h` | `1,695` | **Still running** (`1695 >= 1138`) | **Passes**; `adj = 119` (`+39.67 ms`) | PAL accepts `+50%` higher creep speed |
| `1.50 km/h` | `1,707` | Still running | Still running (`1707 >= 1707`) | Both wait for deceleration |

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `car_check_test_failure_and_stop_zone()`, `car_get_wheel_course_position_range()`, `car_count_wheels_on_invalid_surface()`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `race_compute_speed_from_velocity()`, `include/gt2_timing.h`, `GT2_SPEED_TIME_LIMIT`, `GT2_LAP_TIME_SCALE_NUM`, `GT2_LAP_TIME_SCALE_HALF`, `include/race_ui/race_options.h`.
