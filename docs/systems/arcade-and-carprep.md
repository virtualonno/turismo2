# Arcade Mode and car preparation bridge

Arcade Mode splits its frontend and pre-race vehicle hydration across two overlays: `OVL2_ARCADE`
runs the 1-Player Road/Rally, 2-Player Battle, Time Trial, Record Board, Goodies, and Guest Garage
menus, then hands a compact snapshot to the 11.2 KiB trampoline `OVL3_CARPREP` so the 800 KiB
car-parts database (`0xC8000` B) never has to coexist in 2 MiB RAM with Arcade UI graphics and
preview FMV buffers.

## `ArcadeMenu`, `ArcadeRacingMenu`, and mode dispatch

`arcade_run_menu_and_dispatch()` (`src/OVL2_ARCADE/menu/arcade_dispatch.c`) inflates `data-arcade.txd`,
launches `ArcadeMenu` (`src/OVL2_ARCADE/menu/arcade_menu.cpp`, a 16-deep page stack over 15 page
descriptors in `arcade_course_selection_menu.c`, driving 6 ordering-table layers including dual 3D
spinning car preview layers 4 and 5), and upon race confirmation (`exit_action == 1`):

```mermaid
flowchart LR
    MENU["ArcadeMenu (OVL2_ARCADE): 1P / 2P / Time Trial, 6 OT layers, dual 3D car preview & 112x96 course FMV"] --> SETUP["arcade_build_race_setup(): mode, course, player & AI slots"]
    SETUP --> SPLASH["ArcadeRacingMenu: 17-frame pre-race grid & course splash"]
    SPLASH --> SNAP["Copy g_arcade_race_menu_snapshot -> (&g_race_block_base + 0xC6C0) & ~3 -> overlay_return(3)"]
    SNAP --> PREP["OVL3_CARPREP (carprep_setup.c): load 800 KiB car-data table, auto-equip Dirt Tires, build 448 B physics blocks, HSV AI colors"]
    PREP --> RACE["overlay_switch_to_entry(0, race_session_overlay_entry, 0) -> OVL0_RACE"]
```

### Car classes, dynamic garage classification, and 2P Battle

- **Preset car rosters (`arcade_entries_and_courses_us_arcade.c`, `arcade_entry_modes.c`):**
  Divided into Class S (10 cars, individually unlocked by winning specific road courses on Normal
  or Difficult; the Class S tab stays hidden until at least one car is unlocked), Class A (8),
  Class B (9), Class C (9), and Rally (24: 13 open at start plus 11 unlocked via Normal/Difficult
  road clears), alongside Home Garage (`slots[0]`) and Guest Garage (`slots[1]`).
- **Dynamic garage classing (`arcade_build_car_summary()`, `src/OVL2_ARCADE/car/arcade_car_info.c`):**
  Computes `score = (weight * 300000) / (power * power)` (`< 3600` Class S, `< 5900` Class A,
  `<= 10980` Class B, `> 10980` Class C) and caches Dirt Tire ownership (`part 45`) to filter
  Rally-eligible garage cars.
- **1P vs 2P selection (`arcade_car_selection_menus.c`, `arcade_channels.c`, `arcade_pair_state.c`):**
  Preset cars select paint color, `AT`/`MT`, and handling mode (`Racing` = `chan0`, `Drift` =
  `chan1`); garage cars select `AT`/`MT` only and display `"unknown"` stat bars. 2P Battle runs two
  independent 6-byte player state machines (states `0..9`) controlling dual 3D car loaders and a
  2-slot VRAM manufacturer logo cache (texture pages 22 and 23) until both players lock in, after
  which Player 1 chooses the course.
- **Course gates and cut difficulty:** Forward road and rally tracks require passing all 10 tests
  of the required GT Mode license group (`B`..`S`); reverse variants require clearing the forward
  course on Difficult (`g_arcade_course_rank_flags[idx] & 4`, also awarded after 5 Normal wins by
  `update_progress_flags_and_count()`). `arcade_is_fourth_level_available()` unconditionally
  returns `0`, leaving a fourth difficulty tier (`A3S`–`A3C`) stranded.

## Course preview movie streaming and CD mutex arbitration

`OVL2_ARCADE` links `OVL5_MOVIE`'s `movie_player.c`, `movie_ring.c`, and `movie_loop.c` directly
against the 128 KiB `g_arcade_movie_work` buffer (`src/OVL2_ARCADE/core/arcade_work.c`,
`arcade_movie_close.c`, `arcade_record_flags.c`):

