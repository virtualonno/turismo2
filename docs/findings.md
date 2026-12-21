# What the program holds that play does not reach

Every finding below is a measured fact about Gran Turismo 2's six retail discs (`SCPS-10116`, `SCUS-94455` Rev 1, `SCPS-10117` Rev 1, `SCES-02380`, `SCES-12380`, and `SCUS-94488` Rev 2, covering 47 distinct executables), anchored directly to the matched source, binary bytes, and retail archives.

## Hidden mechanics and secret triggers

### `"GET KIDS PRIZE!"` is a live fourth license-test passing grade (`rank == 1`)

`"GET KIDS PRIZE!"` is a live fourth passing grade (`rank == 1`) sitting beneath Bronze (`rank == 2`), Silver (`rank == 3`), and Gold (`rank == 4`). Every license test stores four packed target times (`race_decode_record_time_ms` in `src/OVL0_RACE/car_update_time_step.c`), though the pre-test briefing (`race_load_license_test_info`) and in-race HUD (`src/OVL0_RACE/race_hud.c`) only display thresholds 1 (Gold), 2 (Silver), and 3 (Bronze).

- Trigger condition: each of the 60 license test records (6 × 10 × 164 bytes starting at `g_race_block_base + 5144`) stores `entry[1]` (`rank`) and `entry[2]` (`attempts`, saturating at 255 and saved to the memory card). If a player with `rank == 0` completes a test cleanly (no disqualification) slower than Bronze yet faster than the hidden fourth time threshold, `race_update_license_test_rank()` increments `entry[2]` silently while the HUD still displays `FAILED`. On the clean attempt where `entry[2] + 1 == testSetup[48]`, `race_hud_draw_finish_results()` animates a dedicated 84×84 square badge (`g_race_finish_square_banner`, distinct from the 128×84 Gold/Silver/Bronze banners), prints the Kids Prize banner, and awards `rank = 1`.
- Progression credit and UI: `race_license_group_all_passed()`, `GTMenuIsLicenseGroupComplete()`, and `arcade_is_course_group_available()` all test `rank == 0`, so Kids Prize passes count toward full licenses, GT Mode event gates, and Arcade track unlocks (though `race_license_group_all_gold()` still requires `rank == 4` for prize cars). Both the race license strip (`g_license_rank_icons[0]`) and GT Mode License Center (`g_gtmenu_icons_24x24[0]`) render a dedicated Kids Prize icon, and the GT Mode Status Screen renders the player's Kids Prize count via widget 203 (`GTMenuCountLicenseTestsByGrade(1)`).
- Regional string migration and PAL threshold rebalance: on `japan/arcade` (`SCPS-10116`), `"GET KIDS PRIZE!"` is hardcoded in `OVL0_RACE` `.data` (`race_kids_prize_label`). Later discs move it into `/.text/data-race.txd` across all 7 languages (`"GET KIDS PRIZE!"`, `"KIDS PRIZE ACQUIRED!"`, `"VOUS AVEZ GAGNE LE PRIX ENFANTS !"`, `"KINDERPREIS GEWONNEN!"`, `"PREMI VINTI DA BAMBINI!"`, and Spanish, where `usa/arcade` shipped a stray `\xa3` byte before `HA GANADO EL PREMIO INFANTIL!`, fixed on later discs). In the retail license tables, Japan and North America require 10/20/30 attempts for B through IA and 5 attempts for all 10 Super License tests; Europe (PAL) lowers every 30-attempt test to 20 while raising all 10 Super License tests from 5 to 10.

Proof: `src/OVL0_RACE/race_hud.c` (`race_hud_draw_finish_results`), `src/OVL0_RACE/race_license_ui_and_result_transition.c` (`race_update_license_test_rank`, `race_license_group_all_passed`, `g_race_finish_square_banner`), `src/OVL0_RACE/car_update_time_step.c` (`race_decode_record_time_ms`), `src/OVL0_RACE/race_pause_menu.c` (`race_kids_prize_label`), `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c` (`GTMenuIsLicenseGroupComplete`), `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c` (`GTMenuCountLicenseTestsByGrade`), `src/OVL4_GTMENU/gtmenu_panel_renderer_and_anim.c` (`GTMenuDrawDynamicPanelContent`), `src/OVL4_GTMENU/gt_menu.cpp` (`g_gtmenu_icons_24x24`).

### Five Normal-difficulty wins unlock Arcade Reverse tracks

Reverse road tracks in Arcade Mode require clearing a course on `Difficult` (progress bit 2) on top of its license requirement. However, `update_progress_flags_and_count()` (`src/RESIDENT/save_records_and_garage.c`) stores a 3-bit Normal-win counter inside bits 3..5 of each course's progress byte: every time the player wins a course on `Normal` (`mask == 2`) without yet holding bit 2, the counter increments; upon reaching 5, the function sets bit 2 (`*p |= 4`), awarding the Difficult trophy and unlocking the Reverse track without ever playing Difficult.

