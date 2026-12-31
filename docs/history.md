# Build history and regional differences

Gran Turismo 2's six retail discs span one month of mastering and bugfixing between November 28 and
December 29, 1999, recorded in the Unix timestamps inside each disc's `GT2.OVL` gzip headers. Every
targeted disc is the latest bugfixed retail pressing for its disc and region. Because every Arcade
disc still packs `OVL4_GTMENU` inside `GT2.OVL` and every Simulation / GT Mode disc still packs
`OVL2_ARCADE`, the six discs preserve every code revision Polyphony Digital shipped across
December 1999.

For worked mathematical traces and proof citations of the revision bugs below, see the dedicated
[regional and disc revision deltas](findings/regional-and-disc-revisions.md) dossier.

## Chronological build lineage

| Order | Build | Retail release and revision | Serial | `GT2.OVL` build (UTC) | `GT2_SPU_DMA_FLUSH_BLOCK` | `GT2_BOUNDED_RANKING_SLOTS` | `GT2_EVENT_COUNT_EXCLUSIONS` | `GT2_VIDEO_PAL` |
| ---: | --- | --- | --- | --- | :---: | :---: | :---: | :---: |
| 1 | `japan/arcade` | Japan, Asia Disc 1 Arcade (initial pressing) | `SCPS-10116` | `1999-11-28 18:59:29Z` | 0 | 0 | 25 | 0 |
| 2 | `usa/arcade` | USA Arcade Mode (Rev 1 / v1.1) | `SCUS-94455` | `1999-12-11 15:20:44Z` | 1 | 0 | 25 | 0 |
| 3 | `japan/sim` | Japan Disc 2 Gran Turismo (Rev 1 / v1.1) | `SCPS-10117` | `1999-12-22 09:33:51Z` | 1 | 1 | 29 | 0 |
| 4 | `europe/arcade` | Europe Disc 1 Arcade Mode (single PAL pressing) | `SCES-02380` | `1999-12-28 08:26:34Z` | 1 | 1 | 29 | 1 |
| 5 | `europe/sim` | Europe Disc 2 Gran Turismo Mode (single PAL pressing) | `SCES-12380` | `1999-12-28 08:26:47Z` | 1 | 1 | 29 | 1 |
| 6 | `usa/sim` | USA Simulation Mode (Rev 2 / v1.2) | `SCUS-94488` | `1999-12-29 06:32:30Z` | 1 | 1 | 29 | 0 |

## Build-feature capability architecture (`include/gt2_config.h`)

`include/gt2_config.h` translates raw build axes (`VERSION_JP` / `VERSION_US` / `VERSION_EU`,
`REGION_PAL`, `DISC_ARCADE` / `DISC_SIM`) into orthogonal 0/1 capability macros consumed across all
eight programs, backed by numeric manifest headers (`include/gt2_timing.h`, `include/gt2_units.h`,
`include/gt2_race_config.h`, `include/gt2_hud_layout.h`, `include/gt2_text_layout.h`,
`include/gt2_volume_ids.h`, `include/gt2_boot_config.h`):