- Highlighting a course arms a `GT2_FADE_FRAMES` debounce (12 NTSC / 10 PAL frames). When it
  expires, `arcade_update_flags()` waits for the shared CD mutex (`ctx[550] == 0`) so pending car
  or map loads finish, acquires the mutex, and maps 29 courses onto 24 preview movie tracks
  (`arcade_movie_tracks[29]`).
- `arcade_step_movie_frame()` alternates CPU VLC and hardware MDEC decoding into VRAM `(640, 256)`
  (`tpage = 282`), displayed as a 112×96 sprite on the track selector.
- `arcade_timer_presets.c` throttles coroutine zlib inflate budgets for
  `arcade_car_loader_callback()` (`0x17D0`/`0x2328` B per frame in 1P vs `3000`/`0x1388` B in 2P
  when streaming two 3D cars simultaneously). Confirming a course stops BGM, tears down the preview
  movie (releasing `ctx[550]`), cancels pending map loads, and spins in `ArcadeMenu::on_end()` until
  `arcade_poll_menu_loader_completion()` finishes before switching overlays.

## Record boards, Goodies, and Guest Garage

- **Fastest Lap board (`arcade_record_view.c`):** Renders four sector splits
  (`get_lap_record_split_time()`), total lap time, car, and driver name from
  `g_race_block_base + 536 + course_idx * 36`.
- **Bonus Items / Goodies (`arcade_record_and_text_menus.c`):** Reads
  `g_arcade_course_rank_flags[0..20]` (bit `0` Easy, bit `1` Normal, bit `2` Difficult). Clearing
  all 21 road courses on Normal or Difficult unlocks the Arcade Ending Movie (`choice[0]`, omitted
  on PAL where `g_arcade_record_options_list` shrinks to 1 entry); winning `GTW*`
  (`g_race_block_base + 0x215`) unlocks the GT Mode Ending Movie (`choice[1]`).
- **Load Guest Garage (`arcade_record_menu.c`, `arcade_record_handlers.c`):** A 9-state Memory Card
  reader that validates another `*GAME` save's CRC-32 and copies its 16,424-byte garage into RAM
  slot `slots[1]` (`g_race_block_base + 31900`) without modifying Player 1's active save.

## `OVL3_CARPREP` hydration bridge

`OVL3_CARPREP` (`src/OVL3_CARPREP/carprep_setup.c`, `carprep_init.c`) is identical byte-for-byte
between European Disc 1 and Disc 2 (`OVL3_CARPREP_EU`):

1. Unpacks `CarPrepState` (`g_arcade_race_menu_snapshot`) from `(&g_game_state + 0xC6C0) & ~3`.
2. Whenever a human player chose a Home or Guest Garage car (`state->active`), loads the 800 KiB
   car-parts table directory (`load_car_data_table_directory(s_carprep_work_buffer, 0xC8000)`),
   runs `carprep_populate_garage_entries()` to auto-equip Dirt Tires (grade 7) on rally tracks or
   revert grade 7 to 0 on tarmac (`carprep_update_garage_parts()`), generates the 448-byte physics
   settings block at `g_game_state + 0x14FDA + i * 448`, and sets bit `0x40` of `rec[122]` to mark
   garage-car provenance for replays. In Time Trial (`mode == 6`), it writes the 6,120-byte
   `CarSource` tuning cache (`0x17E8` B, reset by `carprep_init.c`) back into `+0xC6C0`.
3. Builds AI opponents and vibrant grid colors (`carprep_pick_model_and_color()`): converts RGB555
   paint swatches via `carprep_rgb555_to_hsv()`, re-rolling up to twice whenever saturation
   `hsv[1] <= 5` (steering AI away from monochrome gray/white/black paints) and retrying duplicate
   AI cars with probability `29/32` (`(r & 31) < 29`, up to 64 attempts, leaving a ~9.4% duplicate
   rate).
4. Jumps into `OVL0_RACE` via `overlay_switch_to_entry(0, race_session_overlay_entry, 0)`.

Proof: `src/OVL2_ARCADE/menu/arcade_dispatch.c`, `src/OVL2_ARCADE/menu/arcade_menu.cpp`, `src/OVL2_ARCADE/menu/arcade_racing_menu.cpp`, `src/OVL2_ARCADE/car/arcade_car_info.c`, `src/OVL2_ARCADE/menu/arcade_car_selection_menus.c`, `src/OVL2_ARCADE/records/arcade_pair_state.c`, `src/OVL2_ARCADE/records/arcade_record_and_text_menus.c`, `src/OVL2_ARCADE/records/arcade_record_flags.c`, `src/OVL2_ARCADE/records/arcade_record_view.c`, `src/OVL2_ARCADE/records/arcade_record_handlers.c`, `src/OVL3_CARPREP/carprep_setup.c`, `src/OVL3_CARPREP/carprep_init.c`.
