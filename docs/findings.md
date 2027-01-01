# Preservation findings

Scope: code-read, build-diff, and retail-archive analysis of Gran Turismo 2's six retail discs
(`SCPS-10116`, `SCUS-94455` Rev 1, `SCPS-10117` Rev 1, `SCES-02380`, `SCES-12380`, and `SCUS-94488`
Rev 2, covering 47 distinct executables across `BOOT`, `RESIDENT`, and `OVL0_RACE`..`OVL5_MOVIE`).
Every finding below is anchored directly to matched source files, symbols, and retail container
bytes.

## Investigation dossiers

Deep, topic-scoped investigations with formal arithmetic, register/memory layouts, and six-disc
comparison matrices live in ten dedicated dossiers under `docs/findings/`:

| Dossier | Kind | Focus |
| --- | --- | --- |
| [Compiler archaeology and ABI contracts](findings/compiler-archaeology-and-abi.md) | `toolchain` | GCC 2.8.1 vs GCC 2.95.2 `CRUNTIME.LIB`, Unix build evidence vs Win32 PsyQ backend equivalence, `heap_free()` coalescing bug, unaligned `memset()` return value, GNU `as` 2.9.1 `divu`, C++ vtable-thunk ABI, classless C++ witnesses, PS1 shiftability (`+0x100`/`+0x1000`), and GTE/thunk/export contracts |
| [Regional and disc revision deltas](findings/regional-and-disc-revisions.md) | `regional-delta` | Six-disc Nov–Dec 1999 mastering lineage, turbo boost Q12 reciprocal fix, point-to-point finish overwrite, Garage overflow and save-repair guard, 98.20% -> 100.00% -> 100.91% completion denominator, 508 PS -> 500 HP trap, and PAL 50 Hz adaptations |
| [Vehicle physics and simulation anomalies](findings/physics-and-simulation-anomalies.md) | `mechanics` | Repeated FL cornering-drag reads, braking `time_step_q16` accel bug, GT1 roll-damper pitch-inertia mismatch, lost negative slip magnitude in feedback, 810 kg physics floor, massless time-scale collisions, slipstream 75% downforce cut, AYC drag, and stale Scratchpad `dt` |
| [Hidden mechanics and cut content](findings/hidden-mechanics-and-cut-content.md) | `unused-content` | `"GET KIDS PRIZE!"` live grade 1, 5-Normal Arcade Reverse unlocks, `RaceDevelopment` harness, cut `A3S`–`A3C` difficulty tier, dormant 60 fps path, internal `"test"` track codenames, VSync prize RNG, HSV paint re-roll, and 8-BMW wheel exclusions |
| [Completion accounting, prize draws, and career economy](findings/completion-accounting-and-prize-draws.md) | `mechanics` | Complete 248-event completion inventory (98.20% / 100.00% / 100.91%), `GTMenuCareerStatBlock` quit and credit-carry defects, Fermat-prime (`65537`) VSync RNG mirroring, two-stage prize-car draws with license forfeiture, 600-day used-car cycle, and 4-bit regional exclusion masks |
| [Garage encoding, hybrid car hydration, and integer dyno pipelines](findings/garage-encoding-and-hybrid-mechanics.md) | `mechanics` | 164-byte `GarageEntry` & 132-byte `CarRecord` layouts, unchecked 16-bit stride-table hybrid indexing, 32-bit spec-assembler bytecode VM, `bonus == 255 -> 519` sentinel, `u16` wraparound, `override_setting` `25 -> 26` (`9.75x`) power cliff, Turbo preview `CAR_TABLE_LSD` bug, and integer dyno truncation |
| [AI braking inversion, timestep catch-up, tire wear, and endurance pit stops](findings/ai-catchup-tire-wear-and-endurance-pits.md) | `mechanics` | Drivetrain-indexed AI lookahead & pure pursuit, worn-tire braking-distance inversion (`-43.75%` at `0.75` wear), `dt` rubber-banding & pit-lane asymmetry, `G = 175` wear kink, piecewise Preset 1/2 wear & RGB ramp (`wear = 139,180` pit trigger), `100 km/h` speed trap, and JP vs US/EU pit-wall rescue |
| [Two-disc overlay architecture, 0-byte retail heap, and Scratchpad pipeline](findings/two-disc-overlay-and-scratchpad-pipeline.md) | `hardware-trap` | Six-disc `GT2.OVL` symmetry & 0-byte European `OVL0_RACE -> RESIDENT` clearance, four disc-routing constants & four Memory Card bridges, 2 MiB RAM map & 0-byte retail heap trick, `setjmp`/`longjmp` & `$sp`-pivot gzip coroutine, and 1 KiB Scratchpad pipeline across eight GTE renderers and four physics passes |
| [Event Synthesizer, license grading, and Machine Tests](findings/event-synthesizer-license-grading-and-machine-tests.md) | `mechanics` | Event Synthesizer (`FREERACE`/`FREECHAMP`) quadratic matchmaking, unconditional `racing_flag = 0` filter, `"new_paramaS"` 1/39 Apricot Hill course-0 fallback, `G400`/`G1000`/`GMAX` modes & 0-day dispatch, 5-tier license Kid/mercy-pass FSM, 2-byte target-time decoding, and `1138` NTSC vs `1707` PAL stop-zone speed window |
| [Fixed-point tire slip, aerodynamics, drivetrain topologies, and ABS/TCS](findings/fixed-point-tire-slip-aero-and-drivetrain-model.md) | `mechanics` | Closed-form Q12/Q16 longitudinal & lateral tire slip with friction-ellipse coupling, JP `568` vs US/EU `70` (`8.11×`) deadband & `SCPS-10116` turbo deltas, 7 `CarDrivetrainType` topologies & `652` (`1 / 2pi`) RPM coupling, 75% slipstream drag/downforce cut, and proportional ABS + TCS controllers |