Proof: `src/RESIDENT/save_records_and_garage.c` (`update_progress_flags_and_count`), `src/OVL0_RACE/race_results_pages.c`, `src/OVL2_ARCADE/arcade_entries_and_courses_us_arcade.c`.

### Undocumented controller shortcuts and absence of retail cheat codes

Full-tree inspection confirms that no secret cheat codes or multi-button unlock combinations exist in any of the six discs. The non-obvious controller shortcuts implemented in source are:

- In-race / replay: `SELECT` toggles the entire HUD (`src/OVL0_RACE/race_menu_loop.cpp`).
- Replay mode (`src/OVL0_RACE/camera_path.c`, `src/OVL0_RACE/race_hud.c`): `CROSS` cycles HUD modes 0 (minimal) -> 1 (standard) -> 2 (live throttle/brake pedal and steering telemetry); `SQUARE` cycles 9 cameras including `cam_mode == 3` (Preset 12, a world-axis-locked overhead top-down camera, `src/OVL0_RACE/camera_presets.c`); `L1`/`R1` in Time Trial replays skip backward/forward across up to 4 recorded laps (`src/OVL0_RACE/race_input_control.c`).
- GT Mode Garage (`src/OVL4_GTMENU/gtmenu_state_accessor.c`): pressing `START` promotes the highlighted car straight to slot 0.
- GT Mode map (`src/OVL4_GTMENU/gtmenu_panel_cursor.c`): `L1`/`L2`/`R1`/`R2` jump the map cursor diagonally (UL/DL/UR/DR).
- Car settings and post-race results (`src/OVL0_RACE/race_settings_and_setup_menus.c`, `src/OVL0_RACE/race_results_pages.c`, `src/OVL0_RACE/race_hud.c`): `L1`/`R1` + `LEFT`/`RIGHT` multiplies setting-slider steps by 10×; holding `CROSS` or `CIRCLE` accelerates credit roll-up by 10× and finish-banner animation by 3×.
- On-screen keyboard and key config (`src/RESIDENT/timed_state.c`, `src/OVL1_TITLE/title_control_bindings.c`): `START` jumps straight to OK; `L1`/`R1` shift the insertion cursor; holding `START` + `R1` in key configuration captures analog stick center and endpoints.
- Dead title-screen `START` flag (`src/OVL1_TITLE/title_menu_controller.c`): pressing `START` on the main title menu writes `g_overlay_transition_state[17] = 1`, a byte with zero readers anywhere in the codebase.

Proof: `src/OVL0_RACE/race_menu_loop.cpp`, `src/OVL0_RACE/camera_path.c`, `src/OVL0_RACE/camera_presets.c`, `src/OVL4_GTMENU/gtmenu_state_accessor.c`, `src/OVL4_GTMENU/gtmenu_panel_cursor.c`, `src/OVL0_RACE/race_settings_and_setup_menus.c`, `src/OVL0_RACE/race_results_pages.c`, `src/RESIDENT/timed_state.c`, `src/OVL1_TITLE/title_menu_controller.c`.

## Cut content and unused modes

### Four unlinked manufacturer cups and the 98.20% completion cap