| Revision wave / axis | Selected builds | Key capability macros & constants |
| --- | --- | --- |
| Locale & video axes | JP / US / EU; NTSC / PAL | `GT2_LOCALE_JP`, `GT2_LOCALE_US`, `GT2_LOCALE_EU`, `GT2_LOCALE_WEST`, `GT2_VIDEO_PAL`, `GT2_VIDEO_NTSC`, `GT2_DISC_ARCADE`, `GT2_DISC_GT_MODE` |
| Initial `SCPS-10116` (`1999-11-28`) | `japan/arcade` only | `GT2_HAS_COMPACT_MENU_TEXT = 1`, `GT2_HAS_EMBEDDED_RACE_LABELS = 1`, `GT2_HAS_RACE_TIME_SCALE = 1`, `GT2_LOCK_RECORD_OPTIONS = 1`, `GT2_QUIRK_CAR_BUFFERS_IN_BSS = 1`, `GT2_BOOST_TORQUE_FACTOR = 2352`, `GT2_BOOST_GAIN_BIAS = 4096`, `GT2_BOOST_SQUARE_SHIFT = 16`, `GT2_RALLY_HEADER_WORDS = 145`, `GT2_RACING_PRIM_BYTES = 0x64000` |
| Post-`SCPS-10116` fixes (`1999-12-11+`) | All 5 later discs | `GT2_PAD_TRACKS_CONNECTION = 1`, `GT2_SPU_DMA_FLUSH_BLOCK = 1`, `GT2_RECORD_BEFORE_START_RESET = 1`, `GT2_ABORT_SCAN_ON_CARD_SWAP = 1`, `GT2_GARAGE_ONLY_TIRE_UPDATE = 1`, `GT2_EXPAND_GEAR_SLIDER_LIMITS = 1`, `GT2_HAS_LANGUAGE_SPRITES = 1`, `GT2_BOOST_TORQUE_FACTOR = 7133`, `GT2_BOOST_GAIN_BIAS = 3072`, `GT2_BOOST_SQUARE_SHIFT = 17` |
| `SCUS-94455` Rev 1 quirks (`1999-12-11`) | `usa/arcade` only | `GT2_HAS_WIDE_MENU_TEXT = 1` (816 B arcade records), `GT2_QUIRK_TITLE_CURSOR_BINDING = 1`, `GT2_QUIRK_TIMER_DRAW_IN_PAGE = 1`, `GT2_MAP_LANGUAGE_SELECTION = 0` |
| Late-December patches (`1999-12-22..29`) | `japan/sim`, `europe/*`, `usa/sim` | `GT2_BOUNDED_RANKING_SLOTS = 1`, `GT2_MUTE_GHOST_CAR = 1`, `GT2_HAS_EU_ARCADE_ASSETS = 1`, `GT2_CLAMP_LOGO_HEIGHT = 1`, `GT2_SMALL_SAVE_STATUS_FONT = 1`, `GT2_EVENT_COUNT_EXCLUSIONS = 29` (vs `25`) |
| `SCPS-10117` Rev 1 (`1999-12-22`) | `japan/sim` only | `GT2_FILTER_LOGO_SUFFIX_NO = 1`, `GT2_CHECK_EMPTY_BEST_LAP = 1` |
| `SCES-02380` PAL Arcade (`1999-12-28`) | `europe/arcade` only | `GT2_MOVIE_RING_SLOTS = 26`, `GT2_MOVIE_RING_FRAME_BYTES = 22176` (vs `32 × 18,144` on all other discs) |

## Verified revision fixes across the six discs

### Between `japan/arcade` (`1999-11-28`) and `usa/arcade` Rev 1 (`1999-12-11`)

- **Turbo boost Q12 reciprocal (`src/OVL0_RACE/physics/car_transmission_and_engine.c`):** `SCPS-10116`
  scaled boost torque below 2352 by `(torque * 2352) >> 12` instead of the Q12 reciprocal
  `(torque * 7133) >> 12` (`4096^2 / 2352`), producing a 3.03× discontinuity at `torque == 2352`.
  All five later discs replace 2352 with 7133, lower boost onset from 4096 to 3072, and shift right
  by 17 instead of 16.
- **Point-to-point finish-time overwrite (`src/OVL0_RACE/session/race_clock_and_sector_timing.c`):** On
  point-to-point courses (`flags & 0x20`), `SCPS-10116` overwrote `car->lap_start_time = time`
  before calling `race_process_car_finish_time()`, zeroing the recorded finish time; all five later
  discs swap the order (`GT2_RECORD_BEFORE_START_RESET`).
- **Controller disconnect auto-pause and 2P `START` pause (`src/RESIDENT/pad/pad_port.c`,
  `src/OVL0_RACE/session/race_menu_loop.cpp`):** Adds the `connected` byte at offset 3 of `PadMappingSource`
  under `GT2_PAD_TRACKS_CONNECTION`.
