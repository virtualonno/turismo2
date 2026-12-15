# Title Shell and Gran Turismo Career Mode (`OVL1_TITLE` & `OVL4_GTMENU`)

`OVL1_TITLE` hosts the title screen, attract demos, options, replay theater, and save/trade tools for both discs, while `OVL4_GTMENU` drives Gran Turismo Mode's world map, dealerships, 100-car garage, 600-day used-car cycle, tuning shops, 248-event career, Event Synthesizer, and 60-test License Center.

## Title Screen and Cross-Overlay Handoff (`OVL1_TITLE`)

`BaseMenu` (`include/base_menu.h`, `src/OVL1_TITLE/base_menu.cpp`) subclasses `psxViewLoopDoubleBuffer` with a 16-deep page stack (`m_page_stack[16]`) and vertical slide-and-fade transitions (`16` frames on NTSC, `13` on PAL). Cross-overlay routing passes through the persistent 32-byte `g_overlay_transition_state` record (`src/RESIDENT/overlay_bss_clear.c`: `ready`, `mode`, `g_race_next_overlay`, `choice`, `action`).

`title_run_main_menu()` (`src/OVL1_TITLE/title_race_setup_dispatch.cpp`) executes first-boot Memory Card autoload and the European 5-language flag selector (replacing `japan/arcade`'s `!GT2_HAS_LANGUAGE_SPRITES` plain-text `"TEST LANGUAGE SEL"` debug menu in `src/OVL1_TITLE/title_menu_controller.c`), then runs the 6-item main menu (idle attract timeout `15 s` = `900` NTSC / `750` PAL frames):

- **`0` Start Game:** switches to `OVL2_ARCADE` (`overlay_return(2)`) on Arcade discs or `OVL4_GTMENU` (`overlay_return(4)`) on GT Mode discs.
- **`1` Replay Theater:** load, edit/rename/delete, copy Slot 1 to Slot 2 (`title_save_menu.c`, `title_state.c`), and demo replays.
- **`2` Options:** 5-tab settings and dual-controller analog calibration (`title_selection.c`, `title_entries.c`).
- **`3` / `4` Save & Load Game:** pushes timer pages (`g_title_menu_buffer_page_data`, `g_title_card_menu_page_data`) that delegate to resident Memory Card transition modes `4` and `5`.
- **`5` Trade / Merge / GT1 Import (`title_row_menu.c`, `title_menu_data.c`):** buy cars from another GT2 card, merge course/license/Machine Test records, or import B and A licenses from a Gran Turismo 1 save.
- **`6` Attract Mode:** Arcade discs play `OVL5_MOVIE` every 4th idle cycle and demo replays otherwise; GT Mode discs play demo replays only.

## GT Mode Entry and View Loops (`OVL4_GTMENU`)

`GTMenuRunAndDispatchSession()` (`src/OVL1_TITLE/menu_car_parts.cpp`, linked into `OVL4_GTMENU` by `config/gt2/OVL4_GTMENU.LNK`) bootstraps career mode:

1. Inflates localized GT Mode strings (`data-gt.txd`), builds the 256-entry first-character lookup `g_gtmenu_event_name_char_index` over all `248` sorted event names, initializes the `0xC800`-byte regional car availability table (`g_gtmenu_car_availability_table`), and loads car color/variant strings into `g_gtmenu_text_table` (UTF-16 in `GT2_LOCALE_JP`, 8-bit in Western builds).
2. Loads and regionally filters the active 10-day lineup of 39 used-car lists (`gtmenu_load_and_filter_car_lists(day / 10 % 60, g_gtmenu_car_data_buffer)`).
3. Loads the 800 KiB (`0xC8000` B) car-data table directory into `g_gtmenu_car_data_buffer` and the event directory into `g_gtmenu_shared_arena`, then builds the event tables (`GTMenuBuildEventTables()`).
4. Runs `GTMenu`, transitions through the 13-frame gray wipe `GTLoadingMenu`, and dispatches on `g_overlay_transition_state.action`:
   - `4` (or default): return to `OVL1_TITLE`.
   - `3`: launch a demo/preview race in `OVL0_RACE`.
   - `2`: launch the selected event into `OVL0_RACE` — advancing Game Day (`stats[16]++`) for races and license tests (`L*`), skipping day advance for Machine Tests (`G400`/`G1000`/`GMAX`), preloading all-gold license prizes or race prize cars, and running **`GTBattleMenu`** before Event Synthesizer races (`FREERACE*`/`FREECHAMP*`).

Three `psxViewLoopDoubleBuffer` subclasses operate inside `OVL4_GTMENU`:

- **`GTMenu` (`src/OVL4_GTMENU/gt_menu.cpp`, `gtmenu_panel_cursor.c`):** carves `g_gtmenu_shared_arena[0x2C4C0]` into primitive, text, and panel work buffers across 3 ordering-table layers (cursor/HUD, 3D car preview, panels). `m_sub_mode` switches among free spring-damped cursor (`0`), garage list (`1`), used-car list (`2`), and Car Wash turntable spin (`3`); selections route through `gtmenu_handle_panel_action()` and the 8-stage `GtMenuRecord` transaction machine.
- **`GTLoadingMenu` (`gt_menu.cpp`):** 13-frame neutral wipe.
- **`GTBattleMenu` (`src/OVL4_GTMENU/gt_battle_menu.cpp`, `gtmenu_stats_and_battle_loader.c`):** Event Synthesizer opponent builder. Scans up to `1,500` cars from `override_table_directory`, binary-insertion-sorts by `weight * 300000 / (power * power)` (or `35001` when `power == 0`), steps backward by `20`, `50`, or `80` slots (`g_gtmenu_free_race_battle_params`), and gathers `30`–`40` unmodified road opponents.

## The 100-Car Garage

`g_game_state` (`g_race_block_base`) reserves two identical `16,424`-byte (`0x4028`) garage slots (`src/BOOT/boot_game_state_defaults.c`, `src/OVL4_GTMENU/gtmenu_entries.c`): the persisted **Home Garage** (`slots[0]` at `+0x3C74`) and the RAM-only **Guest Garage** (`slots[1]` at `+0x7C9C`, loaded in Arcade Mode from a second card). Each garage holds `short count` (`0..100`), `CarMenuEntry entries[100]` (`164` B each), `int credits` (clamped to `[0, 99,999,999]` by `adjust_clamped_eight_digit_total()`), and `short selected` (`-1` = none).

| `CarMenuEntry` Offset | Size | Field | Layout & Semantics |
| --- | ---: | --- | --- |
| `+0x00` | `4` B | `id` | Encoded 5-character base car ID |
| `+0x04` | `4` B | `variant` | Paint color / livery variant code |
| `+0x08` | `132` B | `settings` | Equipped parts, tuning setup, wheel code (`+0x08`), maker ID (`+0x81`) |
| `+0x8C` | `4` B | `paint` | Visual body ID (overwritten by Racing Modification) |
| `+0x90` | `4` B | `price` | Cumulative invested credits (shown on Status screen; unused when selling) |
| `+0x94` | `2` B | `weight` | Bits `0..12` kg (`& 0x1FFF`); bits `13..15` drivetrain (`0` FR, `1` FF, `2` 4WD, `3` MR, `4` RR) |
| `+0x96` | `2` B | `torque` | Peak torque (`dyno[2]`) |
| `+0x98` | `2` B | `power` | Bits `0..13` internal metric PS (`& 0x3FFF`); bit `15` `[R]` Racing Modification flag |
| `+0x9A` | `7` B | `colors[7]` | 56-bit owned-parts bitmap (`bits[part >> 3] & (1 << (part % 8))`) |
| `+0xA2` | `2` B | `washDirt` | `Q12` off-road dirt accumulator (`0` clean .. `3276` max) |

- **Scratchpad instantiation:** `gtmenu_init_car_entry()` builds physics settings and dyno curves directly inside Scratchpad (`0x1F800000` / `0x1F8001C0`) to avoid stack pressure.
- **Full-garage behavior:** dealership purchases (`GTMenu_CheckCarPurchase()`) reject `count == 100`, whereas race and license prize cars call `append_ranking_table()` (`src/RESIDENT/save_records_and_garage.c`), which returns `0` and silently forfeits the prize when the garage is full.

## Dealerships, Economy, Tuning, Wheels and Car Wash

- **Used-car 600-day cycle (`gtmenu_item_list.c`):** indexes `(game_day / 10) % 60` into the regional used-car archive across `39` dealer lists and compacts out cars failing `is_car_available_in_current_region()`.
- **Resale value (`GTMenu_SellGarageCar()`):** always pays **`GTMenu_GetCarPurchasePrice(car_id) / 4`** (`25%` of the car's new Table-30 base price), ignoring used-car discounts, prize status, and invested tuning parts.
- **Tuning (`GTMenuMapPartToSettingAndGrade`, `GTMenu_CheckPartPurchase`):** maps `50` part IDs (`0..49`) onto `23` part groups inside the matching manufacturer's shop. Weight Reduction enforces sequential prerequisites (`18 -> 19 -> 20 -> 34` Racing Modification); NA (`group 13`) and Turbo (`group 15`) are mutually exclusive (`save_records_and_garage.c`). Racing Modification checks Table 5 slots `1..4` (supporting up to 4 selectable liveries) and sets bit 15 (`[R]`) of `entry->power`.
- **Wheel Shop (`gt_menu.cpp`, `gtmenu_garage_parts_and_shop.c`):** fixed `2,000` Cr (`200,000` Yen JP), across 9 wheel brands (`g_gtmenu_wheel_prefixes`: BBS, Bridgestone, Dunlop, Enkei, Falken, OZ, Rays, Speedline, Yokohama), with 8 excluded car IDs (`GTMenu_IsCarOutsideExclusionList()`).
- **Car Wash (`gt_menu.cpp`, `race_progress.c`, `race_session.c`):** costs `50` Cr (`5,000` Yen JP) and runs a 64-frame turntable spin before clearing `washDirt`. In-race dirt accumulates **only on off-road surfaces (`surface` `2..5`)**, capping at `480,000` (`washDirt = 3276`, scaling gloss linearly from `64` down to `12` in GTMenu and `96` down to `19` in race); tarmac driving never dirties a car.

## Event Eligibility, Prizes, Licenses and Completion Percentage

`g_gtmenu_event_records[248]` (`src/OVL4_GTMENU/gtmenu_work.c`, selected key held in `g_gtmenu_selected_event_name`) unpacks prizes, requirements, power caps (in raw internal PS), and slices into the `1,000`-entry whitelist `g_gtmenu_event_eligible_car_ids`. `GTMenuCheckEventEntryEligibility()` enforces nine ordered checks:

1. Active car selected (`selected >= 0`).
2. **Western-only League gates (`#if !GT2_LOCALE_JP`):** `PFL*`/`EPL*` require winning all `16` National League events; `GTW*` requires winning all `6` `PFL` + `EPL` events. Absent in Japanese builds.
3. Dirt Tires owned (`part 45`; auto-swapped onto front/rear on rally entry and reverted on tarmac by `GTMenu_UpdatePart45Installation()`).
4. License grade (`6 - GTMenuGetHighestCompletedLicenseGroup()`).
5. Drivetrain (`FF`, `FR`, `MR`, `RR`, `4WD`).
6. Aspiration (NA-only or Turbo-only).
7. Modification (no RM, RM required, or Pure Stock via `GTMenu_MeetsStockSettingsRequirement()`, which checks 20 non-tire tuning slots and leaves upgraded tires legal).
8. Power cap (`(car->power & 0x3FFF) <= limit` in raw metric PS — even where Western UI displays truncated HP).
9. Car-ID whitelist membership (nationality, maker, one-make, K-car, 80s, wagon).

Championship points (`g_race_points_by_place` in `src/OVL0_RACE/race_timing.c`) award `{ 8, 6, 4, 3, 2, 1 }` for 1st–6th with tie-breaks favoring lower car index (Player 1). Prize cars draw uniformly via VSync counter (`race_vsync_random_below()`).

### License Tests (`6 × 10` Table) and Mercy Pass

License records live at `g_race_block_base + 0x1418` (`6` groups `S/IA/IB/IC/A/B` × `10` tests × `164` B `RankTable`, holding `rank`, `attempts`, five lap/split records, and five driver names). `race_update_license_test_rank()` (`src/OVL0_RACE/race_license_ui_and_result_transition.c`) grades `0` unpassed, `1` **Kid / mercy pass** (awarded only once `attempts >= testSetup[48]`), `2` Bronze, `3` Silver, and `4` Gold, preserving `max(old, new)`. Passing all 10 tests in group `g + 1` unlocks group `g`; achieving Gold on all 10 tests awards that license's preloaded prize car (`"LIS00"`..`"LJB00"`).

### Completion Percentage (`GTMenuGetCompletionPercentHundredths`)

Completion counts 4-bit nibbles equal to `1` across all `248` event slots in `g_gtmenu_sorted_event_names[248]` (stored inside the `NibbleTable` at `g_race_block_base + 184`, with the nibble bytes starting at `+0x118`; license tests and Machine Tests never write these nibbles). Out of `248` entries, `29` are unreachable on any single region/language save: `25` structurally non-winnable keys (`16` championship sub-race legs `FREECHAMP0502..0505`, `GT30502..0505`, `GT50502..0505`, `GTW0502..0505`; `6` license group headers `LIA00`..`LJB00`; `3` Machine Tests `G400`/`G1000`/`GMAX`) plus `4` unreachable manufacturer one-make cups (**`2` cut Peugeot 206 cups** `FPM0001`/`FPS0001` unlinked from `gtmenudat.dat` in all regions, and **`2` region-swapped Vauxhall / Opel Tigra cups** `BVN0001`/`BVR0001` vs. `GON0001`/`GOR0001`, where any single regional dealership exposes only one brand). Event Synthesizer entries (`FREERACE01..03` and `FREECHAMP0501`) remain completable and are part of the `219` winnable events:

- `GT2_EVENT_COUNT_EXCLUSIONS == 25` (`GT2_DISC_ARCADE && !GT2_VIDEO_PAL`, USA Arcade Rev 1 & Japan Arcade): divides by `248 - 25 = 223` -> winning all `219` reachable events yields `219 * 10000 / 223 = 9820` (**`98.20%`**).
- `GT2_EVENT_COUNT_EXCLUSIONS == 29` (USA Sim Rev 2, Japan Sim Rev 1, both EU discs): patches the denominator to `248 - 29 = 219` -> **`100.00%`** (and on `europe/sim`, switching between UK English Vauxhall and Continental Opel without clamping lets one save complete `221` events for `221 * 10000 / 219 = 10091`, **`100.91%`**; see [findings.md](../findings.md#cut-content-unused-modes-and-debunked-lore)).