Community lore often attributes the 98.20% completion cap in early NTSC releases to four cut drag-racing events left in the event table. Auditing all 248 entries of `g_gtmenu_sorted_event_names[248]` (`g_gtmenu_event_code_count = 248`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`) proves there are zero drag-racing codes in the table on any disc. Separating what the executable source proves from what per-disc menu archives govern makes the mechanism exact:

**Proved directly by executable source (`OVL4_GTMENU`, `OVL0_RACE`, `OVL1_TITLE`):**

- **Unclamped completion arithmetic and per-build denominator (`include/gt2_race_config.h`, `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`):** `GTMenuGetCompletionPercentHundredths()` counts every index `0..247` whose 4-bit completion nibble equals `1` and returns `count * 10000 / (g_gtmenu_event_code_count - GT2_EVENT_COUNT_EXCLUSIONS)` without clamping at `10000`. `GT2_EVENT_COUNT_EXCLUSIONS` is `25` under `GT2_DISC_ARCADE && !GT2_VIDEO_PAL` (early NTSC Arcade builds `SCPS-10116` and `SCUS-94455`, denominator `248 - 25 = 223`) and `29` on the late-December NTSC Simulation and PAL builds (`SCPS-10117` Rev 1, `SCUS-94488` Rev 2, `SCES-02380`, `SCES-12380`, denominator `248 - 29 = 219`). For `count = 219`, the function produces `219 * 10000 / 223 = 9820` (98.20%) under `- 25` and `219 * 10000 / 219 = 10000` (100.00%) under `- 29`; for `count = 221` under `- 29`, it produces `221 * 10000 / 219 = 10091` (100.91%).
- **25 structural non-recording slots enforced in code:**
  - 16 championship sub-race codes (`FREECHAMP0502..0505`, `GT30502..0505`, `GT50502..0505`, `GTW0502..0505`): `GranTurismoRaceLoop::step_post_race()` writes only the single series-header completion nibble (`0501`) upon series completion.
  - 6 license group headers (`LIA00`, `LIB00`, `LIC00`, `LIS00`, `LJA00`, `LJB00`): `GTMenuBuildLicenseTestSessionConfig()` sets `field_57c = -1`.
  - 3 Machine Test entries (`G400`, `G1000`, `GMAX`): `GTMenuBuildGEventSessionConfig()` sets `field_57c = -1`.
- **Presence of all four contested manufacturer codes in the 248-slot table:** `g_gtmenu_sorted_event_names[248]` contains `FPM0001` and `FPS0001` (Peugeot 206) alongside both `BVN0001`/`BVR0001` (Vauxhall) and `GON0001`/`GOR0001` (Opel).

**Established by per-disc menu and race archives inside `GT2.VOL` (not executable C source alone):**

- **Why single-language play tops out at `count = 219` (4 unreachable manufacturer events among the remaining 223 slots):** in the retail disc archives (`gtmenudat.dat` and `gtmode_race.dat.gz`), `FPM0001` and `FPS0001` retain race definitions in `gtmode_race.dat.gz` yet are unlinked from `gtmenudat.dat` across regions, and any single regional or language dealership links only one of Vauxhall (`BVN0001`/`BVR0001`) or Opel (`GON0001`/`GOR0001`), leaving the other pair unreachable under that menu configuration (`223 - 4 = 219` reachable events, matching the `- 25` -> `- 29` patch in `GT2_EVENT_COUNT_EXCLUSIONS`).
- **Why PAL reaches `count = 221` (`100.91%`):** on `europe/sim` (`SCES-12380`), switching the same save between UK English (`gtmenudat.dat` links Vauxhall `BVN0001`/`BVR0001`) and French/German/Italian/Spanish (`gtmenudat.dat` links Opel `GON0001`/`GOR0001`) exposes both pairs, letting the player complete 221 nibbles (`221 * 10000 / 219 = 10091`).

Proof: `include/gt2_race_config.h` (`GT2_EVENT_COUNT_EXCLUSIONS`), `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c` (`g_gtmenu_sorted_event_names`, `g_gtmenu_event_code_count`), `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c` (`GTMenuGetCompletionPercentHundredths`), `src/OVL0_RACE/gran_turismo_race_loop.cpp` (`step_post_race`), `src/OVL4_GTMENU/menu_name.c` (`GTMenuBuildLicenseTestSessionConfig`), `src/OVL1_TITLE/menu_car_parts.cpp` (`GTMenuBuildGEventSessionConfig`).

### `RaceDevelopment` and the unreachable replay cycler

`RaceDevelopment` (`src/OVL0_RACE/race_development.cpp`) subclasses `RaceViewLoop` without overriding any virtual methods, providing a bare-metal race harness (`cfg->mode_dispatch == 2`) with no pre-race menu, quick menu, results screen, or retry loop. Both `GTMenuCreateRaceSetupFromEvent()` and the dead helper `carprep_prepare_race_setup()` initialize `setup->kind[1] = 2`, yet every live retail caller immediately overwrites it to 0 (Arcade) or 1 (GT Mode), making `case 2:` unreachable in retail play. Likewise, `title_load_next_car_and_switch_overlay()` (`src/OVL1_TITLE/title_race_setup_dispatch.cpp`), which cycles `/replay/scea.*` / `scee.*` / `scei.*` directly into `OVL0_RACE`, has no reachable caller.

Proof: `include/race_development.h`, `src/OVL0_RACE/race_development.cpp`, `src/OVL1_TITLE/menu_race_selection.cpp`, `src/OVL3_CARPREP/carprep_setup.c`, `src/OVL1_TITLE/title_race_setup_dispatch.cpp`.

### Cut fourth Arcade difficulty, unused elevation display, and dormant 60 fps path

- Cut fourth Arcade difficulty (`A3S`–`A3C`): `arcade_is_fourth_level_available()` (`src/OVL2_ARCADE/arcade_record_and_text_menus.c`) unconditionally returns `0`, stranding a full 4-row difficulty layout in `arcade_init_level_menu()` (`src/OVL2_ARCADE/arcade_mode_and_class_menus.c`) and `"A3S"`/`"A3A"`/`"A3B"`/`"A3C"` race codes in `g_arcadeRaceCodeTable`.
- Unused course elevation field: every `course_specs` entry stores course elevation change (`fields[1]`) and `data-arcade.txd` defines `"HEIGHT"` / `"ELEVATION"`, yet `ArcadeRecordPair` skips it as `reserved`.
- Dormant 60 fps NTSC / 50 fps PAL physics mode: `race_set_rate(1)` (`src/OVL0_RACE/race_hooks.c`), `race_advance_elapsed_time()`, stop-zone timing (`car_check_test_failure_and_stop_zone()`), and a 60 fps particle-suppression hook (`if (interval < 2) return 0;` in `race_fade_pool_alloc_entry()`, `src/OVL0_RACE/race_draw_timer.cpp`) remain wired from Gran Turismo 1's Hi-Fi mode, while every retail GT2 session builder hardcodes `frame_interval = 2` (30 Hz NTSC / 25 Hz PAL).
- Europe's stranded second ending (`src/OVL5_MOVIE/psx_movie_loop.cpp`, `src/OVL2_ARCADE/arcade_record_and_text_menus.c`): on PAL, `g_arcade_record_options_list` shrinks from 2 movies to 1 (GT World League unlock only), `movie_entry_ending()` unconditionally plays Track 25 (`play_ending_movie_1`), `play_ending_movie_0()` is linked as dead code, and `g_movie_sector_offsets[]` drops Track 26 (27 entries vs 28 on NTSC).
- Unreferenced resident debug text API and early JP language menu: `debugTextPrintfAt()`, `drawDebugKernedStringAt()`, and `g_debug_text_context` (`src/RESIDENT/debug_text_and_gpu_utils.c`, `src/RESIDENT/runtime_hooks_tail.c`) are linked with zero callers; `"/carparam/gtmode_data_dev.dat.gz"` remains in `g_archive_paths[]` (`src/RESIDENT/volume_paths.cpp`); and `japan/arcade` (`SCPS-10116`) retains a plain-text `"TEST LANGUAGE SEL"` prototype page listing `"ITALIC"` instead of `"ITALIAN"`.

Proof: `src/OVL2_ARCADE/arcade_mode_and_class_menus.c`, `src/OVL2_ARCADE/arcade_record_and_text_menus.c`, `src/OVL2_ARCADE/arcade_dispatch.c`, `src/OVL2_ARCADE/arcade_record_view.c`, `src/OVL0_RACE/race_hooks.c`, `src/OVL0_RACE/race_draw_timer.cpp`, `src/OVL5_MOVIE/psx_movie_loop.cpp`, `src/RESIDENT/debug_text_and_gpu_utils.c`, `src/RESIDENT/volume_paths.cpp`, `src/OVL1_TITLE/title_menu_controller.c`.

### `"test"` track strings in the binaries are internal codenames for shipped courses

The `"test"` course strings found in the executables correspond directly to shipped retail tracks rather than unused debug tracks:

| Internal course string | Shipped retail course |
| --- | --- |
| `"testline"` / `"rev_testline"` / `"2p_testline"` | High Speed Ring |
| `"test_in2"` / `"rev_test_in2"` / `"2p_test_in2"` | Deep Forest Raceway |
| `"sprint2"` / `"rev_sprint2"` / `"2p_sprint2"` | Red Rock Valley Speedway |
| `"Gtest"` / `"reverse"` | Grindelwald (2P) / Grindelwald Reverse (1P) |
| `"tahiti_test7"` | Tahiti Maze |
| `"no_name_dirt"` / `"nn_dirt_2"` / `"nn_dirt_3"` | Smokey Mountain North / South / Green Forest Roadway |
| `"parma"` / `"new_parmaS"` / `"cart"` | Midfield Raceway / Apricot Hill / Motor Sports Land |

Proof: `src/OVL2_ARCADE/arcade_entries_and_courses_us_arcade.c`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `src/RESIDENT/volume_paths.cpp`.

## Verified bugs and quirks preserved in the retail code

### The garage corruption bug and its save-repair guard

In `g_race_block_base`, the three 164-byte Machine Test ranking tables (`+14984` 0–400m, `+15148` 0–1000m, `+15312..15475` Max Speed) sit immediately before Player 1's Garage at `+15476` (`garage->count`). Early NTSC pressings (`!GT2_BOUNDED_RANKING_SLOTS`: `SCPS-10116` and `SCUS-94455`) contained two adjacent out-of-bounds bugs:
1. `insert_ranked_record_if_better()` (`src/RESIDENT/save_records_and_garage.c`) executed `list->count++` unconditionally when inserting into a full 8-entry table, causing subsequent scans to shift words out of `base + 15476` and stamp `-1` into the Garage header.
2. `race_results_name_entry_update()` (`src/OVL0_RACE/race_results_pages.c`) called `strcpy` without bounds-checking the slot index (`index == 8` lands directly at `base + 15484` inside Garage car 0).

All four late-December builds (`GT2_BOUNDED_RANKING_SLOTS`) cap `list->count` at 8, route name entry through bounds-checked `set_name_slot_text()`, and add `if ((unsigned char)list->count > 8) list->count = 0;` on entry to repair saves already corrupted by NTSC Arcade.

Proof: `src/RESIDENT/save_records_and_garage.c` (`insert_ranked_record_if_better`, `set_name_slot_text`), `src/OVL0_RACE/race_results_pages.c` (`race_results_name_entry_update`), `src/BOOT/boot_game_state_defaults.c`.

### Rendering, audio, and math library bugs

- Stray `jal gpu_dma_sync` inside two GTE GT4 renderers: both `src/RESIDENT/model_render_gte.s` (`render_packed_model_gte`) and `src/OVL0_RACE/race_render_unclipped_sector_part.s` (`race_render_unclipped_sector_part`) execute `jal gpu_dma_sync; nop` instead of `cfc2 $2, $31` inside a GT4 midpoint subdivision projection loop, an identical defect present across all six retail builds.
- Broken Bresenham volume fade (`src/RESIDENT/seq_fade.c`): `seq_fade_tick()` decrements `f->err -= f->err_dec` and then tests `if (f->err_dec < 0)` instead of `if (f->err < 0)`. Because `err_dec = diff % ticks >= 0`, the fractional error correction branch never executes.
- In-place `TransposeMatrix3x3` silent no-op (`src/RESIDENT/matrix_gte.s`): `TransposeMatrix3x3(dst, src)` immediately branches to return on `beq $a1, $a0`, leaving the matrix untransposed if called in-place.
- Unbounded `arcade_record_*_get_signed_progress` wrap calculation (`src/OVL2_ARCADE/arcade_record_view.c`): both `arcade_record_pair_view_get_signed_progress()` and `arcade_lap_record_view_get_signed_progress()` compute a wrapped local `frame` (`if (frame < 0) frame += ARCADE_VIEW_FRAMES;`) and then return `view->frame * 128 / ARCADE_VIEW_FRAMES` instead of `frame`, leaving a dead wrap branch in the retail binary.

Proof: `src/RESIDENT/model_render_gte.s`, `src/OVL0_RACE/race_render_unclipped_sector_part.s`, `src/RESIDENT/seq_fade.c` (`seq_fade_tick`), `src/RESIDENT/matrix_gte.s` (`TransposeMatrix3x3`), `src/OVL2_ARCADE/arcade_record_view.c`.

### Physics, tire, and AI bugs

- Asymmetric cornering drag from hardcoded Front-Left wheel (`src/OVL0_RACE/car_drivetrain_tires_and_sim_init.c`): in `race_update_drivetrains_and_tire_forces()`, the induced-drag loop across `j = 0..3` reads `car->wheels[0].lateral` (Front-Left) on every iteration instead of `car->wheels[j].lateral`. Because FL loads in right turns and unloads in left turns, cornering scrub drag is asymmetric between left and right corners, and symmetric rear toe (`-toe` RL, `+toe` RR) cancels to zero scrub drag.
- `car->dt` instead of `inv_dt` on braking zero-crossing (`src/OVL0_RACE/car_drivetrain_tires_and_sim_init.c`): zeroing longitudinal velocity across zero multiplies `-car->speed` by Q16 `car->dt` (2184 at 30 Hz) through a Q12 multiply instead of `car->inverse_step` (122,880), applying `0.533 * (-speed)` (~56× too weak on NTSC, 37.5× on PAL) until the `< 1 km/h` stop snap catches it.
- Surviving Gran Turismo 1 roll-damper bug (`src/OVL0_RACE/car_suspension_and_gears.c`): `update_car_suspensions()` computes roll spring torque with `roll_lever_inv_inertia_f/r`, but roll damper torque uses `pitch_lever_inv_inertia_f/r` (3–6× larger pitch inertia), cutting effective roll damping by 40–70% and bypassing `race_clamp_scaled_spec_f59`'s 12,000 inertia floor.
- Unreachable wheelspin squeal and smoke branches (`src/OVL0_RACE/race_progress.c`): `race_update_car_feedback()` negates negative wheelspin slip into a positive integer (`slip = -slip >> 5`) before checking `if (slip < -128)` and branching on sign. That turns the dedicated wheelspin audio/smoke `else` branches into dead code and routes wheelspin through the braking-lockup formula (with extreme wheelspin producing `slip == 128`, bypassing `slip == 127` saturation checks).
- Stale Scratchpad `dt` in chase-camera smoothing (`src/OVL0_RACE/car_update_time_step.c`): `race_update_car_motion_and_orientation()` writes each car's `step` into `0x1F800000` in Loop 1, leaving the last car's time-dilated `dt` in scratchpad for all cars' visual/camera heading smoothing in Loop 2.
- AI out-of-bounds waypoint, uninitialized pit lookahead, and sector tie-break overwrite (`src/OVL0_RACE/car_course_line_pit_and_ai.c`, `src/OVL0_RACE/race_clock_and_sector_timing.c`): `race_update_ai_braking_and_throttle_scale()` indexes `entries[car->point_idx]` without clamping `point_idx == count`; `race_ai_compute_lookahead_vector()` ignores `0` returns from line interpolation; and same-frame sector crossing shifts `sector_crossing_times` without shifting `sector_crossing_car_indices`.

Proof: `src/OVL0_RACE/car_drivetrain_tires_and_sim_init.c`, `src/OVL0_RACE/car_course_line_pit_and_ai.c`, `src/OVL0_RACE/race_clock_and_sector_timing.c`, `src/OVL0_RACE/car_suspension_and_gears.c`, `src/OVL0_RACE/race_progress.c`, `src/OVL0_RACE/car_update_time_step.c`.

### Menu, career, and localization bugs

- 508 PS to 500 HP eligibility trap (`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `include/gt2_units.h`): `GTMenuCheckEventEntryEligibility()` enforces power caps in raw metric PS, while Western UI truncates both car power and event limit via `ps * 1000 / 1014`. Whenever `(p * 1000) % 1014 < 14` (for example 507 and 508 PS, which both format as 500 HP), a 508 PS car displays 500 HP yet is rejected (`-7`) from a 507 PS (500 HP) cap event.
- Event Synthesizer `"new_paramaS"` typo (`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`): Entry 7 of the 39-track random course table misspells Apricot Hill (`"new_parmaS"`) as `"new_paramaS"`, causing `find_course_id_by_name_and_flags()` to miss and silently fall back to course index 0.
- Exactly 100,000,000 credits prints `':'` (`src/RESIDENT/save_records_and_garage.c`, `src/OVL4_GTMENU/garage_list.c`): both `add_split_credits()` (`< 0x5f5e101`) and `GTMenuSumGarageCarCredits()` (`> 100000000`) carry only at 100,000,001; at 100,000,000 exactly, `low / 10000000 == 10` writes `'0' + 10 = ':'`.
- Ghost-load failure displays `"Saving data failed"` (`src/RESIDENT/menu_handlers.c`): `handle_single_car_replay_load()` returns state 15 (the save-retry prompt) on read failure instead of state 1 (generic error message), offering a Retry that jumps into writing.
- Pure-stock events still permit upgraded tires (`src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`): `GTMenu_MeetsStockSettingsRequirement()` checks 20 tuning slots while skipping front and rear tires.
- Silent prize-car loss at 100 garage cars (`src/RESIDENT/save_records_and_garage.c`, `src/OVL0_RACE/race_license_ui_and_result_transition.c`): full garages silently discard awarded prize cars, and all-gold license awards still flip `previouslyAllGold = 1`, permanently forfeiting the car on that save.
- US Arcade `"%dft"` track-length bug (`src/OVL2_ARCADE/arcade_record_view.c`, `arcade_dispatch_text.c`): prints raw meter values using a `"%dft"` format string on `usa/arcade` (reverted to `"%dm"` on `usa/sim`).
- Title autoload dead Slot-2 check (`src/OVL1_TITLE/title_menu_controller.c`): when Slot 1 has no save, `title_save_load_tick()` increments `g_title_save_load_slot` to 1 and immediately exits through states `1 -> 9 -> 10` without reading Slot 2.
- Shipped typos in retail strings: `"Alex Grifford - BIG DOG"` and `"Stereophonics - Bartender & The Theif"` (`src/RESIDENT/bgm_table.c`), `"/.cclatain"` (`src/RESIDENT/volume_paths.cpp`), `"new_paramaS"` (`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`), and `"ITALIC"` (`src/OVL1_TITLE/title_menu_controller.c`).

