---
schema: monograph.findings.v1
slug: regional-and-disc-revisions
title: Regional and disc revision deltas
kind: regional-delta
status: evidenced
basis: [source, build-diff, retail-media]
builds: [japan-arcade, usa-arcade, japan-sim, europe-arcade, europe-sim, usa-sim]
order: 20
---

# Regional and disc revision deltas

Across November 28 to December 29, 1999, Polyphony Digital mastered six retail discs in three
distinct code waves: initial `japan/arcade` (`SCPS-10116`), intermediate `usa/arcade` Rev 1
(`SCUS-94455`), and the four late-December bugfixed discs (`japan/sim` Rev 1, `europe/arcade`,
`europe/sim`, and `usa/sim` Rev 2). Because Arcade discs and Simulation discs both bundle all six
overlays inside `GT2.OVL`, diffing the unified source across `include/gt2_config.h`,
`include/gt2_race_config.h`, `include/gt2_timing.h`, and `include/gt2_units.h` recovers every
patch and regional adaptation down to the instruction.

## Six-disc revision wave matrix

| Defect or divergence | `japan/arcade` (`11/28`) | `usa/arcade` (`12/11`) | `japan/sim` (`12/22`) | `europe/*` (`12/28`) | `usa/sim` (`12/29`) |
| --- | --- | --- | --- | --- | --- |
| Turbo boost low-torque factor (`GT2_BOOST_TORQUE_FACTOR`) | `2352` (3.03× step) | `7133` (fixed) | `7133` (fixed) | `7133` (fixed) | `7133` (fixed) |
| Point-to-point finish-time order (`GT2_RECORD_BEFORE_START_RESET`) | Resets start first (0) | Records first (fixed) | Records first (fixed) | Records first (fixed) | Records first (fixed) |
| SPU DMA flush block (`GT2_SPU_DMA_FLUSH_BLOCK`) | `0` (`size << 16`) | `+1` extra 64 B block | `+1` extra 64 B block | `+1` extra 64 B block | `+1` extra 64 B block |
| Ranking table cap & Garage repair (`GT2_BOUNDED_RANKING_SLOTS`) | Unbounded (corrupts) | Unbounded (corrupts) | Capped at 8 + repair | Capped at 8 + repair | Capped at 8 + repair |
| Completion denominator (`248 - GT2_EVENT_COUNT_EXCLUSIONS`) | `223` (98.20% max) | `223` (98.20% max) | `219` (100.00% max) | `219` (100.91% dual-lang) | `219` (100.00% max) |
| Tire longitudinal slip deadzone (`GT2_SLIP_THRESHOLD`) | `568` (~0.50 km/h) | `70` (~0.06 km/h) | `568` (~0.50 km/h) | `70` (~0.06 km/h) | `70` (~0.06 km/h) |
| License stop-zone speed limit (`GT2_SPEED_TIME_LIMIT`) | `1138` (~1.0 km/h) | `1138` (~1.0 km/h) | `1138` (~1.0 km/h) | `1707` (~1.5 km/h) | `1138` (~1.0 km/h) |
| Ending movies in Arcade Goodies (`GT2_HAS_SECOND_ENDING`) | 2 (Tracks 25 & 26) | 2 (Tracks 25 & 26) | 2 (Tracks 25 & 26) | 1 (Track 25 only) | 2 (Tracks 25 & 26) |

## Wave 1 to Wave 2 patches (`SCPS-10116` -> `SCUS-94455` and later)

### Turbo boost Q12 reciprocal fix after japan/arcade

