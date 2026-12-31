---
schema: monograph.findings.v1
slug: hidden-mechanics-and-cut-content
title: Hidden mechanics and cut content
kind: unused-content
status: evidenced
basis: [source, build-diff, retail-media]
builds: [japan-arcade, usa-arcade, japan-sim, europe-arcade, europe-sim, usa-sim]
order: 40
---

# Hidden mechanics and cut content

Gran Turismo 2's six retail discs ship multiple live yet undocumented progression mechanics
alongside unreachable developer harnesses, cut Arcade difficulty tiers, dormant 60 fps Gran Turismo
1 Hi-Fi hooks, and internal course codenames. Every item below is anchored directly in the matched
executables and retail archive metadata.

## Hidden progression mechanics

### Live fourth license-test passing grade behind GET KIDS PRIZE

`"GET KIDS PRIZE!"` is a live fourth passing grade (`rank == 1`) sitting beneath Bronze
(`rank == 2`), Silver (`rank == 3`), and Gold (`rank == 4`). Every license test stores four packed
target times (`race_decode_record_time_ms()` in `src/OVL0_RACE/physics/car_update_control_and_recording.c`), though the
pre-test briefing (`race_load_license_test_info()`) and in-race HUD (`src/OVL0_RACE/hud/race_hud_race_display_and_sprites.c`)
only display thresholds 1 (Gold), 2 (Silver), and 3 (Bronze).

- **Trigger and persistence:** Each of the 60 license test records (6 × 10 × 164 B starting at
  `g_race_block_base + 5144`) stores `entry[1]` (`rank`) and `entry[2]` (`attempts`, saturating at
  255 and saved to the Memory Card). If a player with `rank == 0` completes a test cleanly (no
  disqualification) slower than Bronze yet faster than the hidden fourth threshold,
  `race_update_license_test_rank()` increments `entry[2]` silently while the HUD displays `FAILED`.
  On the clean run where `entry[2] + 1 == testSetup[48]`, `race_hud_draw_finish_results()` animates
  a dedicated 84×84 square badge (`g_race_finish_square_banner`, distinct from the 128×84
  Gold/Silver/Bronze banners), prints the Kids Prize banner, and awards `rank = 1`.
- **Progression credit and UI:** `race_license_group_all_passed()`, `GTMenuIsLicenseGroupComplete()`,
  and `arcade_is_course_group_available()` all test `rank == 0`, so Kids Prize passes count toward
  full licenses, GT Mode event gates, and Arcade track unlocks (while `race_license_group_all_gold()`
  still requires `rank == 4` for all-gold prize cars). Dedicated Kids Prize icons render in both
  `g_license_rank_icons[0]` and `g_gtmenu_icons_24x24[0]`, and the GT Mode Status Screen displays
  the player's Kids Prize count via widget 203 (`GTMenuCountLicenseTestsByGrade(1)`).
- **Regional string migration and PAL rebalance:** On `japan/arcade` (`SCPS-10116`), `"GET KIDS PRIZE!"`
  lives in `OVL0_RACE` `.data` (`race_kids_prize_label`). Later discs move it into
  `/.text/data-race.txd` across all 7 languages (`"GET KIDS PRIZE!"`, `"KIDS PRIZE ACQUIRED!"`,
  `"VOUS AVEZ GAGNE LE PRIX ENFANTS !"`, `"KINDERPREIS GEWONNEN!"`, `"PREMI VINTI DA BAMBINI!"`,
  and Spanish, where `usa/arcade` shipped a stray `\xa3` byte fixed on later discs). In the retail
  license tables, Japan and North America require 10/20/30 attempts for B through IA and 5 attempts
  for all 10 Super License tests; Europe lowers every 30-attempt test to 20 while raising all 10
  Super License tests from 5 to 10.

Basis: source, build-diff, retail-media
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/hud/race_hud_countdown_results_and_gauges.c`, `race_hud_draw_finish_results()`, `src/OVL0_RACE/results/race_license_ui_and_result_transition.c`, `race_update_license_test_rank()`, `race_license_group_all_passed()`, `race_license_group_all_gold()`, `g_race_finish_square_banner`, `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `race_decode_record_time_ms()`, `src/OVL0_RACE/menus/race_pause_menu.c`, `race_kids_prize_label`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `GTMenuIsLicenseGroupComplete()`, `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`, `GTMenuCountLicenseTestsByGrade()`, `src/OVL4_GTMENU/gtmenu_panel_renderer_and_anim.c`, `GTMenuDrawDynamicPanelContent()`, `src/OVL4_GTMENU/gt_menu.cpp`, `g_gtmenu_icons_24x24`.

### Five Normal-difficulty wins unlock Arcade Reverse tracks