Proof: `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`, `src/OVL4_GTMENU/garage_list.c`, `src/RESIDENT/save_records_and_garage.c`, `src/RESIDENT/menu_handlers.c`, `src/OVL2_ARCADE/arcade_record_view.c`, `src/OVL1_TITLE/title_menu_controller.c`, `src/RESIDENT/bgm_table.c`, `src/RESIDENT/volume_paths.cpp`.

## Simulation and gameplay mechanics

### Rubber-banding scales individual cars' physics time-steps (`dt`)

Instead of inflating horsepower or grip, GT2's catch-up system scales each car's individual integration time-step `car->step` and `car->inverse_step` (`car_update_time_step()` in `src/OVL0_RACE/car_update_time_step.c`): leaders slow down by up to `409/4096` (~10% slow-motion) while trailers speed up by up to `409/4096` (~10% fast-forward; 2P battle accelerates the trailing human player by up to +15% or +20%). Setting `g_race_use_adjacent_rank_catchup` switches from player-relative scaling to an accordion rank-chain scaling each AI car against its neighbor in the standings.

Proof: `src/OVL0_RACE/car_update_time_step.c` (`car_update_time_step`, `race_simulation_step`), `src/OVL0_RACE/car_drivetrain_tires_and_sim_init.c`.

### 810 kg physics weight floor and massless car-to-car collisions

