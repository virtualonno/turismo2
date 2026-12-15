# Arcade Mode and Car Preparation Bridge (`OVL2_ARCADE` & `OVL3_CARPREP`)

Arcade Mode splits its frontend and pre-race car hydration across two overlays: `OVL2_ARCADE` runs the 1P, 2P Battle, Time Trial, Record Board, and Goodies UI, then hands off a compact snapshot to the `11.2 KiB` trampoline `OVL3_CARPREP` so the 800 KiB car-parts directory never has to coexist with Arcade menu graphics.

## `ArcadeMenu`, `ArcadeRacingMenu` and Mode Dispatch (`OVL2_ARCADE`)

`arcade_run_menu_and_dispatch()` (`src/OVL2_ARCADE/arcade_dispatch.c`) inflates `data-arcade.txd`, runs **`ArcadeMenu`** (`src/OVL2_ARCADE/arcade_menu.cpp` — a 16-deep page stack over 15 page descriptors in `arcade_course_selection_menu.c`, using 6 ordering-table layers including dual 3D spinning car preview layers `4` and `5`), and upon race confirmation (`exit_action == 1`):

1. Calls `arcade_build_race_setup()` to assemble the race mode, course, player entries, and AI slots.
2. Runs **`ArcadeRacingMenu`** (`src/OVL2_ARCADE/arcade_racing_menu.cpp`), a 17-frame pre-race grid and course splash.
3. Copies `g_arcade_race_menu_snapshot` to `(&g_race_block_base + 0xC6C0) & ~3` and calls `overlay_return(3)` to load `OVL3_CARPREP`.

### Car Classes, Unlocks and Garage Classification

- **Preset classes (`arcade_entries_and_courses_us_arcade.c`, `arcade_entry_modes.c`):**
  - `Class S` (`10` cars, individually unlocked by clearing specific road courses on Normal or Difficult; tab stays hidden until at least one is unlocked).
  - `Class A` (`8`), `Class B` (`9`), `Class C` (`9`), and `Rally` (`24`: `13` initially open plus `11` unlocked via Normal/Difficult road clears).
  - `Home Garage` (`slots[0]`) and `Guest Garage` (`slots[1]`).
- **Dynamic garage car classing (`arcade_build_car_summary()` in `src/OVL2_ARCADE/arcade_car_info.c`):** evaluates `score = (weight * 300000) / (power * power)` (`< 3600` Class S, `< 5900` Class A, `<= 10980` Class B, `> 10980` Class C) and caches Dirt Tire ownership (`part 45`) to filter Rally-eligible garage cars.
- **1P & 2P selection (`arcade_car_selection_menus.c`, `arcade_channels.c`):** preset cars select color, `AT`/`MT`, and handling mode (`Racing` = `chan0` / `Drift` = `chan1`); garage cars select `AT`/`MT` only and show `"unknown"` rating bars. 2P Battle runs two independent 6-byte player state machines (states `0..9`) driving dual 3D car loaders and a 2-slot VRAM manufacturer logo cache (`arcade_pair_state.c`, texture pages `22`/`23`) until both players lock in, after which Player 1 selects the course.
- **Course unlocks:** forward road and rally courses gate on passing all 10 tests of the required GT Mode license group (`B`..`S`); reverse variants additionally require clearing the forward course on **Difficult** (`g_arcade_course_rank_flags[idx] & 4`). `arcade_is_fourth_level_available()` unconditionally returns `0`, leaving a fourth difficulty tier (`A3S`–`A3C`) unreachable in retail.

## Course Preview Movie Streaming and CD Arbitration

`OVL2_ARCADE` links `OVL5_MOVIE`'s `MoviePlayer`, `movie_ring`, and `movie_loop` directly against the `128 KiB` `g_arcade_movie_work` buffer (`src/OVL2_ARCADE/arcade_work.c`, `arcade_movie_close.c`, `arcade_record_flags.c`):

