# Build history and regional differences

Gran Turismo 2's six retail discs span one month of mastering and bugfixing between November 28 and December 29, 1999, recorded in the Unix timestamps inside each disc's `GT2.OVL` gzip headers. Every targeted disc is the latest bugfixed retail pressing for its disc and region.

## Chronological build lineage

| Order | Build | Retail release and revision | Serial | `GT2.OVL` build (UTC) | `GT2_SPU_DMA_FLUSH_BLOCK` | `GT2_BOUNDED_RANKING_SLOTS` | `GT2_EVENT_COUNT_EXCLUSIONS` | `GT2_VIDEO_PAL` |
| ---: | --- | --- | --- | --- | :---: | :---: | :---: | :---: |
| 1 | `japan/arcade` | Japan, Asia Disc 1 Arcade (initial pressing) | `SCPS-10116` | `1999-11-28 18:59:29Z` | 0 | 0 | 25 | 0 |
| 2 | `usa/arcade` | USA Arcade Mode (Rev 1 / v1.1) | `SCUS-94455` | `1999-12-11 15:20:44Z` | 1 | 0 | 25 | 0 |
| 3 | `japan/sim` | Japan Disc 2 Gran Turismo (Rev 1 / v1.1) | `SCPS-10117` | `1999-12-22 09:33:51Z` | 1 | 1 | 29 | 0 |
| 4 | `europe/arcade` | Europe Disc 1 Arcade Mode (single PAL pressing) | `SCES-02380` | `1999-12-28 08:26:34Z` | 1 | 1 | 29 | 1 |
| 5 | `europe/sim` | Europe Disc 2 Gran Turismo Mode (single PAL pressing) | `SCES-12380` | `1999-12-28 08:26:47Z` | 1 | 1 | 29 | 1 |
| 6 | `usa/sim` | USA Simulation Mode (Rev 2 / v1.2) | `SCUS-94488` | `1999-12-29 06:32:30Z` | 1 | 1 | 29 | 0 |

Because every Arcade disc still ships `OVL4_GTMENU` inside `GT2.OVL` and every Simulation / GT Mode disc still ships `OVL2_ARCADE`, the six discs record every patch Polyphony Digital applied across December 1999.

## Build-feature macros (`include/gt2_config.h`)

`include/gt2_config.h` derives feature macros from two build axes (`GT2_LOCALE_*` and `GT2_DISC_*`) rather than scattering raw disc-ID checks through game code:

- Locale: `GT2_LOCALE_US`, `GT2_LOCALE_JP`, `GT2_LOCALE_EU`, and `GT2_LOCALE_WEST` (`US || EU`).
- Disc role: `GT2_DISC_ARCADE` vs `GT2_DISC_GT_MODE`.
- Video and timing: `GT2_VIDEO_PAL` (50 Hz vertical refresh, 25 Hz physics tick, 256p/512i display geometry; `include/gt2_timing.h`) vs NTSC (60 Hz, 30 Hz, 240p/480i).
- Per-revision flags (`include/gt2_config.h`, `include/gt2_race_config.h`):
  - Initial `SCPS-10116` (`1999-11-28`) vs the five later discs: `GT2_HAS_RACE_TIME_SCALE`, `GT2_HAS_LANGUAGE_SPRITES`, `GT2_PAD_TRACKS_CONNECTION`, `GT2_SPU_DMA_FLUSH_BLOCK`, `GT2_RECORD_BEFORE_START_RESET`, `GT2_ABORT_SCAN_ON_CARD_SWAP`, and the manifest constants `GT2_BOOST_TORQUE_FACTOR` (2352 vs 7133) and `GT2_BOOST_GAIN_BIAS` (4096 vs 3072).
  - Early NTSC Arcade (`SCPS-10116`, `SCUS-94455`) vs the four late-December pressings (`japan/sim` Rev 1, `europe/arcade`, `europe/sim`, `usa/sim` Rev 2): `GT2_BOUNDED_RANKING_SLOTS` (Garage corruption fix and save-repair guard), `GT2_MUTE_GHOST_CAR`, `GT2_CLAMP_LOGO_HEIGHT`, `GT2_HAS_EU_ARCADE_ASSETS`, and `GT2_EVENT_COUNT_EXCLUSIONS` (25 for 98.20% vs 29 for 100.00%).

