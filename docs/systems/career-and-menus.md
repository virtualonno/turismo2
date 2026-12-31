# Title shell and Gran Turismo Career Mode

`OVL1_TITLE` hosts the title screen, attract demos, options, replay theater, and save/trade tools
for both discs, while `OVL4_GTMENU` drives Gran Turismo Mode's world map, regional dealerships,
100-car garage, 600-day used-car cycle, tuning shops, Wheel Shop, Car Wash, 248-event career, Event
Synthesizer, and 60-test License Center.

## Title screen and cross-overlay handoff

`BaseMenu` (`include/base_menu.h`, `src/OVL1_TITLE/menu/base_menu.cpp`) subclasses
`psxViewLoopDoubleBuffer` with a 16-deep page stack (`m_page_stack[16]`) and vertical
slide-and-fade transitions (`GT2_FADE_OUT_FRAMES`: 16 frames NTSC, 13 PAL). Cross-overlay routing
passes through the persistent 32-byte `g_overlay_transition_state` record
(`src/RESIDENT/boot/overlay_bss_clear.c`: `ready`, `mode`, `g_race_next_overlay`, `choice`, `action`).

`title_run_main_menu()` (`src/OVL1_TITLE/race/title_race_setup_dispatch.c`) executes first-boot Memory
Card autoload (`title_save_load_tick()` in `title_menu_controller.c`) and the European 5-language
flag selector (replacing `japan/arcade`'s `!GT2_HAS_LANGUAGE_SPRITES` plain-text
`"TEST LANGUAGE SEL"` prototype), then runs the 6-item main menu (idle attract timeout 15 s: 900
NTSC / 750 PAL frames):

- **0 (Start Game):** Switches via `overlay_switch_to_default_entry()` (`overlay_return` linker alias) to `OVL2_ARCADE` (slot 2) on Arcade discs or `OVL4_GTMENU` (slot 4) on GT Mode discs (`GT2_TITLE_START_OVERLAY`).
- **1 (Replay Theater):** Load, edit/rename/delete, copy Slot 1 to Slot 2 (`title_save_menu.c`,
  `title_state.c`), and play demo replays.
- **2 (Options):** 5-tab audio/display/key-binding settings and dual-controller analog calibration
  (`title_selection.c`, `title_entries.c`, `title_control_bindings.c`).
- **3 / 4 (Save & Load Game):** Pushes timer pages (`g_title_menu_buffer_page_data`,
  `g_title_card_menu_page_data`) delegating to resident Memory Card transition modes 4 and 5.
- **5 (Trade / Merge / GT1 Import; `title_row_menu.c`, `title_menu_data.c`):** Buy cars from
  another GT2 card, merge course/license/Machine Test records, or import B and A licenses from a
  Gran Turismo 1 save.
- **6 (Attract Mode):** Arcade discs play `OVL5_MOVIE` every fourth idle cycle and demo replays
  otherwise; GT Mode discs play demo replays only.

## GT Mode entry and view loops

```mermaid
flowchart LR
    TITLE["OVL1_TITLE BaseMenu (16-deep page stack, autoload, EU 5-lang)"] -->|"overlay_return(4)"| INIT["GTMenuRunAndDispatchSession: inflate data-gt.txd, 800 KiB car DB, 248 events"]
    INIT --> GTM["GTMenu (map, 100-car garage, 600-day used cars, tuning, Car Wash)"]
    GTM -->|"GTLoadingMenu 13-frame wipe"| ACT{"g_overlay_transition_state.action"}
    ACT -->|"4: Exit"| TITLE
    ACT -->|"2: Event Synthesizer"| GTB["GTBattleMenu (power/weight opponent pick)"] --> RACE["OVL0_RACE (advance Game Day unless G400/G1000/GMAX)"]
    ACT -->|"2: Race / License / Test"| RACE
    ACT -->|"3: Demo preview"| RACE
    RACE -.->|"Return via g_overlay_transition_state"| INIT
```

`GTMenuRunAndDispatchSession()` (`src/OVL1_TITLE/race/menu_car_parts.cpp`, linked into `OVL4_GTMENU` by
`config/gt2/OVL4_GTMENU.LNK`) initializes career mode:

1. Inflates localized GT Mode strings (`data-gt.txd`), builds the 256-entry first-character index
   `g_gtmenu_event_name_char_index` over all 248 sorted event names, initializes the regional car
   availability table (`g_gtmenu_car_availability_table`), and loads car color/variant strings into
   `g_gtmenu_text_table` (UTF-16 in Japan, 8-bit in Western builds).
2. Loads and regionally filters the active 10-day lineup of 39 used-car lists
   (`gtmenu_load_and_filter_car_lists(day / 10 % 60, g_gtmenu_car_data_buffer)`).