- **Out-of-bounds dirt-tire write (`src/OVL1_TITLE/race/menu_car_parts.cpp`):** Moves
  `GTMenu_UpdatePart45Installation()` inside `if (!mode)` (`GT2_GARAGE_ONLY_TIRE_UPDATE`) so
  non-garage entries with index `-1` cannot write out of bounds.
- **Memory card mid-scan swap guard (`src/RESIDENT/card/card_vsync.c`):** Aborts header/directory
  scan states 3..5 cleanly on `EvSpNEW` under `GT2_ABORT_SCAN_ON_CARD_SWAP` instead of retrying
  `_card_clear` on a swapped card.
- **SPU DMA 64-byte flush block (`src/RESIDENT/audio/spu_dma_transfer.c`):** Adds one extra
  64-byte block (`((size + 1) << 16) | 16`) under `GT2_SPU_DMA_FLUSH_BLOCK`.
- **Kids Prize string migration (`src/OVL0_RACE/hud/race_hud_countdown_results_and_gauges.c`, `src/OVL0_RACE/menus/race_pause_menu.c`):**
  Moves `"GET KIDS PRIZE!"` out of `OVL0_RACE` `.data` into localized `data-race.txd`.
- **Language selector replacement (`src/OVL1_TITLE/menu/title_menu_controller.c`):** Replaces
  `SCPS-10116`'s `"TEST LANGUAGE SEL"` prototype menu (which listed `"ITALIC"`) with localized
  language resources (`GT2_HAS_LANGUAGE_SPRITES`).
- **Gear-ratio slider widening (`src/RESIDENT/car/resident_car_settings.c`):** Keeps auto-setup gear
  ratios inside manual slider bounds (`GT2_EXPAND_GEAR_SLIDER_LIMITS`).
- **Removal of global `g_race_scale_q12` (`src/OVL0_RACE/physics/race_car_performance.c`):** Present only
  on `SCPS-10116` under `GT2_HAS_RACE_TIME_SCALE`.

### Between `usa/arcade` Rev 1 (`1999-12-11`) and late-December GT / PAL builds (`1999-12-22..29`)

- **98.20% to 100.00% completion denominator (`src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`):**
  Changes `GTMenuGetCompletionPercentHundredths()` from `count * 10000 / (248 - 25)` (denominator
  223) to `count * 10000 / (248 - 29)` (denominator 219); see
  [regional-and-disc-revisions.md](findings/regional-and-disc-revisions.md) for the complete
  248-slot event audit and Europe's 100.91% Vauxhall/Opel dual-language interaction.
- **Garage corruption fix and save-repair guard (`src/RESIDENT/save/save_records_and_garage.c`,
  `src/OVL0_RACE/results/race_results_pages.c`):** Caps Machine Test ranking `list->count` at 8, routes
  name writes through bounds-checked `set_name_slot_text()`, and adds
  `if ((unsigned char)list->count > 8) list->count = 0;` on entry to repair saves already
  corrupted by NTSC Arcade (`GT2_BOUNDED_RANKING_SLOTS`).
- **Boot logo VRAM row-511 clamp (`src/BOOT/boot_logo_sequence.cpp`):** Clamps lower-half upload
  height to `255` (`GT2_CLAMP_LOGO_HEIGHT`) so boot logos never overwrite row-511 CLUTs.
- **Ghost-car audio muting (`src/OVL0_RACE/session/race_progress.c`):** Silences ghost engine and tire
  feedback under `GT2_MUTE_GHOST_CAR`.
- **Spanish Kids Prize encoding fix:** Removes the stray `\xa3` byte before
  `HA GANADO EL PREMIO INFANTIL!` in `data-race.txd`.

## NTSC 60 Hz versus PAL 50 Hz frame timing (`include/gt2_timing.h`)