- 810 kg physics mass floor (`src/OVL0_RACE/race_car_performance.c`): `race_adjust_low_spec_f5a()` compresses cars under 900 kg via `600 + (value - 400) * 300 / 500`, and a late stability clamp `if (value < 750) value = 750;` sits directly above `if (value <= 400) return 600;`. That leaves `<= 400` unreachable and floors every lightweight car at 810 kg in physics regardless of displayed garage weight.
- Massless car-to-car collisions (`src/OVL0_RACE/car_update_time_step.c`): `race_resolve_car_collision_impulses()` weights opposite velocity impulses solely by the two cars' rubber-banding time scales (`car->scale`), ignoring vehicle mass so a kei car and a heavy coupe exchange equal momentum.

Proof: `src/OVL0_RACE/race_car_performance.c` (`race_adjust_low_spec_f5a`), `src/OVL0_RACE/car_update_time_step.c` (`race_resolve_car_collision_impulses`).

### Slipstream cuts downforce by 75% and does not check trailing heading

`race_update_car_pair_proximity()` (`src/OVL0_RACE/car_proximity_and_wall_collision.c`) builds slipstream whenever a lead car exceeds 100 km/h (`113800`) within a 1.0-second wake (capped at 100 m by the outer proximity cull), without checking the trailing car's heading; a car facing backwards or spinning in the wake still builds draft, and multiple lead cars sum additively. At full slipstream, `car_update_aerodynamic_forces()` (`src/OVL0_RACE/car_update_time_step.c`) scales both drag and front/rear downforce down to 25% (`race_aero_force_base = 1024`), directly reducing cornering downforce in a draft.