3. Loads the 800 KiB (`0xC8000` B) car-data table directory into `g_gtmenu_car_data_buffer` and the
   event directory into `g_gtmenu_shared_arena`, then populates `g_gtmenu_event_records[248]` via
   `GTMenuBuildEventTables()`.
4. Runs `GTMenu`, plays the 13-frame neutral transition wipe `GTLoadingMenu`, and dispatches on
   `g_overlay_transition_state.action`:
   - `4` (or default): return to `OVL1_TITLE`.
   - `3`: launch a demo/preview race in `OVL0_RACE`.
   - `2`: launch the selected event into `OVL0_RACE`, incrementing Game Day (`stats[16]++`) for
     races and license tests (`L*`), skipping day advance for Machine Tests (`G400`/`G1000`/`GMAX`),
     preloading all-gold license or race prize cars, and running `GTBattleMenu` ahead of Event
     Synthesizer races (`FREERACE*` / `FREECHAMP*`).

### Three `psxViewLoopDoubleBuffer` classes in `OVL4_GTMENU`

- **`GTMenu` (`gt_menu.cpp`, `gtmenu_panel_cursor.c`, `gtmenu_panel_renderer_and_anim.c`):** Carves
  `g_gtmenu_shared_arena[0x2C4C0]` into primitive, text, and panel buffers across 3 ordering-table
  layers (cursor/HUD, 3D car preview, panels). `m_sub_mode` selects spring-damped map cursor (0;
  `L1`/`L2`/`R1`/`R2` jump diagonally), garage list (1; `START` promotes car to slot 0), used-car
  list (2), or Car Wash turntable spin (3); actions route through `gtmenu_handle_panel_action()`
  and the 8-stage `GtMenuRecord` transaction machine.
- **`GTLoadingMenu` (`gt_menu.cpp`):** 13-frame gray wipe.
- **`GTBattleMenu` (`gt_battle_menu.cpp`, `gtmenu_stats_and_battle_loader.c`):** Event Synthesizer
  opponent builder. Scans up to 1,500 cars from `override_table_directory`, binary-insertion-sorts
  by `weight * 300000 / (power * power)` (or `35001` if `power == 0`), steps backward by 20, 50, or
  80 slots (`g_gtmenu_free_race_battle_params`), and picks 30–40 unmodified road opponents.

## The 100-car garage (`CarMenuEntry`)

`g_game_state` (`g_race_block_base`) reserves two identical 16,424-byte (`0x4028`) garage slots
(`src/BOOT/boot_game_state_defaults.c`, `src/OVL4_GTMENU/gtmenu_entries.c`): the persisted Home
Garage (`slots[0]` at `+0x3C74`) and the RAM-only Guest Garage (`slots[1]` at `+0x7C9C`). Each slot
holds `short count` (`0..100`), `CarMenuEntry entries[100]` (164 B each), `int credits` (clamped to
`[0, 99,999,999]` by `adjust_clamped_eight_digit_total()`), and `short selected` (`-1` none):

| `CarMenuEntry` offset | Size | Field | Layout & semantics |
| --- | ---: | --- | --- |
| `+0x00` | 4 B | `id` | 30-bit encoded 5-character base car ID |
| `+0x04` | 4 B | `variant` | Paint color / livery variant code |
| `+0x08` | 132 B | `settings` | Equipped parts, tuning sliders, wheel code (`+0x08`), maker ID (`+0x81`) |
| `+0x8C` | 4 B | `paint` | Visual body ID (overwritten by Racing Modification) |
| `+0x90` | 4 B | `price` | Cumulative invested credits (shown on Status screen; unused when selling) |
| `+0x94` | 2 B | `weight` | Bits `0..12` kg (`& 0x1FFF`); bits `13..15` drivetrain (`0` FR, `1` FF, `2` 4WD, `3` MR, `4` RR) |
| `+0x96` | 2 B | `torque` | Peak torque (`dyno[2]`) |
| `+0x98` | 2 B | `power` | Bits `0..13` internal metric PS (`& 0x3FFF`); bit `15` `[R]` Racing Modification flag |
| `+0x9A` | 7 B | `colors[7]` | 56-bit owned-parts bitmap (`bits[part >> 3] & (1 << (part % 8))`) |
| `+0xA2` | 2 B | `washDirt` | Q12 off-road dirt accumulator (`0` clean .. `3276` max) |

`gtmenu_init_car_entry()` constructs physics settings and dyno curves directly inside Scratchpad
(`0x1F800000` / `0x1F8001C0`) to keep menu stack frames small. Dealership purchases reject
`count == 100` (`GTMenu_CheckCarPurchase()`), whereas prize awards via `append_ranking_table()`
silently drop the car when full.