In `src/OVL0_RACE/physics/car_transmission_and_engine.c`, `SCPS-10116` (`japan/arcade`) normalized
sub-threshold boost torque below `2352` by multiplying by `GT2_BOOST_TORQUE_FACTOR = 2352` and
shifting right by 12 instead of multiplying by the Q12 reciprocal `4096^2 / 2352 = 7133`. At
`torque == 2351`, the formula evaluated `2351 * 2352 >> 12 = 1350`, whereas at `torque == 2352`
the upper branch evaluated `4096` — a 3.03× step discontinuity. All five later discs change
`GT2_BOOST_TORQUE_FACTOR` to `7133`, lower `GT2_BOOST_GAIN_BIAS` from `4096` to `3072`, and widen
`GT2_BOOST_SQUARE_SHIFT` from `16` to `17`.

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/gt2_race_config.h`, `GT2_BOOST_TORQUE_FACTOR`, `GT2_BOOST_GAIN_BIAS`, `GT2_BOOST_SQUARE_SHIFT`, `src/OVL0_RACE/physics/car_transmission_and_engine.c`.

### Point-to-point finish-time overwrite and mid-scan card swap guard

Two early-pressing bugs present only on `japan/arcade` (`SCPS-10116`) were fixed before
`usa/arcade`:
1. In `src/OVL0_RACE/session/race_clock_and_sector_timing.c`, finishing a point-to-point course
   (`COURSE_FLAG_POINT_TO_POINT`, bit `0x20`) assigned `car->lap_start_time = time` before calling
   `race_process_car_finish_time()`, zeroing the elapsed finish time; all five later discs gate the
   reordered call behind `GT2_RECORD_BEFORE_START_RESET`.
2. In `src/RESIDENT/card/card_vsync.c`, swapping a Memory Card during directory scan states 3..5
   triggered repeated `_card_clear` retries; `GT2_ABORT_SCAN_ON_CARD_SWAP` aborts the scan cleanly
   upon receiving `EvSpNEW`.

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/gt2_config.h`, `GT2_RECORD_BEFORE_START_RESET`, `GT2_ABORT_SCAN_ON_CARD_SWAP`, `src/OVL0_RACE/session/race_clock_and_sector_timing.c`, `race_process_car_finish_time()`, `src/RESIDENT/card/card_vsync.c`.

### SPU DMA 64-byte flush block and post-SCPS-10116 driver fixes

Between November 28 and December 11, 1999, Polyphony Digital landed five additional low-level
hardening changes across all five subsequent discs:
- **SPU DMA flush block (`GT2_SPU_DMA_FLUSH_BLOCK`):** `src/RESIDENT/audio/spu_dma_transfer.c`
  writes `BCR = ((size + 1) << 16) | 16` instead of `(size << 16) | 16`, transferring one extra
  64-byte tail block to flush the SPU DMA FIFO cleanly.
- **Controller disconnect tracking (`GT2_PAD_TRACKS_CONNECTION`):** `src/RESIDENT/pad/pad_port.c`
  splits `PadMappingSource.type` into `{ unsigned char type, connected; }`, powering controller
  disconnect auto-pause and 2P `START` pause in `src/OVL0_RACE/session/race_menu_loop.cpp`.
- **Dirt-tire out-of-bounds write guard (`GT2_GARAGE_ONLY_TIRE_UPDATE`):**
  `src/OVL1_TITLE/race/menu_car_parts.cpp` moves `GTMenu_UpdatePart45Installation()` inside `if (!mode)`
  so non-garage entries with index `-1` cannot write outside the garage array.
- **Gear-ratio slider bounds (`GT2_EXPAND_GEAR_SLIDER_LIMITS`):**
  `src/RESIDENT/car/resident_car_settings.c` widens manual slider clamps so auto-setup ratios remain
  within range.
- **Removal of `g_race_scale_q12` (`GT2_HAS_RACE_TIME_SCALE`):** `race_set_scale_percent()`
  (`src/OVL0_RACE/physics/race_car_performance.c`) exists only on `japan/arcade`.

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/gt2_config.h`, `src/RESIDENT/audio/spu_dma_transfer.c`, `src/RESIDENT/pad/pad_port.c`, `src/OVL0_RACE/session/race_menu_loop.cpp`, `src/OVL1_TITLE/race/menu_car_parts.cpp`, `GTMenu_UpdatePart45Installation()`, `src/RESIDENT/car/resident_car_settings.c`, `src/OVL0_RACE/physics/race_car_performance.c`, `race_set_scale_percent()`.

## Wave 2 to Wave 3 patches (late-December GT / PAL releases)

### Machine Test ranking overflow into Garage slot 0 and save-repair guard

In `g_race_block_base`, the three 164-byte Machine Test ranking tables (`+14984` 0–400m, `+15148`
0–1000m, `+15312..15475` Max Speed) sit immediately ahead of Player 1's Garage header at `+15476`
(`garage->count`). On the early NTSC Arcade pressings (`!GT2_BOUNDED_RANKING_SLOTS`: `SCPS-10116`
and `SCUS-94455`), two adjacent out-of-bounds bugs corrupted the Garage directly:
1. `insert_ranked_record_if_better()` (`src/RESIDENT/save/save_records_and_garage.c`) incremented
   `list->count++` even when inserting into an already-full 8-entry table, causing later scans to
   shift words out of `base + 15476` and stamp `-1` into `garage->count`.
2. `race_results_name_entry_update()` (`src/OVL0_RACE/results/race_results_pages.c`) wrote the driver name
   with an unchecked `strcpy`, so `index == 8` landed directly at `base + 15484` inside Garage car 0.

All four late-December builds (`GT2_BOUNDED_RANKING_SLOTS = 1`: `japan/sim`, `europe/arcade`,
`europe/sim`, `usa/sim`) cap `list->count` at 8, route driver names through bounds-checked
`set_name_slot_text()`, and run `if ((unsigned char)list->count > 8) list->count = 0;` on entry to
repair saves already damaged on NTSC Arcade discs.

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/gt2_config.h`, `GT2_BOUNDED_RANKING_SLOTS`, `src/RESIDENT/save/save_records_and_garage.c`, `insert_ranked_record_if_better()`, `set_name_slot_text()`, `src/OVL0_RACE/results/race_results_pages.c`, `race_results_name_entry_update()`, `src/BOOT/boot_game_state_defaults.c`.