- Highlighting a course starts a `GT2_FADE_FRAMES` debounce (`12` NTSC / `10` PAL frames). When it expires, `arcade_update_flags()` waits for the shared CD mutex (`ctx[550] == 0`) so car-preview and course-map loads finish cleanly, claims the mutex, and maps the 29 courses onto 24 preview movie tracks (`arcade_movie_tracks[29]`).
- `arcade_step_movie_frame()` alternates VLC and MDEC decode into VRAM `(640, 256)` (`tpage = 282`), rendered as a `112×96` sprite on the course-select screen.
- `arcade_timer_presets.c` throttles per-frame zlib inflate chunk budgets for `arcade_car_loader_callback()` (`0x17D0`/`0x2328` B in 1P vs. `3000`/`0x1388` B in 2P when streaming two cars simultaneously).
- Confirming a course halts menu BGM, requests `MoviePlayer` teardown (releasing `ctx[550]`), cancels pending map loads, and waits in `ArcadeMenu::on_end()` until `arcade_poll_menu_loader_completion()` finishes before leaving the overlay.

## Record Boards, Goodies and Guest Garage Loading

- **Fastest Lap board (`src/OVL2_ARCADE/arcade_record_view.c`):** renders four sector splits (`get_lap_record_split_time()`), total lap time, car, and driver name from `g_race_block_base + 536 + course_idx * 36`.
- **Bonus Items / Goodies (`arcade_record_and_text_menus.c`):** reads `g_arcade_course_rank_flags[0..20]` (`bit 0` Easy, `bit 1` Normal -> Class S / Rally unlocks, `bit 2` Difficult -> reverse track). Clearing all 21 road courses on Normal or Difficult unlocks the Arcade Ending Movie (`choice[0]`, omitted on PAL discs where `g_arcade_record_options_list` has 1 item); `g_race_block_base + 0x215` (winning `GTW*`) unlocks the GT Mode Ending Movie (`choice[1]`).
- **Load Guest Garage (`arcade_record_menu.c`, `arcade_record_handlers.c`):** 9-state Memory Card reader that loads another `*GAME` save, checks its CRC-32, and copies its `16,424`-byte garage into `slots[1]` (`g_race_block_base + 31900`) without altering Player 1's active career save.

## `OVL3_CARPREP` Bridge (`src/OVL3_CARPREP/`)

Because `OVL2_ARCADE`'s menu assets cannot coexist in RAM with the 800 KiB car-parts table directory, `OVL3_CARPREP` (`src/OVL3_CARPREP/carprep_setup.c`, `carprep_init.c` — identical byte-for-byte between European Arcade and European Sim discs) acts as a dedicated pre-race hydration trampoline:

1. Reads `CarPrepState` (`g_arcade_race_menu_snapshot`) from `(&g_game_state + 0xC6C0) & ~3`.
2. When any human player selected a Home or Guest Garage car (`state->active`), loads `load_car_data_table_directory(s_carprep_work_buffer, 0xC8000)`, calls `carprep_populate_garage_entries()` to auto-equip Dirt Tires (grade `7`) on rally courses or revert grade `7` to `0` on tarmac (`carprep_update_garage_parts()`), builds the 448-byte physics settings block at `g_game_state + 0x14FDA + i * 448`, and sets bit `0x40` of `rec[122]` to tag garage-car provenance for replays. For Time Trial (`mode == 6`), it also writes the `6,120`-byte `CarSource` tuning cache (`0x17E8` B, reset by `carprep_init.c`) back into `+0xC6C0`.
3. **HSV opponent color bias and grid diversity (`carprep_pick_model_and_color()`):** converts RGB555 paint swatches to HSV (`carprep_rgb555_to_hsv()`) and re-rolls up to twice whenever saturation `hsv[1] <= 5` (steering AI grids away from monochrome grey, black, and white paints), while retrying duplicate opponents with probability `29/32` (`(r & 31) < 29`, up to 64 attempts — intentionally permitting occasional duplicate cars ~`9.4%` of the time).
4. Transfers straight to `OVL0_RACE` via `overlay_switch_to_entry(0, race_session_overlay_entry, 0)`.