Proof: `src/OVL0_RACE/car_proximity_and_wall_collision.c` (`race_update_car_pair_proximity`), `src/OVL0_RACE/car_update_time_step.c` (`car_update_aerodynamic_forces`).

### Specialty powertrains, asphalt-only wear, dirt 50:50 override, and hardcoded BMW exclusions

- Prius Hybrid, CVT, and Mitsubishi AYC models (`src/OVL0_RACE/car_wheel_update.c`): Prius Hybrid (`mode == 1`) cuts the gasoline engine below 3 km/h, idles at 1000 RPM from 3–10 km/h, ramps linearly to `settings->limit` up to 130 km/h, and outputs separate electric-whine and gas-engine audio channels. Mitsubishi AYC (`mode 6`/`7`) biases left/right axle target speeds by ±12.5% above 10 km/h while applying +7/16 to one wheel and -9/16 to the other, costing 2/16 (12.5%) net braking drag whenever engaged. Any 1-gear car skips top-speed simulation and receives a hardcoded 180 km/h (`0x32028`) governor.
- Cold tire warm-up and asphalt-only wear (`src/OVL0_RACE/car_drivetrain_tires_and_sim_init.c`): tires begin at negative `wear` (`race_initial_tire_condition`) with reduced grip and warm up to peak grip at `wear == 0`. `drive_update_wear()` skips every non-zero surface (`if (wheel->surface) continue;`), so kerbs, grass, and dirt cause zero tire wear.
- Dirt courses override 4WD differentials (`src/RESIDENT/engine_curve.c`): on dirt (`course_entry[4] & 4`), `resolve_drivetrain_settings()` forces non-adjustable 4WD cars into a fixed 50:50 center split (`amount = 2048`), while AI steering lifts its peak-slip-angle clamp so rally opponents hold full drifts.
- 15-step analog pedals (`src/OVL0_RACE/race_input_control.c`, `src/OVL0_RACE/car_control.c`): live analog throttle and brake quantize to 4-bit nibbles (15 non-zero levels) to match the replay stream, then apply a 12.5% minimum floor (`((v * 7) >> 3) + 512`).
- Per-wheel bent-suspension damage (`src/OVL0_RACE/car_update_time_step.c`, `src/OVL0_RACE/car_proximity_and_wall_collision.c`): heavy wall impacts twist the struck wheel by up to `255/4096` of a circle (~22.4 degrees) until pitted, while `car_get_mode_rule_class()` exempts all AI and autopilot cars.
- HSV paint re-roll (`src/OVL3_CARPREP/carprep_setup.c`): `carprep_pick_model_and_color()` converts RGB555 paint swatches to HSV and re-rolls up to twice whenever saturation `hsv[1] <= 5` to avoid gray/white/black AI grids, while retaining a 3/32 (9.4%) chance of duplicate AI cars.
- Hardcoded 8-BMW exclusion list (`src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`, `src/OVL4_GTMENU/gt_menu.cpp`): `GTMenu_IsCarOutsideExclusionList()` explicitly lists 8 BMW 5-character car codes (`"gb0cn"`, `"gbc3n"`, `"gbc8n"`, `"gb28n"`, `"gb2cn"`, `"gb52n"`, `"gb74n"`, `"gb84n"`), routing them to modal `0x8000001e`.
- Prize-car RNG (`src/OVL0_RACE/race_post_race_retry_and_prize_pages.c`, `src/RESIDENT/random.c`): event prize selection hashes the raw VSync frame count (`disp_wait_vsync(0)`) through one step of `n = *state * 17 + 17; n ^ ((n << 16) | (n >> 16))` modulo candidate count.