### Four unlinked manufacturer cups and the 98.20%, 100.00%, and 100.91% completion denominator

Auditing all 248 entries of `g_gtmenu_sorted_event_names[248]` (`g_gtmenu_event_code_count = 248`,
`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`) disproves the claim that four cut
drag-racing events caused the 98.20% completion cap: zero drag-racing codes appear in the table on
any disc.

- **Unclamped integer division (`GTMenuGetCompletionPercentHundredths()`):** Counts every slot
  `0..247` whose 4-bit completion nibble equals `1` and returns
  `count * 10000 / (g_gtmenu_event_code_count - GT2_EVENT_COUNT_EXCLUSIONS)` without clamping at
  `10000`. `GT2_EVENT_COUNT_EXCLUSIONS` is `25` on `SCPS-10116` and `SCUS-94455` (denominator 223)
  and `29` on all four late-December builds (denominator 219).
- **25 structural non-recording slots enforced in code:** 16 championship sub-race legs
  (`FREECHAMP0502..0505`, `GT30502..0505`, `GT50502..0505`, `GTW0502..0505`, since
  `GranTurismoRaceLoop::step_post_race()` marks only `0501`), 6 license group headers (`LIA00`..
  `LJB00`, where `GTMenuBuildLicenseTestSessionConfig()` sets `config->event_index = -1`), and 3 Machine Test
  entries (`G400`, `G1000`, `GMAX`, where `GTMenuBuildGEventSessionConfig()` sets `setup->event_index = -1`).
- **4 unlinked manufacturer cups governed by `GT2.VOL` menu archives:** `g_gtmenu_sorted_event_names`
  includes `FPM0001`/`FPS0001` (Peugeot 206, unlinked from `gtmenudat.dat` in all regions despite
  retaining race entries in `gtmode_race.dat.gz`) plus both Vauxhall (`BVN0001`/`BVR0001`) and Opel
  (`GON0001`/`GOR0001`). Any single regional dealership exposes only one brand, capping single-
  language play at `248 - 25 - 4 = 219` wins (`219 * 10000 / 223 = 9820` -> 98.20% under `- 25`,
  `219 * 10000 / 219 = 10000` -> 100.00% under `- 29`).
- **Why `europe/sim` reaches 100.91%:** Switching the same PAL save between UK English (Vauxhall
  `BVN0001`/`BVR0001`) and French/German/Italian/Spanish (Opel `GON0001`/`GOR0001`) exposes both
  pairs, completing 221 nibbles for `221 * 10000 / 219 = 10091` (100.91%).