To keep wall-clock pacing consistent between 60 Hz NTSC (`GT2_REFRESH_HZ = 60`, 30 Hz physics) and
50 Hz PAL (`GT2_REFRESH_HZ = 50`, 25 Hz physics), `include/gt2_timing.h` defines separate integer
frame budgets across HUD banners, result roll-ups, menu blinks, and playback watchdogs:

| Timing macro / cadence | NTSC (60 Hz) | PAL (50 Hz) | Nominal duration |
| --- | ---: | ---: | --- |
| Physics base tick (`frame_interval = 2`) | 30 Hz (`dt = 2184` Q16 s) | 25 Hz (`dt = 2621` Q16 s) | 33.33 ms / 40.00 ms |
| Elapsed clock step (`GT2_LAP_TIME_SCALE_NUM`) | +100 (1/3 ms ticks) | +120 (1/3 ms ticks) | 33.33 ms / 40.00 ms |
| `GT2_TENTH_SECOND_FRAMES` | 6 | 5 | 0.10 s |
| `GT2_FADE_FRAMES` (course preview debounce) | 12 | 10 | 0.20 s |
| `GT2_FADE_OUT_FRAMES` (`BaseMenu` transition) | 16 | 13 | 0.267 s / 0.260 s |
| `GT2_HALF_SECOND_FRAMES` | 30 | 25 | 0.50 s |
| `GT2_TWO_SECOND_FRAMES` (split/lap popup) | 120 | 100 | 2.00 s |
| `GT2_FINISH_DELAY_FRAMES` | 150 | 125 | 2.50 s |
| `GT2_RESULT_END` (post-race full sequence) | 568 | 467 | 9.47 s / 9.34 s |
| `GT2_MOVIE_TIMEOUT_FRAMES` (stall recovery / title attract) | 900 | 750 | 15.0 s |
| `GT2_SPEED_TIME_LIMIT` (license stop-zone threshold) | `1138` (~1.0 km/h) | `1707` (~1.5 km/h) | 50% wider stop speed in PAL |
| `GT2_CLOCK_SCALE` / `GT2_CLOCK_TOLERANCE` | `0xa17b` / `2152` | `0xa2f7` / `2167` | Frame clock sync calibration |

## Regional differences (Japan vs North America vs Europe)

| Subsystem | Japan (`SCPS-10116` / `10117`) | North America (`SCUS-94455` / `94488`) | Europe (`SCES-02380` / `12380`) |
| --- | --- | --- | --- |
| Video and display bounds (`include/gt2_hud_layout.h`) | NTSC 60 Hz, 240p/480i (`GT2_CAMERA_HALF_HEIGHT = 132`) | NTSC 60 Hz, 240p/480i (`GT2_CAMERA_HALF_HEIGHT = 132`) | PAL 50 Hz, 256p/512i (`GT2_CAMERA_HALF_HEIGHT = 121`, +21 scanline shift) |
| Units and currency (`include/gt2_units.h`) | PS, kg, kgf·m, km/h, Yen (appends `"00"`) | HP (`ps*1000/1014`), lbs (`kg*22046/10000`), lb-ft (`kgfm*72329/10000`), mph, Credits | HP (`ps*1000/1014`), kg, kgf·m, km/h, Credits |
| Languages and car filtering | Japanese (locale 0) | US English (locale 1) | 5-language boot picker (UK En, Fr, De, It, Es: locales 2..6); UK En swaps Vauxhall for Continental Opel via bit 3 vs bit 2 |
| GT League progression gates | Unlocks `PFL`/`EPL`/`GTW` directly via licenses | Locks `PFL`/`EPL` behind all 16 National wins and `GTW` behind all 6 `PFL`/`EPL` wins | Same 16-National / 6-Pacific gate as USA |
| Tire longitudinal slip deadzone (`GT2_SLIP_THRESHOLD`) | `568` Q12 m/s (~0.50 km/h) | `70` Q12 m/s (~0.06 km/h, 8.1× tighter) | `70` Q12 m/s (~0.06 km/h) |
| AI spin and wall recovery | 40 m reverse lookahead, static ~60° threshold | 10 m lookahead, dynamic speed-interpolated threshold | Same as USA plus `car->state == 4` forward-recovery guard |
| Wheel road-height filter (`src/OVL0_RACE/session/race_progress.c`) | 2-tap FIR `(h + w->last_height) >> 5` | 2-tap FIR `(h + w->last_height) >> 5` | Recursive IIR `((h >> 4) + w->height) >> 1` |
| CD-XA BGM speed and soundtrack (`bgm_table.c`, `gt2_timing.h`) | 2× speed (`GT2_CD_TRACK_MODE = 0xc0`), Japanese tracks (`M01J`–`M08J`) | 1× speed (`0x40`), US licensed rock/electronic tracks | 1× speed (`0x40`), UK/EU licensed tracks |
| Ending movies in Arcade Goodies | 2 endings (Track 25 Arcade + Track 26 GT World) | 2 endings (Track 25 + Track 26) | 1 ending only (Track 25 unlocked by GT World; Track 26 omitted) |
| MDEC ring buffer (`OVL5_MOVIE`) | 32 × 18,144 B (580,608 B) | 32 × 18,144 B (580,608 B) | 26 × 22,176 B (576,576 B) on `europe/arcade`; 32 × 18,144 B on `europe/sim` |
| Trackside billboard blacklist (`race_texture_load.c`) | Candidate IDs `0, 30, 33, 76` | Candidate ID `19` | Candidate ID `20` |
| Memory card save prefix (`gt2_text_layout.h`) | `BISCPS-10116GAME` / `REPLAY` (GT1: `BISCPS-10045GT`) | `BASCUS-94455GAME` / `REPLAY` (GT1: `BASCUS-94194GT`) | `BESCES-02380GAME` / `REPLAY` (GT1: `BESCES-00984GT`) |