Proof: `src/OVL0_RACE/car_wheel_update.c`, `src/OVL0_RACE/car_drivetrain_tires_and_sim_init.c`, `src/OVL0_RACE/car_proximity_and_wall_collision.c`, `src/RESIDENT/engine_curve.c`, `src/OVL0_RACE/race_input_control.c`, `src/OVL0_RACE/car_control.c`, `src/OVL3_CARPREP/carprep_setup.c`, `src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`, `src/OVL0_RACE/race_post_race_retry_and_prize_pages.c`, `src/RESIDENT/random.c`.

## Toolchain, hardware, and binary forensics

### `RESIDENT/CRUNTIME.LIB` was compiled with GCC 2.95.2

While every game C and C++ unit compiles under PsyQ 4.4's GCC 2.8.1 (`Build 4.0.0009`), the 17 own-code C runtime and heap units in `src/RESIDENT/CRUNTIME.LST` (`crt_init.c`..`hp_merge.c`) were compiled with PsyQ 4.6's GCC 2.95.2 (`19991024 Build 4.0.0030`). In `crt_vsprintf` (`src/RESIDENT/crt_vspr.c`), the retail binary schedules `lw $ra, 20($sp)` ahead of `sb $zero, 0($s0)`, a memory-disambiguation reorder that GCC 2.8.1 cannot produce because `base_alias_check` (`alias.c`) was introduced in EGCS / GCC 2.95. Compiling all 17 units with PsyQ 4.6's `CC1PSX.EXE` reproduces every byte identically across all six discs.

