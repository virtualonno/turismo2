# Edition capability macros, fonts, and localization

Gran Turismo 2 compiles all six retail discs (Japan, North America, and Europe across Arcade and
Simulation discs, spanning seven UI locales) from a single C and C++ source tree. Rather than
scattering raw region or disc-serial checks across game logic, the tree separates build variation
into orthogonal capability macros (`include/gt2_config.h`), numeric manifest headers, and a
resident 4bpp glyph cache that handles ASCII, Western accented Latin, and PlayStation BIOS Kanji
ROM rendering uniformly.

## Capability and manifest header stack

```mermaid
flowchart LR
    BUILD["Build identity (VERSION_*, REGION_*, DISC_*)"] --> CFG["gt2_config.h (50+ orthogonal 0/1 capability macros)"]
    CFG --> MAN["Manifest headers: gt2_units.h, gt2_timing.h, gt2_hud_layout.h, gt2_text_layout.h, gt2_race_config.h"]
    MAN --> CODE["Single C/C++ source tree (6 retail discs)"]
    LOC["Runtime locale g_race_block_base[0] (0=JP, 1=US, 2..6=EU)"] --> TXD["/.text/data-*.txd record select (race_load_selected_record)"]
    LOC --> AVAIL["g_gtmenu_car_availability_table (UK Vauxhall vs Continental Opel)"]
    TXD --> FONT["4bpp VRAM glyph cache + BIOS Kanji ROM (Krom2RawAdd / text_slot.c)"]
```

| Header | Responsibility | Representative controls |
| --- | --- | --- |
| `include/gt2_config.h` | Translates `VERSION_*`, `REGION_*`, `DISC_*` into 50+ orthogonal 0/1 capability macros | `GT2_VIDEO_PAL`, `GT2_LOCALE_JP`/`US`/`EU`/`WEST`, `GT2_DISC_ARCADE`/`GT_MODE`, `GT2_BOUNDED_RANKING_SLOTS`, `GT2_SPU_DMA_FLUSH_BLOCK`, `GT2_HAS_SECOND_ENDING` |
| `include/gt2_units.h` | Physical unit conversions, currency formatting, and speedometer scaling | `GT2_PS_TO_DISPLAY_POWER`, `GT2_KG_TO_DISPLAY_WEIGHT`, `GT2_KGFM_TO_DISPLAY_TORQUE`, `GT2_FINISH_CREDIT_DIGITS`, `GT2_FORWARD_SPEED_SCALE`, `GT2_SPEED_HUNDREDTHS` |
| `include/gt2_timing.h` | 60 Hz NTSC vs 50 Hz PAL frame budgets, stop-zone thresholds, and XA speed | `GT2_REFRESH_HZ`, `GT2_LAP_TIME_SCALE_NUM` (100 vs 120), `GT2_SPEED_TIME_LIMIT` (1138 vs 1707), `GT2_MOVIE_TIMEOUT_FRAMES` (900 vs 750), `GT2_CD_TRACK_MODE` (`0xc0` vs `0x40`) |
| `include/gt2_hud_layout.h` | 240p vs 256p HUD coordinates, camera half-height, and movie Y offsets | `GT2_SCREEN_HEIGHT` (240 vs 256), `GT2_CAMERA_HALF_HEIGHT` (132 vs 121), `GT2_HUD_TOP_OFFSET` (0 vs 8), `GT2_HUD_MAP_Y` (144 vs 160) |
| `include/gt2_text_layout.h` | Per-tier text bank byte offsets, string lengths, glyph CLUTs, and card prefixes | `GT2_GLOBAL_TEXT_RECORD_BYTES` (`1909`/`1961`/`1976`), `GT2_RACE_TEXT_RECORD_BYTES` (`5498`/`6421`/`6467`), `GT2_CARD_FILENAME_PREFIX`, `GT2_CAR_VARIANT_BYTE_ENCODED` |
| `include/gt2_race_config.h` | Overlay entry addresses, turbo boost constants, slip deadzone, event denominator, MDEC ring split | `GT2_SLIP_THRESHOLD` (568 vs 70), `GT2_EVENT_COUNT_EXCLUSIONS` (25 vs 29), `GT2_MOVIE_RING_SLOTS` (26 vs 32) |
| `include/gt2_volume_ids.h` | `GT2.VOL` file-index slots across `japan/arcade` and later archive layouts | `GT2_VOL_RACE_TEXT`, `GT2_VOL_HUD_PACK`, `GT2_VOL_RACE_SPRITES`, `GT2_VOL_RACE_TEXTURES`, `GT2_VOL_PACKED_TABLES` |

## Physical units and currency conversion

Internal simulation and save data always use metric SI quantities (metric PS, kg, kgf·m, km/h, and
raw credit integers). Display routines convert at render time:

| Locale | Power | Weight | Torque | Speed | Currency |
| --- | --- | --- | --- | --- | --- |
| Japan (`GT2_LOCALE_JP`) | `ps` (PS) | `kg` | `kgfm` | `km/h` (`0x168000` scale) | Appends `"00"` (`100` Yen per unit) |
| North America (`GT2_LOCALE_US`) | `ps * 1000 / 1014` (HP) | `kg * 22046 / 10000` (lbs) | `kgfm * 72329 / 10000` (lb-ft) | `mph` (`0xdfbdd` scale, `* 10000 / 16093`) | 1:1 Credits |
| Europe (`GT2_LOCALE_EU`) | `ps * 1000 / 1014` (HP) | `kg` | `kgfm` | `km/h` (`0x168000` scale) | 1:1 Credits |