Basis: source, build-diff, retail-media
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/gt2_race_config.h`, `GT2_EVENT_COUNT_EXCLUSIONS`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `g_gtmenu_sorted_event_names`, `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`, `GTMenuGetCompletionPercentHundredths()`, `src/OVL0_RACE/session/gran_turismo_race_loop.cpp`, `step_post_race()`, `src/OVL4_GTMENU/menu_name.c`, `GTMenuBuildLicenseTestSessionConfig()`, `src/OVL1_TITLE/race/menu_car_parts.cpp`, `GTMenuBuildGEventSessionConfig()`.

## Regional localization and PAL 50 Hz divergences

### 508 PS to 500 HP Western event eligibility truncation trap

`GTMenuCheckEventEntryEligibility()` (`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`)
enforces event power limits against raw internal metric PS (`(car->power & 0x3FFF) <= limit`),
while Western UI (`include/gt2_units.h`, `GT2_PS_TO_DISPLAY_POWER`) truncates both the car's power
and the event limit via `ps * 1000 / 1014`. Whenever `(ps * 1000) % 1014 < 14`, two consecutive
metric PS values format as the same integer HP — for example, `507 * 1000 / 1014 = 500` and
`508 * 1000 / 1014 = 500`. A 508 PS car therefore displays `500 HP` in the garage yet returns
ineligibility code `-7` when entering a 507 PS (`500 HP`) cap event.

Basis: source, build-diff
Builds: japan-sim; usa-sim; europe-sim
Proof: `include/gt2_units.h`, `GT2_PS_TO_DISPLAY_POWER`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `GTMenuCheckEventEntryEligibility()`.

### PAL 50 Hz adaptations across physics, display overscan, MDEC ring split, and omitted second ending

Europe (`SCES-02380` and `SCES-12380`) adapts Gran Turismo 2 to 50 Hz / 512-line PAL across five
subsystems:
- **Physics and height filter:** Runs at 25 Hz (`dt = 2621` Q16 s, +120 elapsed 1/3 ms ticks),
  switches wheel road-height smoothing from NTSC's 2-tap FIR `(h + w->last_height) >> 5` to an IIR
  filter `((h >> 4) + w->height) >> 1` (`src/OVL0_RACE/session/race_progress.c`), and widens license
  stop-zone speed tolerance by 50% from `1138` (~1.0 km/h) to `1707` (~1.5 km/h;
  `include/gt2_timing.h`).
- **256p/512i display geometry:** Sets GP1 bit 3 (`mode |= 8`), shifts vertical range +21 scanlines
  (`display_state.c`), narrows camera projection half-height from 132 to 121 (`gt2_hud_layout.h`),
  runs `RaceViewLoop` at full 320×256p while letterboxing `QuickMenu`/`BaseMenu`/`ArcadeMenu` to
  `y = 16, h = 480` and cropping `GTMenu` to `y = 4, h = 504`.
- **Europe Arcade MDEC ring split:** `SCES-02380` alone re-partitions `g_movie_ring_mem` from
  `32 × 18,144` B (9 chunks/frame, 580,608 B) to `26 × 22,176` B (11 chunks/frame, 576,576 B) to
  give the 25 fps opening FMV ~20% higher per-frame bitrate headroom (`include/gt2_race_config.h`).
- **Stranded second ending:** `GT2_HAS_SECOND_ENDING = 0` shrinks `g_arcade_record_options_list` to
  1 movie (GT World unlock only), routes `movie_entry_ending()` unconditionally to
  `play_ending_movie_1()` (Track 25), links `play_ending_movie_0()` as dead code, and omits Track
  26 from `g_movie_sector_offsets[]`.

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/gt2_timing.h`, `include/gt2_hud_layout.h`, `include/gt2_race_config.h`, `src/RESIDENT/render/display_state.c`, `src/OVL0_RACE/session/race_progress.c`, `src/OVL5_MOVIE/psx_movie_loop.cpp`, `movie_entry_ending()`, `play_ending_movie_0()`, `play_ending_movie_1()`, `src/OVL2_ARCADE/records/arcade_record_and_text_menus.c`.

### Regional physics, progression, and CD-XA speed divergences across Japan, USA, and Europe

Four deliberate regional gameplay and hardware tuning differences separate Japan from Western
builds:
1. **Longitudinal slip deadzone (`GT2_SLIP_THRESHOLD`):** `568` Q12 m/s (~0.50 km/h) in Japan vs
   `70` Q12 m/s (~0.06 km/h, 8.1× tighter) in North America and Europe.
2. **GT League progression gates:** Japan unlocks Pacific (`PFL`), Euro-Pacific (`EPL`), and GT
   World (`GTW`) directly by license grade; North America and Europe (`!GT2_LOCALE_JP`) lock
   `PFL`/`EPL` behind winning all 16 National events and `GTW` behind all 6 `PFL`/`EPL` events.
3. **AI spin recovery:** Japan uses a 40 m reverse lookahead with a static ~60° threshold; USA and
   Europe shorten lookahead to 10 m with a speed-interpolated threshold and pit-wall rescue, and
   PAL adds a `car->state == 4` forward-recovery anti-oscillation guard.
4. **CD-XA music rate and billboard blacklists:** Japan plays `MUSIC.DAT` at 2× speed
   (`GT2_CD_TRACK_MODE = 0xc0`, default volume 192) vs 1× (`0x40`, volume 240) in the West, while
   `race_texture_load.c` blacklists randomized billboard candidate IDs `{ 0, 30, 33, 76 }` in Japan,
   `{ 19 }` in North America, and `{ 20 }` in Europe.

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/gt2_race_config.h`, `GT2_SLIP_THRESHOLD`, `include/gt2_timing.h`, `GT2_CD_TRACK_MODE`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `GTMenuCheckEventEntryEligibility()`, `src/OVL0_RACE/ai/car_course_line_pit_and_ai.c`, `src/OVL0_RACE/render/race_texture_load.c`.
