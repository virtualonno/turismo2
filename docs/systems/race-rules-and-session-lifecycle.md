# Race rules, timing clock, and session lifecycle

Every race, time trial, machine test, license exam, and demo replay inside `OVL0_RACE` is
orchestrated by the `RaceMenuLoop` C++ state machine (`src/OVL0_RACE/session/race_menu_loop.cpp`,
`arcade_race_loop.cpp`, `gran_turismo_race_loop.cpp`, `quick_menu.cpp`), backed by the 1/3 ms
master clock (`race_clock_and_sector_timing.c`), lap/split and championship scoring
(`race_timing.c`, `race_session.c`), license pass/fail rules (`race_license_pages.c`,
`race_license_ui_and_result_transition.c`), and time-dilation rubber-banding
(`car_collision_and_time_scaling.c`).

## `RaceMenuLoop` computed-`goto` session lifecycle

`RaceMenuLoop::run()` drives every racing mode through 10 GNU C computed-`goto` states
(`&&s_intro` through `&&s_results`), composing `RaceViewLoop`, `PreQuickMenuIO`, and `QuickMenu`
as value members (`_vptr` at `+0x0C`):

```mermaid
flowchart LR
    INTRO["s_intro"] --> PRE["s_pre_race (PreQuickMenuIO / QuickMenu)"]
    PRE --> SETN["s_setup_normal (race_ctx_setup_cars, load course/audio)"]
    SETN --> RACEN["s_race_normal (RaceViewLoop: live race / test)"]
    RACEN --> FINN["s_finish_normal"]
    FINN --> POST["s_post_race (ArcadeRaceLoop / GranTurismoRaceLoop)"]
    POST -->|"Replay / Demo"| SETA["s_setup_alt -> s_race_alt -> s_finish_alt"]
    SETA --> POST
    POST --> RES["s_results (Standings, Points, Name Entry, Prize Car)"]
    RES -->|"Retry"| PRE
    RES -->|"Exit"| OVL["overlay_switch_to_entry -> OVL1_TITLE / OVL2_ARCADE / OVL4_GTMENU"]
```

`QuickMenu` (`src/OVL0_RACE/menus/quick_menu.cpp`) runs at 352×480i (PAL letterboxed `y = 16, h = 480`)
with 64 KiB of primitive space (borrowing `g_car_resource_workspace`) and 6 ordering-table layers
(`count = { 2, 32, 32, 280, 280, 4 }`), handling pre-race setup, in-race pause (`race_pause_menu.c`),
car settings (`race_settings_menu.c`, `race_setup_menu_and_preview.c`), and replay/retry menus. `ArcadeRaceLoop` and
`GranTurismoRaceLoop` each override only 5 of the 10 virtual `step_*` hooks; returning `0` falls
back to sticky direction `m_default_action` (`3` forward / `2` backward).

## Master 1/3 ms race clock and start/finish validation

`race_reset_clock_and_sector_timing()` (`src/OVL0_RACE/session/race_clock_and_sector_timing.c`) zeroes
`g_race_elapsed_time` (a 3,000-tick-per-second clock matching both 30 Hz NTSC at `+100` ticks and
25 Hz PAL at `+120` ticks without fractional drift, converting to milliseconds via `raw / 3`) and
resets the 4-sector × 6-car crossing tables (`sector_crossing_times[4][6]`,
`sector_crossing_car_indices[4][6]`):

- **Sub-frame crossing interpolation:** Whenever a car crosses a drag marker (`400 << 16` or
  `1000 << 16` Q16 m for Machine Tests `G400`/`G1000`), a sector split mark, or the start/finish
  line, `race_process_car_lap_and_split_crossings` interpolates exact crossing time using
  `part = (dist * tick_step) / span` (`tick_step = GT2_LAP_TIME_SCALE_NUM` = 100 NTSC / 120 PAL;
  `GT2_LAP_TIME_SCALE_HALF` = 50/60 for dormant `frame_interval == 1`) and divides
  `(g_race_elapsed_time + part) / 3` for millisecond precision.
- **Reverse-crossing protection (`CAR_FLAG_PRE_START_LAP`):** Backing across the start/finish seam
  (`old + length / 2 < pos`) sets `CAR_FLAG_PRE_START_LAP` (bit 1), subtracting 1 from adjusted lap
  in `race_get_adjusted_lap()` (`src/OVL0_RACE/session/race_progress.c`) and clearing the bit only once the
  car drives back forward across the seam — preventing phantom lap completions.