## Controller inputs, hardware paths, and media forensics

### Undocumented controller shortcuts and searched input-dispatch limits

Inspection of the title, options, Arcade, GT Mode, race, and replay input-dispatch paths across
all six discs found no multi-button unlock or secret cheat-code dispatcher in those routines (this
audit covers the live menu and gameplay input handlers rather than asserting a formal proof over
unreferenced data assets). The non-obvious controller shortcuts implemented in source are:

- In-race and replay: `SELECT` toggles the entire HUD (`src/OVL0_RACE/session/race_menu_loop.cpp`).
- Replay mode (`src/OVL0_RACE/camera/camera_path.c`, `src/OVL0_RACE/hud/race_hud_race_display_and_sprites.c`): `CROSS` cycles HUD modes
  0 (minimal) -> 1 (standard) -> 2 (live throttle/brake pedal and steering telemetry); `SQUARE`
  cycles 9 cameras including `cam_mode == 3` (Preset 12, a world-axis-locked overhead top-down
  camera, `src/OVL0_RACE/camera/camera_presets.c`); `L1`/`R1` in Time Trial replays skip backward/forward
  across up to 4 recorded laps (`src/OVL0_RACE/camera/race_input_control.c`).
- GT Mode Garage (`src/OVL4_GTMENU/gtmenu_state_accessor.c`): pressing `START` promotes the
  highlighted car straight to slot 0.
- GT Mode map (`src/OVL4_GTMENU/gtmenu_panel_cursor.c`): `L1`/`L2`/`R1`/`R2` jump the map cursor
  diagonally (UL/DL/UR/DR).
- Car settings and post-race results (`src/OVL0_RACE/menus/race_setup_menu_and_preview.c`,
  `src/OVL0_RACE/results/race_results_pages.c`, `src/OVL0_RACE/hud/race_hud_countdown_results_and_gauges.c`): `L1`/`R1` + `LEFT`/`RIGHT`
  multiplies setting-slider steps by 10×; holding `CROSS` or `CIRCLE` accelerates credit roll-up by
  10× and finish-banner animation by 3×.
- On-screen keyboard and key config (`src/RESIDENT/menu/timed_state.c`,
  `src/OVL1_TITLE/selection/title_control_bindings.c`): `START` jumps straight to OK; `L1`/`R1` shift the
  insertion cursor; holding `START` + `R1` in key configuration captures analog stick center and
  endpoints.
- Dead title-screen `START` flag (`src/OVL1_TITLE/menu/title_menu_controller.c`): pressing `START` on
  the main title menu writes `g_overlay_transition_state[17] = 1`, a byte with no readers anywhere
  in the codebase.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/session/race_menu_loop.cpp`, `src/OVL0_RACE/camera/camera_path.c`, `src/OVL0_RACE/camera/camera_presets.c`, `src/OVL0_RACE/camera/race_input_control.c`, `src/OVL4_GTMENU/gtmenu_state_accessor.c`, `src/OVL4_GTMENU/gtmenu_panel_cursor.c`, `src/OVL0_RACE/menus/race_setup_menu_and_preview.c`, `src/OVL0_RACE/results/race_results_pages.c`, `src/RESIDENT/menu/timed_state.c`, `src/OVL1_TITLE/selection/title_control_bindings.c`, `src/OVL1_TITLE/menu/title_menu_controller.c`.

### Namco JogCon directional torque and 1997 single-motor Dual Analog paths

`pad_update_directional_force()` (`src/RESIDENT/pad/pad_vibration.c`) drives Namco's JogCon force
feedback wheel by encoding clockwise (`dir = 0x10`) or counter-clockwise (`dir = 0x20`) direction
bits with a 4-bit torque magnitude (`0..15`) into actuator byte 0 and sending a 1-byte
`PadSetAct(port, e->act, 1)` packet aligned with `{ 0, 255, 255, 255, 255, 255 }`. Separately,
`pad_update_vibration_levels()` retains a `cnt == 1` branch for Sony's original 1997 single-motor
Dual Analog controller: when the small-motor level `a == 0`, it maps `b >= 97` (`96` emits `0`,
`97` emits `1`) into byte 1 while fixing byte 0 to `64`.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/pad/pad_vibration.c`, `pad_update_directional_force()`, `pad_update_vibration_levels()`, `pad_single_actuator_alignment`, `pad_dual_actuator_alignment`.