Reverse road tracks in Arcade Mode require clearing a course on `Difficult` (progress bit 2) in
addition to its license gate. However, `update_progress_flags_and_count()`
(`src/RESIDENT/save/save_records_and_garage.c`) packs a 3-bit Normal-win counter inside bits 3..5 of
each course's progress byte: every time the player wins a course on `Normal` (`mask == 2`) without
holding bit 2, the counter increments; upon reaching 5, the function sets bit 2 (`*p |= 4`),
granting the Difficult trophy and unlocking the Reverse track without ever racing on Difficult.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/save/save_records_and_garage.c`, `update_progress_flags_and_count()`, `src/OVL0_RACE/results/race_results_pages.c`, `src/OVL2_ARCADE/car/arcade_entries_and_courses_us_arcade.c`.

## Unreachable developer modes and cut features

### RaceDevelopment harness and the unreachable replay cycler

`RaceDevelopment` (`src/OVL0_RACE/session/race_development.cpp`) subclasses `RaceViewLoop` without
overriding any virtual methods, implementing a bare-metal developer race harness
(`cfg->mode_dispatch == 2`) that skips pre-race menus, `QuickMenu`, results screens, and retry
loops. Both `GTMenuCreateRaceSetupFromEvent()` and the dead helper `carprep_prepare_race_setup()`
initialize `setup->kind[1] = 2`, yet every live retail caller overwrites it to `0` (Arcade) or `1`
(GT Mode), making `case 2:` unreachable in retail play. Likewise,
`title_load_next_car_and_switch_overlay()` (`src/OVL1_TITLE/race/title_race_setup_dispatch.c`), which
cycles `/replay/scea.*` / `scee.*` / `scei.*` straight into `OVL0_RACE`, has zero live callers.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/race_development.h`, `src/OVL0_RACE/session/race_development.cpp`, `src/OVL1_TITLE/race/menu_race_selection.c`, `GTMenuCreateRaceSetupFromEvent()`, `src/OVL3_CARPREP/carprep_setup.c`, `carprep_prepare_race_setup()`, `src/OVL1_TITLE/race/title_race_setup_dispatch.c`, `title_load_next_car_and_switch_overlay()`.

### Cut fourth Arcade difficulty tier, unused elevation field, and dormant 60 fps path

Three partially wired features survive across all six discs:
- **Cut fourth Arcade difficulty (`A3S`–`A3C`):** `arcade_is_fourth_level_available()`
  (`src/OVL2_ARCADE/records/arcade_record_and_text_menus.c`) unconditionally returns `0`, stranding a
  4-row difficulty layout in `arcade_init_level_menu()` (`src/OVL2_ARCADE/menu/arcade_mode_and_class_menus.c`)
  and `"A3S"`/`"A3A"`/`"A3B"`/`"A3C"` race codes in `g_arcadeRaceCodeTable`.
- **Unused course elevation field:** Every `course_specs` entry stores elevation change
  (`fields[1]`) and `data-arcade.txd` defines `"HEIGHT"` / `"ELEVATION"`, yet `ArcadeRecordPair`
  skips the slot as reserved.
- **Dormant 60 fps NTSC / 50 fps PAL physics mode:** `race_set_rate(1)`
  (`src/OVL0_RACE/render/race_simulation_and_audio.c`), `race_advance_elapsed_time()`, stop-zone timing
  (`car_check_test_failure_and_stop_zone()`), and a 60 fps particle-suppression hook
  (`if (interval < 2) return 0;` in `race_fade_pool_alloc_entry()`, `src/OVL0_RACE/session/race_draw_timer.cpp`)
  remain wired from Gran Turismo 1's Hi-Fi mode, while every retail GT2 session builder hardcodes
  `frame_interval = 2` (30 Hz NTSC / 25 Hz PAL).

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL2_ARCADE/records/arcade_record_and_text_menus.c`, `arcade_is_fourth_level_available()`, `src/OVL2_ARCADE/menu/arcade_mode_and_class_menus.c`, `arcade_init_level_menu()`, `src/OVL2_ARCADE/menu/arcade_dispatch.c`, `src/OVL2_ARCADE/records/arcade_record_view.c`, `src/OVL0_RACE/render/race_simulation_and_audio.c`, `race_set_rate()`, `src/OVL0_RACE/session/race_draw_timer.cpp`, `race_fade_pool_alloc_entry()`, `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `car_check_test_failure_and_stop_zone()`.

### Unreferenced debug text API, prototype JP language menu, and shipped string typos

- **Dead resident debug text API:** `debugTextPrintfAt()`, `drawDebugKernedStringAt()`, and
  `g_debug_text_context` (`src/RESIDENT/render/debug_text_and_gpu_utils.c`,
  `src/RESIDENT/runtime/runtime_hooks_tail.c`) are linked into `RESIDENT` across all six discs with zero
  callers, alongside the unreferenced dev path `"/carparam/gtmode_data_dev.dat.gz"` in
  `g_archive_paths[]` (`src/RESIDENT/cd/volume_paths.cpp`).