## Verified revision fixes across the six discs

### Between `japan/arcade` (`1999-11-28`) and `usa/arcade` Rev 1 (`1999-12-11`)

- Turbo boost scaling (`src/OVL0_RACE/car_transmission_and_engine.c`): `SCPS-10116` normalized boost torque below 2352 by `(torque * 2352) >> 12` instead of the Q12 reciprocal `(torque * 7133) >> 12` (`4096^2 / 2352`), producing a 3.03× discontinuity at `torque == 2352`. All five later discs replace 2352 with 7133, lower boost onset from 4096 to 3072, and shift right by 17 instead of 16.
- Point-to-point finish-time overwrite (`src/OVL0_RACE/race_clock_and_sector_timing.c`): on point-to-point courses (`flags & 0x20`), `SCPS-10116` overwrote `car->start = time` before calling `race_process_car_finish_time()`, zeroing the recorded time; all later discs swap the order.
- Controller disconnect auto-pause and 2P `START` pause (`src/RESIDENT/pad_port.c`, `src/OVL0_RACE/race_menu_loop.cpp`): added under `GT2_PAD_TRACKS_CONNECTION` across all five later discs.
- Out-of-bounds dirt-tire write (`src/OVL1_TITLE/menu_car_parts.cpp`): moved `GTMenu_UpdatePart45Installation` inside `if (!mode)` so non-garage entries with index `-1` cannot write out of bounds.
- Memory card mid-scan swap guard (`src/RESIDENT/card_vsync.c`): aborts header/directory scan states 3..5 cleanly on `EvSpNEW` instead of retrying `_card_clear` on a swapped card.
- SPU DMA 64-byte flush block (`src/RESIDENT/spu_dma_transfer.c`): increments DMA block count by `GT2_SPU_DMA_FLUSH_BLOCK` (`+ 1`: `(size + 1) << 16 | 16`) across all five later discs.
- Kids Prize string migration (`src/OVL0_RACE/race_hud.c`, `src/OVL0_RACE/race_pause_menu.c`): moved `"GET KIDS PRIZE!"` out of `OVL0_RACE` `.data` into the localized `data-race.txd` archive.
- Language selector replacement (`src/OVL1_TITLE/title_menu_controller.c`): replaced `SCPS-10116`'s `"TEST LANGUAGE SEL"` debug menu (which listed `"ITALIC"`) with the localized menu resources.
- Gear-ratio slider widening (`src/RESIDENT/resident_car_settings.c`): keeps auto-setup gear ratios inside manual slider limits.
- Removal of `g_race_scale_q12`: present only on `SCPS-10116`.

### Between `usa/arcade` Rev 1 (`1999-12-11`) and late-December GT / PAL builds (`1999-12-22..29`)