### 8 MiB development-unit GT2.OVL RAM cache and 36-of-36 GNU gzip 1.2.4 round-trip

At startup, `boot_load_gt2_overlay()` (`src/BOOT/boot_overlay_loader.c`) calls
`heap_alloc_best_fit(size)` for the full ~285–290 KiB `GT2.OVL` container. On retail 2 MiB
consoles, the allocation returns `NULL` and only the 48-byte overlay directory is kept in
`g_overlay_archive_table`, forcing every mode switch to read `GT2.OVL` from CD into `_edata`. On
8 MiB PlayStation development units (`0x80200000+`), the allocation succeeds and caches the entire
`GT2.OVL` in upper RAM for memory-to-memory overlay inflation. Independently, re-packing all 36
unpacked retail overlays with 1993 Unix **GNU `gzip 1.2.4`** (`-9 -n`, restoring the 4-byte `mtime`
and `OS = 3`) reproduces **all 36 of 36 streams and all 6 of 6 retail `GT2.OVL` containers
bit-for-bit identical**. Modern GNU `gzip -9 -n` reproduces 35 of 36 streams (5 of 6 containers),
differing by 1 byte on `japan/arcade` `OVL0_RACE.bin` (`144,269 B` retail vs `144,268 B` modern
`gzip`, inflating to identical bytes): in GNU `gzip 1.2.4` `deflate.c`, `fill_window` slides
`window[]` without zeroing stale bytes from 32,768 bytes earlier (`raw[283144] = 0x10`) past EOF
and `longest_match` does not clamp `nice_match` to `lookahead = 26`, causing token `#6906` (the
final match before EOB) to pick `dist = 196` over `dist = 36` (`+3` bits -> `+1` byte -> 4-byte
`align4` shift) — direct binary proof that `GT2.OVL` was built on Unix with GNU `gzip 1.2.4`
(`OS = 3`).

Basis: source, retail-media
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/BOOT/boot_overlay_loader.c`, `boot_load_gt2_overlay()`, `src/RESIDENT/boot/overlay_dispatch.c`, `g_overlay_archive_table`, `docs/build-identities.md`.

## Rendering, audio, and math defects preserved in retail code

### Stray jal gpu_dma_sync inside two GTE GT4 renderers

Both `src/RESIDENT/render/model_render_gte.s` (`render_packed_model_gte()`) and
`src/OVL0_RACE/render/race_render_unclipped_sector_part.s` (`race_render_unclipped_sector_part()`)
execute `jal gpu_dma_sync; nop` instead of `cfc2 $2, $31` (reading the GTE `FLAG` register) inside
a GT4 midpoint subdivision projection loop. The identical instruction defect appears across all six
retail builds, indicating a shared assembly macro or copy-pasted source template.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/render/model_render_gte.s`, `render_packed_model_gte()`, `src/OVL0_RACE/render/race_render_unclipped_sector_part.s`, `race_render_unclipped_sector_part()`.

### Broken Bresenham error test in sequence volume fades

In `seq_fade_tick()` (`src/RESIDENT/audio/seq_fade.c`), the Bresenham volume-fade accumulator
subtracts `f->err -= f->err_dec` and then tests `if (f->err_dec < 0)` instead of `if (f->err < 0)`.
Because `err_dec = diff % ticks` is always non-negative, the fractional error-correction branch
never executes and every multi-tick fade uses only the truncated integer step.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/audio/seq_fade.c`, `seq_fade_tick()`.

### In-place TransposeMatrix3x3 silent no-op

`TransposeMatrix3x3(dst, src)` (`src/RESIDENT/render/matrix_gte.s`) immediately branches to return
on `beq $a1, $a0`, leaving the 3×3 matrix untouched if a caller ever attempts an in-place transpose
instead of swapping off-diagonal elements.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/render/matrix_gte.s`, `TransposeMatrix3x3()`.

### Dead wrap branch in Arcade record progress helpers