- **Point-to-point finish (`COURSE_FLAG_POINT_TO_POINT`):** Rally and point-to-point stages finish
  at the final split marker (`checkpoint == split_marks.count - 1`). All five discs after
  `japan/arcade` call `race_process_car_finish_time()` *before* resetting `car->lap_start_time = time`
  (`GT2_RECORD_BEFORE_START_RESET`).

## Lap completion, championship points, and standings

`race_handle_lap_completion()` (`src/OVL0_RACE/session/race_timing.c`) governs session completion rules:

- **Free Run / Time Trial / Practice:** Runs up to 999 laps (unless `COURSE_FLAG_POINT_TO_POINT`
  is set), recording every clean lap into `records`, updating `best_lap` when `!car->motion.hud.warning`,
  and flashing a 2-second (`GT2_TWO_SECOND_FRAMES`: 120 NTSC / 100 PAL) delta popup via
  `race_record_split_time()`.
- **Standard, Event, and Endurance races:** Finishes when `lap_number == lap_limit` (defaulting
  `0 -> 100`; `lap_limit == 99` activates timed endurance checks via `g_race_finish_check_state = 1`
  and `race_check_finish_condition()`), switches the car into post-finish AI autopilot
  (`race_apply_post_finish_driving_mode()`), starts the finish banner
  (`race_hud_start_finish_display()`), and requests victory/finish BGM
  (`race_music_request_mode_track()`).
- **Championship points (`g_race_points_by_place[8]`):** Awards `{ 8, 6, 4, 3, 2, 1 }` for 1st
  through 6th place inside `update_race_grid`; championship series ties break in favor of the lower
  car index (Player 1). `GranTurismoRaceLoop::step_post_race()` writes the completion nibble for
  only the series header (`0501`) upon finishing the final championship leg.

## License test failure, stop zones, and mechanical damage rules

`car_get_mode_rule_class()` categorizes every session into rule class `0` (standard race), `1`
(license exam), or `2` (mechanical damage enabled):

- **License exam failure (`car_check_test_failure_and_stop_zone()`, `race_license_pages.c`):**
  Immediate disqualification triggers on off-course wheel counts (`impact_state_latched == 2`),
  wall hits above ~60 km/h tarmac / ~91 km/h rally (`reason = 5`), or failing to come to rest
  within the stop zone below `GT2_SPEED_TIME_LIMIT` (`1138` ≈ 1.0 km/h on NTSC; `1707` ≈ 1.5 km/h
  on PAL). Clean finishes grade `0` fail, `1` hidden Kids Prize (after `attempts >= testSetup[48]`),
  `2` Bronze, `3` Silver, or `4` Gold via `race_update_license_test_rank()`.
- **Mechanical damage (rule class 2):** Wall hits `>= 30 km/h` bend the struck wheel's steering
  geometry on human cars while AI and autopilot cars remain exempt.

## Per-car time-dilation rubber-banding

GT2 adjusts race competitiveness without altering horsepower or grip by scaling each car's
individual physics integration step `car->step` and `car->inverse_step` through `car->scale`
(`4096 = 1.0×`):

- **Default envelope (`g_race_options[20..28]`):** Trailing cars ramp from `1.0×` at 50 m behind up
  to `+10%` (`+409/4096`) at 100 m or `>= 1` lap down; leading cars ramp from `1.0×` at 10 m ahead
  down to `-10%` (`-409/4096`) at 50 m or `>= 1` lap ahead.
- **Modes and exclusions:** Supports player-relative catch-up (default), adjacent-rank accordion
  chaining (`g_race_use_adjacent_rank_catchup != 0`), and 2-player battle boost
  (`race_apply_pair_catchup_scales()`, accelerating only the trailing human player by up to `+15%`
  or `+20%`). Pit-lane membership (`car->flags & 0x10`) clamps trailing scale back to `4096`
  (`1.0×`). Only `japan/arcade` retains the global multiplier `g_race_scale_q12`
  (`race_set_scale_percent()`).

Proof: `src/OVL0_RACE/session/race_menu_loop.cpp`, `src/OVL0_RACE/session/arcade_race_loop.cpp`, `src/OVL0_RACE/session/gran_turismo_race_loop.cpp`, `src/OVL0_RACE/menus/quick_menu.cpp`, `src/OVL0_RACE/session/race_clock_and_sector_timing.c`, `src/OVL0_RACE/session/race_timing.c`, `src/OVL0_RACE/session/race_session.c`, `src/OVL0_RACE/session/race_progress.c`, `src/OVL0_RACE/physics/car_collision_and_time_scaling.c`, `src/OVL0_RACE/results/race_license_ui_and_result_transition.c`, `include/gt2_timing.h`.