- 98.20% to 100.00% completion denominator (`src/OVL4_GTMENU/gtmenu_stats_and_battle_loader.c`): changed `GTMenuGetCompletionPercentHundredths()` from `count * 10000 / (248 - 25)` (223) to `count * 10000 / (248 - 29)` (219); see [findings.md](findings.md) for the full accounting of all 248 event entries.
- Garage corruption fix and save-repair guard (`src/RESIDENT/save_records_and_garage.c`, `src/OVL0_RACE/race_results_pages.c`): capped Machine Test ranking `list->count` at 8 (preventing overflow into Player 1's Garage at `+15476`), routed name writes through bounds-checked `set_name_slot_text()`, and added `if ((unsigned char)list->count > 8) list->count = 0;` to repair saves already corrupted by NTSC Arcade discs.
- Boot logo VRAM row-511 clamp (`src/BOOT/boot_logo_sequence.cpp`): clamped lower-half upload height from `256 - shift` to `255` so boot logos never overwrite row 511 CLUTs.
- Ghost-car audio muting (`src/OVL0_RACE/race_progress.c`): silences ghost engine/tire audio feedback under `GT2_MUTE_GHOST_CAR`.
- Spanish Kids Prize encoding fix: removed the stray `\xa3` byte before `HA GANADO EL PREMIO INFANTIL!` in `data-race.txd`.

## Regional differences (Japan vs North America vs Europe)

| Subsystem | Japan (`SCPS-10116` / `10117`) | North America (`SCUS-94455` / `94488`) | Europe (`SCES-02380` / `12380`) |
| --- | --- | --- | --- |
| Video and physics rate | NTSC 60 Hz (30 Hz physics, 240p/480i) | NTSC 60 Hz (30 Hz physics, 240p/480i) | PAL 50 Hz (25 Hz physics, 256p/512i, aspect frustum 121 vs 132) |
| Units (`include/gt2_units.h`) | PS, kg, kgf·m, km/h, Yen (100× display `"00"` suffix) | HP (`ps*1000/1014`), lbs, lb-ft, mph, Credits | HP (`ps*1000/1014`), kg, kgf·m, km/h, Credits |
| Languages | Japanese (locale 0) | US English (locale 1) | 5-language boot picker (UK En, Fr, De, It, Es: locales 2..6); UK En swaps Vauxhall for Continental Opel via car exclusion mask bit 3 vs bit 2 |
| GT League progression | Unlocks `PFL`/`EPL`/`GTW` directly via licenses | Locks `PFL`/`EPL` behind all 16 National wins and `GTW` behind all 6 `PFL`/`EPL` wins | Same 16-National / 6-Pacific gate as US |
| Tire longitudinal slip deadzone | 568 Q12 m/s (~0.50 km/h) | 70 Q12 m/s (~0.06 km/h, 8.1× tighter) | 70 Q12 m/s (~0.06 km/h) |
| AI wall recovery | 40 m reverse lookahead, static ~60° threshold | 10 m lookahead, dynamic speed-interpolated threshold | Same as US plus `car->state == 4` anti-oscillation guard |
| License stop-zone tolerance | < 1.0 km/h (`1138`) | < 1.0 km/h (`1138`) | < 1.5 km/h (`1707`, 50% wider) |
| Wheel road-height filter | 2-sample average | 2-sample average | Exponential IIR filter `((h >> 4) + w->height) >> 1` |
| CD-XA BGM stream speed | 2× speed (`mode = 192`), default vol 192 | 1× speed (`mode = 64`), default vol 240 | 1× speed (`mode = 64`), default vol 240 |
| Ending movies in Arcade Goodies | 2 endings (Track 25 Arcade clear + Track 26 GT World) | 2 endings (Track 25 + Track 26) | 1 ending only (Track 25, unlocked by GT World; Track 26 omitted) |
| MDEC ring buffer (`OVL5_MOVIE`) | 32 × 18,144 B (580,608 B) | 32 × 18,144 B (580,608 B) | 26 × 22,176 B (576,576 B) on `europe/arcade`; 32 × 18,144 B on `europe/sim` |
| Trackside billboard blacklist | Texture IDs 0, 30, 33, 76 | Texture ID 19 | Texture ID 20 |
| Memory card save prefix | `BISCPS-10116GAME` / `REPLAY` | `BASCUS-94455GAME` / `REPLAY` | `BESCES-02380GAME` / `REPLAY` |

## Europe Disc 1 vs Disc 2: built 13 seconds apart

Europe's `SCES_023.80` (`1999-12-28 08:26:34Z`) and `SCES_123.80` (`08:26:47Z`) were built 13 seconds apart from the same tree: `OVL3_CARPREP.bin` is byte-identical across both discs, `OVL0_RACE`, `OVL2_ARCADE`, and `OVL4_GTMENU` have identical byte sizes and differ only in disc-role constants and address bindings, and `OVL5_MOVIE` differs only in the `GT2_MOVIE_RING_SLOTS` and `GT2_MOVIE_RING_FRAME_BYTES` MDEC ring buffer configuration (`GT2_LOCALE_EU && GT2_DISC_ARCADE`).