Both `arcade_record_pair_view_get_signed_progress()` and
`arcade_lap_record_view_get_signed_progress()` (`src/OVL2_ARCADE/records/arcade_record_view.c`) compute a
wrapped local `frame` (`if (frame < 0) frame += ARCADE_VIEW_FRAMES;`) and then return
`view->frame * 128 / ARCADE_VIEW_FRAMES` instead of `frame`. GCC 2.8.1 eliminates the unused wrap
body while leaving an orphaned sign extension of `view->frame` in the `beq` delay slot.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL2_ARCADE/records/arcade_record_view.c`, `arcade_record_pair_view_get_signed_progress()`, `arcade_lap_record_view_get_signed_progress()`.

## Menu, career, and save quirks preserved in retail code

### Exactly 100,000,000 credits formats a colon digit

Both `add_split_credits()` (`src/RESIDENT/save/save_records_and_garage.c`, testing `< 0x5f5e101`) and
`GTMenuSumGarageCarCredits()` (`src/OVL4_GTMENU/garage_list.c`, testing `> 100000000`) carry into
the high-word digit group only at 100,000,001 rather than 100,000,000. At exactly 100,000,000
credits (possible on the garage-value total even though spendable cash clamps at 99,999,999),
`low / 10000000 == 10` formats `'0' + 10 = ':'` as the leading digit.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/save/save_records_and_garage.c`, `add_split_credits()`, `src/OVL4_GTMENU/garage_list.c`, `GTMenuSumGarageCarCredits()`.

### Ghost-load read failure routes to the save-retry prompt

On a Memory Card read failure, `handle_single_car_replay_load()` (`src/RESIDENT/menu/menu_handlers.c`)
returns transition state 15 (the save-retry prompt displaying `"Saving data failed"`) instead of
state 1 (the generic load error message), presenting a Retry option that branches into writing.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/menu/menu_handlers.c`, `handle_single_car_replay_load()`.

### Pure-stock events permit upgraded tires

`GTMenu_MeetsStockSettingsRequirement()` (`src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`) inspects
20 tuning slots to enforce Pure-Stock / normal-car event rules while skipping both front and rear
tire slots, allowing upgraded racing or dirt tires in stock-only events.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`, `GTMenu_MeetsStockSettingsRequirement()`.

### Full 100-car garage silently discards awarded prize cars

While dealership purchases reject `count == 100` in `GTMenu_CheckCarPurchase()`, race and all-gold
license prize awards call `append_ranking_table()` (`src/RESIDENT/save/save_records_and_garage.c`),
which returns `0` and silently drops the car when the garage is full. For all-gold license awards,
the completion flag still flips to awarded, permanently forfeiting that license's prize car on the
save file.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/save/save_records_and_garage.c`, `append_ranking_table()`, `src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`, `GTMenu_CheckCarPurchase()`, `src/OVL0_RACE/results/race_license_ui_and_result_transition.c`.

### Title autoload skips Memory Card Slot 2

When Memory Card Slot 1 contains no `*GAME` save, `title_save_load_tick()`
(`src/OVL1_TITLE/menu/title_menu_controller.c`) increments `g_title_save_load_slot` from 0 to 1 and
immediately exits through states `1 -> 9 -> 10` without issuing a Slot 2 read, stranding Slot 2
autoload logic.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL1_TITLE/menu/title_menu_controller.c`, `title_save_load_tick()`.

### Event Synthesizer Apricot Hill typo falls back to course index 0

Entry 7 of the 39-track Event Synthesizer random course table
(`g_gtmenu_random_course_names_and_license_formats` in
`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`) misspells Apricot Hill's internal course
name (`"new_parmaS"`, key `0x7EB5CA9F`) as `"new_paramaS"` (key `0xAD436BB2`). When selected on
1/39 (`2.56%`) of `"none"` rolls, `find_course_index()` misses every entry in `g_course_table` and
silently falls back to course index `0`. See
[Event Synthesizer, license grading, and Machine Tests](findings/event-synthesizer-license-grading-and-machine-tests.md)
for the complete matchmaking and course-resolution trace.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `g_gtmenu_random_course_names_and_license_formats`, `GTMenuPickRandomEventFallbackName()`, `src/RESIDENT/render/debug_text_and_gpu_utils.c`, `compute_name_key()`, `src/RESIDENT/car/resident_car_settings.c`, `find_course_index()`.

### US Arcade track-length display prints raw meters with a feet suffix

On `usa/arcade` (`SCUS-94455`), `arcade_record_view.c` and `arcade_dispatch_text.c` format raw
course length values stored in meters using a `"%dft"` format string without converting meters to
feet. `usa/sim` (`SCUS-94488` Rev 2) reverts the display suffix to `"%dm"`.

Basis: source, build-diff
Builds: usa-arcade; usa-sim
Proof: `src/OVL2_ARCADE/records/arcade_record_view.c`, `src/OVL2_ARCADE/menu/arcade_dispatch_text.c`.