## Dealerships, economy, tuning, Wheel Shop, and Car Wash

- **600-day used-car cycle (`gtmenu_item_list.c`):** Indexes `(game_day / 10) % 60` across 39
  manufacturer used-car lists and compacts out vehicles failing
  `is_car_available_in_current_region()`.
- **Resale value (`GTMenu_SellGarageCar()`):** Always pays `GTMenu_GetCarPurchasePrice(car_id) / 4`
  (25% of Table-30 base price), ignoring used-car discounts, prize status, and purchased upgrades.
- **50 tuning parts / 23 groups (`GTMenuMapPartToSettingAndGrade()`, `GTMenu_CheckPartPurchase()`):**
  Weight Reduction enforces sequential stages `18 -> 19 -> 20 -> 34` (Racing Modification); NA
  (`group 13`) and Turbo (`group 15`) are mutually exclusive (`save_records_and_garage.c`). Racing
  Modification checks Table-5 livery slots `1..4` and sets bit 15 (`[R]`) of `entry->power`.
- **Wheel Shop and Car Wash (`gt_menu.cpp`, `gtmenu_garage_parts_and_shop.c`):** Wheel Shop charges
  a flat 2,000 Cr (200,000 Yen JP) across 9 brands (`g_gtmenu_wheel_prefixes`: BBS, Bridgestone,
  Dunlop, Enkei, Falken, OZ, Rays, Speedline, Yokohama), barring 8 BMW codes via
  `GTMenu_IsCarOutsideExclusionList()`. Car Wash costs 50 Cr (5,000 Yen JP), runs a 64-frame
  turntable spin, and resets `washDirt` (which accumulates only on off-road surfaces `2..5`,
  capping at 480,000 / `washDirt = 3276` and dimming gloss from 64 to 12 in GTMenu and 96 to 19 in
  race).

## Event eligibility, 6×10 licenses, and completion percentage

`g_gtmenu_event_records[248]` (`gtmenu_work.c`, with the 1,000-entry car whitelist
`g_gtmenu_event_eligible_car_ids`) enforces nine ordered checks in
`GTMenuCheckEventEntryEligibility()`:
1. Active garage car selected (`selected >= 0`).
2. Western League gates (`!GT2_LOCALE_JP`): `PFL*`/`EPL*` require all 16 National wins; `GTW*`
   requires all 6 `PFL`/`EPL` wins (absent in Japan).
3. Dirt Tires owned (`part 45`; swapped onto front/rear on rally entry and reverted on tarmac by
   `GTMenu_UpdatePart45Installation()`).
4. License grade (`6 - GTMenuGetHighestCompletedLicenseGroup()`).
5. Drivetrain (`FF`, `FR`, `MR`, `RR`, `4WD`).
6. Aspiration (NA-only or Turbo-only).
7. Modification (no RM, RM required, or Pure Stock via `GTMenu_MeetsStockSettingsRequirement()`,
   which checks 20 tuning slots while allowing upgraded tires).
8. Power cap (`(car->power & 0x3FFF) <= limit` in raw metric PS, producing the 508 PS -> 500 HP
   Western truncation trap).
9. Car-ID whitelist membership (nationality, maker, one-make, K-car, 80s, wagon).

License records occupy `g_race_block_base + 0x1418` (`6` groups `S/IA/IB/IC/A/B` × `10` tests ×
`164` B `RankTable`). Passing all 10 tests in group `g + 1` unlocks group `g`; all-gold unlocks
the preloaded group prize (`"LIS00"`..`"LJB00"`). `GTMenuGetCompletionPercentHundredths()` divides
completed 4-bit nibbles (`count * 10000`) by `248 - GT2_EVENT_COUNT_EXCLUSIONS` (`223` on early
NTSC Arcade for 98.20% max; `219` on late-December discs for 100.00%, or 100.91% on `europe/sim`
when switching UK Vauxhall and Continental Opel; see
[regional-and-disc-revisions.md](../findings/regional-and-disc-revisions.md)).

Proof: `src/OVL1_TITLE/menu/base_menu.cpp`, `src/OVL1_TITLE/race/title_race_setup_dispatch.c`, `src/OVL1_TITLE/menu/title_menu_controller.c`, `src/OVL1_TITLE/race/menu_car_parts.cpp`, `src/OVL4_GTMENU/gt_menu.cpp`, `src/OVL4_GTMENU/gt_battle_menu.cpp`, `src/OVL4_GTMENU/gtmenu_events_music_and_eligibility.c`, `src/OVL4_GTMENU/gtmenu_garage_parts_and_shop.c`, `src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`, `src/OVL4_GTMENU/gtmenu_entries.c`, `src/OVL4_GTMENU/gtmenu_item_list.c`.