- **Prototype JP language menu:** `japan/arcade` (`SCPS-10116`) retains a plain-text
  `"TEST LANGUAGE SEL"` prototype page in `src/OVL1_TITLE/menu/title_menu_controller.c` listing
  `"ITALIC"` instead of `"ITALIAN"`.
- **Shipped typos in retail strings:** `"Alex Grifford - BIG DOG"` and
  `"Stereophonics - Bartender & The Theif"` (`src/RESIDENT/audio/bgm_table.c`), `"/.cclatain"`
  (`src/RESIDENT/cd/volume_paths.cpp`), `"new_paramaS"`
  (`src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`), and `"ITALIC"` (`SCPS-10116`).

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/render/debug_text_and_gpu_utils.c`, `debugTextPrintfAt()`, `drawDebugKernedStringAt()`, `src/RESIDENT/runtime/runtime_hooks_tail.c`, `src/RESIDENT/cd/volume_paths.cpp`, `src/OVL1_TITLE/menu/title_menu_controller.c`, `src/RESIDENT/audio/bgm_table.c`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`.

## Internal codenames, RNG, and exclusion tables

### Shipped courses behind internal test track codenames

The `"test"` course identifiers embedded in the retail executables are Polyphony Digital's internal
codenames for shipped retail courses rather than cut debug tracks:

| Internal course string | Shipped retail course |
| --- | --- |
| `"testline"` / `"rev_testline"` / `"2p_testline"` | High Speed Ring |
| `"test_in2"` / `"rev_test_in2"` / `"2p_test_in2"` | Deep Forest Raceway |
| `"sprint2"` / `"rev_sprint2"` / `"2p_sprint2"` | Red Rock Valley Speedway |
| `"Gtest"` / `"reverse"` | Grindelwald (2P) / Grindelwald Reverse (1P) |
| `"tahiti_test7"` | Tahiti Maze |
| `"no_name_dirt"` / `"nn_dirt_2"` / `"nn_dirt_3"` | Smokey Mountain North / South / Green Forest Roadway |
| `"parma"` / `"new_parmaS"` / `"cart"` | Midfield Raceway / Apricot Hill / Motor Sports Land |

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL2_ARCADE/car/arcade_entries_and_courses_us_arcade.c`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `src/RESIDENT/cd/volume_paths.cpp`.

### VSync prize-car RNG, HSV paint re-roll, and hardcoded 8-BMW wheel exclusions

Three data-driven rules govern rewards, AI grids, and wheel customization across all six discs:
- **VSync prize-car RNG:** Event prize selection (`race_vsync_random_below()` in
  `src/OVL0_RACE/results/race_post_race_retry_and_prize_pages.c`) feeds the live VSync frame count
  (`disp_wait_vsync(0)`) into one step of `next_seeded_random()` (`src/RESIDENT/runtime/random.c`:
  `n = *state * 17 + 17; n ^ ((n << 16) | (n >> 16))`) modulo candidate count — the exact same
  `17s + 17` halfword-XOR LCG core later reused in Gran Turismo 3.
- **HSV paint re-roll (`OVL3_CARPREP`):** `carprep_pick_model_and_color()`
  (`src/OVL3_CARPREP/carprep_setup.c`) converts RGB555 paint swatches to HSV
  (`carprep_rgb555_to_hsv()`) and re-rolls up to twice whenever saturation `hsv[1] <= 5` to keep AI
  grids colorful, while retrying duplicate AI models with probability 29/32 (`(r & 31) < 29`,
  leaving a ~9.4% chance of duplicate cars).
- **Hardcoded 8-BMW wheel exclusion list:** `GTMenu_IsCarOutsideExclusionList()`
  (`src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`, routed to modal `0x8000001e` in `gt_menu.cpp`)
  hardcodes eight 5-character BMW car codes (`"gb0cn"`, `"gbc3n"`, `"gbc8n"`, `"gb28n"`, `"gb2cn"`,
  `"gb52n"`, `"gb74n"`, `"gb84n"`) barred from aftermarket wheel swaps.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/results/race_post_race_retry_and_prize_pages.c`, `race_vsync_random_below()`, `src/RESIDENT/runtime/random.c`, `next_seeded_random()`, `src/OVL3_CARPREP/carprep_setup.c`, `carprep_pick_model_and_color()`, `carprep_rgb555_to_hsv()`, `src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`, `GTMenu_IsCarOutsideExclusionList()`, `src/OVL4_GTMENU/gt_menu.cpp`.