Note the Western truncation interaction in `GTMenuCheckEventEntryEligibility()`: event caps are
checked against raw metric PS while displayed through `GT2_PS_TO_DISPLAY_POWER`, so 507 PS and
508 PS both display as `500 HP` while 508 PS fails a 507 PS cap.

## Resident font engine, 4bpp glyph cache, and animated text slots

Text rendering lives in `RESIDENT` across four modules (`src/RESIDENT/render/font_and_prim_render.c`,
`font_glyph.c`, `text_draw.c`, `text_slot.c`, plus `cache_texture_glyph_4bpp()` in
`src/RESIDENT/render/resident_font_and_math.c` and `jis_to_shift_jis()` in `jis_to_shift_jis.c`):

- **Kerning and accented glyphs (`font_and_prim_render.c`):** `drawFontGlyph()`,
  `drawKernedString()`, and `getGlyphAdvance()` render proportional bitmap fonts stored as 4bpp
  sprite sheets in VRAM (`GT2_GLYPH_CLUT = 0x3c680000` on `japan/arcade`, `0x3d680000` on later
  discs; 265 vs 267 glyphs under `GT2_GLYPH_A_COUNT`). Western builds support composed diacritic
  accents (`accent = (data->words + (GLYPH_WORDS - 1))[accentIndex]`) for French, German, Italian,
  and Spanish text.
- **BIOS Kanji ROM and dynamic 4bpp caching (`boot_logo_sequence.cpp`,
  `resident_font_and_math.c`):** At startup, `BOOT` initializes PlayStation BIOS Kanji ROM access
  (`Krom2RawAdd()`). Japanese strings and Memory Card titles (`jis_to_shift_jis()`) unpack 1bpp
  BIOS ROM glyphs on demand via `cache_texture_glyph_4bpp()` into a VRAM glyph cache slot, while
  car variant/color name tables (`g_gtmenu_text_table`) store 16-bit encodings in Japan
  (`GT2_CAR_VARIANT_BYTE_ENCODED = 0`) versus 8-bit encodings in Western builds
  (`GT2_CAR_VARIANT_BYTE_ENCODED = 1`).
- **Animated `SlotItem` reveals (`src/RESIDENT/render/text_slot.c`):** `initTextSlot()`,
  `startTextSlotReveal()`, `startTextSlotFadeOut()`, `updateTextSlotTimer()`, and `drawTextSlot()`
  drive GT2's signature wipe-in/wipe-out menu titles using paired semi-transparent gradient
  rectangles (`drawSemiTransparentGradientRect()`), per-character wave speed (`style.wave_speed`),
  RGB color interpolation from `attrs` to `end_color`, and alignment flags (`0x80` center, `0x100`
  right).

## Seven-locale model, EU 5-language picker, and Vauxhall / Opel masking

`g_race_block_base[0]` holds the active locale index (`0` Japanese, `1` US English, `2` UK English,
`3` French, `4` German, `5` Italian, `6` Spanish):

- **Text banks (`/.text/data-global.txd`, `data-title.txd`, `data-race.txd`, `data-arcade.txd`,
  `data-gt.txd`):** Each bank contains one record per locale; `race_load_selected_record()`
  (`src/OVL0_RACE/render/race_view_setup.c`) indexes `records[g_race_block_base[0]]`. Because early
  pressings shipped slightly different string offsets across `japan/arcade`, `usa/arcade`, and the
  four late-December discs, `include/gt2_text_layout.h` groups all six discs into three text-layout
  tiers (`GT2_TEXT_OFFSET(normal, us, jp)`).
- **European 5-language selector (`src/OVL1_TITLE/menu/title_menu_controller.c`):** On European builds
  (`GT2_LOCALE_EU`), `OVL1_TITLE` displays a 5-flag language picker (selecting locales 2..6) before
  entering the title menu; on `japan/arcade` (`!GT2_HAS_LANGUAGE_SPRITES`), the same code path
  preserves an early plain-text `"TEST LANGUAGE SEL"` prototype.
- **Regional car availability and Vauxhall/Opel swap (`OVL4_GTMENU`):** `g_gtmenu_car_availability_table`
  masks dealership and used-car rosters by language bit. On `europe/sim`, locale `2` (UK English)
  exposes Vauxhall (`BVN0001`/`BVR0001`) while masking Opel (`GON0001`/`GOR0001`), whereas locales
  `3..6` (Continental European languages) invert that mask — enabling a single PAL save to complete
  both brand cups for `221 / 219 = 100.91%`.

Proof: `include/gt2_config.h`, `include/gt2_units.h`, `include/gt2_timing.h`, `include/gt2_hud_layout.h`, `include/gt2_text_layout.h`, `include/gt2_race_config.h`, `src/RESIDENT/render/font_and_prim_render.c`, `src/RESIDENT/render/text_slot.c`, `src/RESIDENT/render/jis_to_shift_jis.c`, `src/RESIDENT/render/resident_font_and_math.c`, `cache_texture_glyph_4bpp()`, `src/OVL0_RACE/render/race_view_setup.c`, `race_load_selected_record()`.