Proof: `src/RESIDENT/CRUNTIME.LST`, `src/RESIDENT/crt_vspr.c`, `src/RESIDENT/hp_merge.c`, and [building.md](building.md).

### Stackful gzip coroutines, GTE physics queries, and controller hardware paths

- Cooperative gzip coroutines via branch-delay-slot `$sp` pivot (`src/RESIDENT/inflate_stream.c`, `src/RESIDENT/inflate_resume.c`): `inflate_stream_start()` switches `$sp` to a private 1,004-word workspace stack inside the `jal` branch delay slot and yields via `setjmp`/`longjmp` (`g_inflate_worker_jmpbuf` / `g_inflate_caller_jmpbuf`), streaming decompression incrementally across frames without stalling VSync.
- GTE repurposed for physics and cameras (`src/OVL0_RACE/track_geometry_queries.c`, `src/OVL0_RACE/camera_path.c`): road surface detection runs 2D point-in-polygon via COP2 `NCLIP`; swept 4-corner wall collision packs segments into COP2 `MVMVA`; and camera vector normalization uses hardware `LZCS`/`LZCR` leading-zero counts.
- Namco JogCon force feedback and 1997 single-motor Dual Analog (`src/RESIDENT/pad_vibration.cpp`): `pad_update_directional_force()` encodes CW/CCW direction (`0x10`/`0x20`) + 4-bit torque (0..15) for the Namco JogCon wheel, while `pad_update_vibration_levels()` retains a `cnt == 1` branch for Sony's original 1997 single-motor Dual Analog controller.
- 8 MiB devkit `GT2.OVL` RAM cache (`src/BOOT/boot_overlay_loader.c`): probing memory above 2 MiB allows 8 MiB PlayStation development units to preload the entire `GT2.OVL` into upper RAM (`0x80200000+`), bypassing CD seeks during overlay switches.
- `GT2.OVL` `gzip -9` round-trip (35/36 exact): re-packing all 36 unpacked overlays with GNU `gzip -9 -n` reproduces 5 of 6 `GT2.OVL` containers (35 of 36 overlays) byte for byte; only `japan/arcade` `OVL0_RACE.bin` shows a 1-byte final deflate block difference between 1999 GNU `gzip 1.2.4` and modern GNU `gzip`.

Proof: `src/RESIDENT/inflate_stream.c`, `src/RESIDENT/inflate_resume.c`, `src/OVL0_RACE/track_geometry_queries.c`, `src/OVL0_RACE/camera_path.c`, `src/RESIDENT/pad_vibration.cpp`, `src/BOOT/boot_overlay_loader.c`, and [build-identities.md](build-identities.md).