## Arcade Disc 1 versus Simulation Disc 2 split

Each region pairs an Arcade Mode disc (`GT2_DISC_ARCADE`) with a Gran Turismo / Simulation Mode
disc (`GT2_DISC_GT_MODE`). `include/gt2_race_config.h` captures the runtime disc-role switches:

| Behavior | Arcade Disc 1 (`GT2_DISC_ARCADE = 1`) | Simulation / GT Disc 2 (`GT2_DISC_GT_MODE = 1`) |
| --- | --- | --- |
| Initial post-`BOOT` overlay (`GT2_RACE_DEFAULT_RETURN`) | Slot 5 (`OVL5_MOVIE`, Opening FMV) | Slot 1 (`OVL1_TITLE`, Title Menu directly) |
| Title "Start Game" target (`GT2_TITLE_START_OVERLAY`) | Slot 2 (`OVL2_ARCADE`) | Slot 4 (`OVL4_GTMENU`) |
| Title start mode / flag | `GT2_TITLE_START_MODE = 1`, `FLAG = 1` | `GT2_TITLE_START_MODE = 4`, `FLAG = 3` |
| Title attract cycle | Plays `OVL5_MOVIE` every 4th idle cycle + demo replays | Demo replays only (no opening FMV on Disc 2) |
| Memory Card `*GAME` and `*REPLAY` filenames | Region's Arcade serial (`*GAME` / `*REPLAY`) | Identical Arcade serial (shared seamlessly across both discs) |

### Europe Disc 1 vs Disc 2: built 13 seconds apart

Europe's `SCES_023.80` (`1999-12-28 08:26:34Z`) and `SCES_123.80` (`08:26:47Z`) were built 13
seconds apart from the same source tree: `OVL3_CARPREP.bin` is byte-identical across both discs,
`OVL0_RACE`, `OVL2_ARCADE`, and `OVL4_GTMENU` have identical byte sizes and differ only in
disc-role constants and address bindings, and `OVL5_MOVIE` differs only in `GT2_MOVIE_RING_SLOTS`
and `GT2_MOVIE_RING_FRAME_BYTES` (`26 × 22,176` B on `europe/arcade` vs `32 × 18,144` B on
`europe/sim`).
