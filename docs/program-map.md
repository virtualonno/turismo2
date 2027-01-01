# Program map and architecture

Gran Turismo 2 replaces Gran Turismo 1's five self-replacing BIOS `Exec` executables with a single
permanent `RESIDENT` kernel (`pc0.._edata`, zero-padded on disc to the 2 KiB sector-aligned PS-X
EXE envelope) anchored above a shared `0x80010000` overlay slot. At boot, the main PS-X executable
loads `BOOT` into `0x80010000..pc0` and `RESIDENT` at `pc0.._edata`; once `BOOT` indexes `GT2.VOL`
and `GT2.OVL`, `RESIDENT` stays loaded for the lifetime of the process while
`overlay_load_by_index_body()` (entered via `overlay_load_by_index`) inflates whichever of the six
`GT2.OVL` overlays (`OVL0_RACE` through
`OVL5_MOVIE`) the active game mode requires into `0x80010000`.

## Fixed-point, units, and notation conventions

Unless a section explicitly notes otherwise, the GT2 monograph uses the following conventions:

- **Address and bit ranges:** Prose tables write inclusive last-byte ranges (`0x80000000..0x8000FFFF`
  for 64 KiB, `bits 0..5` for a 6-bit field). Vector `memory-map` figures label half-open
  `[lo, hi)` region boundaries (`0x80000000` to `0x80010000`) so each band's byte span equals
  `hi - lo`.
- **Fixed-point formats:** `Q12` scales real values by `4,096` (`1.0 = 0x1000`: normalized pedals,
  grip, slip ratios, lengths in meters, and linear velocities in m/s). `Q16` scales by `65,536`
  (`1.0 = 0x10000`: track centerline distances and per-car physics time step `time_step_q16`).
  Chassis mass and linear forces use `Q2` SI units (`mass = kg << 2`, gravity `g = 40,141` ≈
  `9.8 × 4,096`). Angles use 12-bit binary turns (`4,096 = 360° = 2π rad`).
- **Speed and display units:** Internal physics velocities are `Q12` m/s (`4,096 = 1.0 m/s`,
  `1,138 ≈ 1.0 km/h`, `113,800 ≈ 100 km/h`). Speedometers, power, weight, and torque convert at
  render time via `include/gt2_units.h` (PS vs HP, kg vs lbs, km/h vs mph).
- **Simulation cadence and clock:** Retail races step at `30 Hz` NTSC (`time_step_q16 = 2,184`,
  `inverse_time_step = 122,880`) and `25 Hz` PAL (`time_step_q16 = 2,621`,
  `inverse_time_step = 102,400`), advancing the 1/3 ms race clock `g_race_elapsed_time` by `+100`
  (NTSC) or `+120` (PAL) ticks per physics step (`raw / 3` yields milliseconds without regional drift).
- **Symbol provenance:** C++ RTTI names, Sony Runtime Library symbols, and embedded string tags preserve
  period names; descriptive routine and field names are reconstructed from matched behavior as
  documented in [names.md](names.md).

## Memory map (`0x80010000..0x801FFF00`)

```memory-map
v1
title "Gran Turismo 2 PlayStation RAM map (usa/sim SCUS_944.88: 2 MiB retail vs 8 MiB devkit)"
caption "Half-open [lo, hi) regions on usa/sim; overlay BSS stages GT2.OVL on 2 MiB retail units while 8 MiB devkits cache GT2.OVL in extended heap RAM."
region 0x80000000..0x80010000 label="PlayStation BIOS" note="64 KiB kernel vectors, IRQ, CD/CARD BIOS" fill=hatch
region 0x80010000..0x8005D600 label="Overlay slot (BOOT / OVL0..OVL5)" note="309.5 KiB (0x4D600 B); sized to align16(OVL0_RACE)" fill=solid
region 0x8005D600..0x800A8D5C label="RESIDENT kernel" note="301.8 KiB (.text/.rdata/.data to _edata)" fill=light
region 0x800A8D5C..0x801C93B0 label="Active overlay BSS + retail staging" note="1,153.6 KiB (_edata.._fbss); cleared every switch" fill=white
region 0x801C93B0..0x801F0D60 label="RESIDENT persistent BSS" note="158.4 KiB (_fbss.._end); zeroed once in crt0" fill=light
region 0x801F0D60..0x801FFF00 label="CRT heap and stack guard" note="60.4 KiB (0 B retail heap; 64 KiB stack below $sp)" fill=white
region 0x80200000..0x80800000 label="Devkit 8 MiB extended RAM" note="6 MiB extra heap; caches full ~290 KiB GT2.OVL" fill=hatch
overlay at=0x80010000 size=0x4D5F8 label="OVL0_RACE max"
overlay at=0x80010000 size=0x23DE4 label="BOOT initial"
marker at=0x8005D600 label="pc0 = 0x8005D600"
marker at=0x800A8D5C label="_edata = 0x800A8D5C"
marker at=0x801C93B0 label="_fbss = 0x801C93B0"
marker at=0x801FFF00 label="$sp = 0x801FFF00"
arrow from="Devkit 8 MiB extended RAM" to="Overlay slot (BOOT / OVL0..OVL5)" label="8 MiB inflate"
```

| Address range (`usa/sim` `SCUS_944.88`) | Size | Owner | Role |
| --- | ---: | --- | --- |
| `0x80000000..0x8000FFFF` | 64 KiB | PlayStation BIOS | Kernel vectors, IRQ dispatch, memory card and CD-ROM BIOS state. |
| `0x80010000..0x8005D5FF` | 309.5 KiB | Active overlay (`BOOT` or `OVL0`–`OVL5`) | Overlaid `.text`, `.rdata`, and `.data`. Size is a 16-byte-aligned `OVL0_RACE` image (`0x4D600` B on `usa/sim`). |
| `0x8005D600..0x800A8D5B` | 301.8 KiB (`0x4B75C` B) | `RESIDENT` (live image to `_edata`) | Permanent kernel: `crt0`, overlay loader, gzip/LZSS, CD streaming, GTE car renderers, 24-voice SPU engine, view loops, memory card manager, `CRUNTIME.LIB`, and Sony PlayStation Programmer Tool Runtime Library 4.6/4.7 modules. On disc, `SCUS_944.88` appends 676 zero bytes (`0x800A8D5C..0x800A8FFF`) to pad the PS-X EXE body to a 2 KiB sector boundary (`0x800A9000`, `628,736` B file including the `0x800` B header). |
| `0x800A8D5C..0x801C93AF` | 1,153.6 KiB (1,181,268 B) | Active overlay `.bss` / `COMMON` + game state | Starts at linker symbol `_edata` (`0x800A8D5C`) and spans to `_fbss` (`0x801C93B0`); cleared on every overlay switch by `overlay_clear_edata_to_fbss()` (`src/RESIDENT/boot/overlay_bss_clear.c`) and temporarily holds the ~290 KiB `GT2.OVL` CD staging buffer on retail 2 MiB consoles. Holds overlay-scoped working buffers, race context (`g_race_context`), menu arenas, and `g_race_block_base`. |
| `0x801C93B0..0x801F0D5F` | 158.4 KiB (162,224 B) | `RESIDENT` `.sbss` / `.bss` / `COMMON` | Permanent kernel state zeroed once in `crt0` (`g_display_vsync_state`, `g_card_manager_state`, `g_pad_ports_state`, `g_overlay_archive_table`, `g_global_text_table`, `g_cd_stream_state`, `g_sound_voice_state`). |
| `0x801F0D60..0x801FFF00` | ~60.7 KiB | CRT block heap and stack (grows down from `0x801FFF00`) | 0 B heap on 5 of 6 retail 2 MiB discs (3,680 B on `japan/arcade`), reserving 64 KiB of stack headroom guarded by `check_stack_heap_gap()` (`src/RESIDENT/render/resident_font_and_math.c`); expands to ~6 MiB on 8 MiB devkits. |
| `0x1F800000..0x1F8003FF` | 1 KiB | Scratchpad RAM (D-cache) | Shared working RAM for the 8 GTE renderers, 6-level affine subdivision stack, Sutherland-Hodgman clipper, `gtmenu_init_car_entry()` dyno builder, and per-tick physics state. |

### Six-build section boundaries (`pc0`, `_edata`, `_fbss`)

Every retail build sizes its overlay slot to a 16-byte-aligned `OVL0_RACE` image and anchors `RESIDENT`
at `pc0` with `_edata` immediately following initialized `RESIDENT` data (`config/gt2/builds.tsv`
and `config/gt2/RESIDENT.LNK`):

| Build | Main EXE | `pc0` (`RESIDENT` `.text` start) | `RESIDENT` `.text` end | `_edata` (overlay BSS start) | `_fbss` (`RESIDENT` BSS start) | Overlay BSS window |
| --- | --- | --- | --- | --- | --- | ---: |
| `usa/sim` | `SCUS_944.88` | `0x8005d600` | `0x8008e024` | `0x800a8d5c` | `0x801c93b0` | 1,181,268 B |
| `usa/arcade` | `SCUS_944.55` | `0x8005d5c0` | `0x8008df84` | `0x800a8b04` | `0x801c9180` | 1,181,308 B |
| `japan/sim` | `SCPS_101.17` | `0x8005d4d0` | `0x8008df1c` | `0x800a8bc4` | `0x801c9210` | 1,181,260 B |
| `japan/arcade` | `SCPS_101.16` | `0x8005d210` | `0x8008db34` | `0x800a9554` | `0x801c9800` | 1,180,332 B |
| `europe/sim` | `SCES_123.80` | `0x8005d640` | `0x8008e078` | `0x800a8d98` | `0x801c93e0` | 1,181,256 B |
| `europe/arcade` | `SCES_023.80` | `0x8005d640` | `0x8008e078` | `0x800a8d98` | `0x801c93e0` | 1,181,256 B |

### `RESIDENT` + `GT2.OVL` dynamic inflation and `longjmp` root dispatch

```mermaid
flowchart TD
    CRT0["crt0_resident_entry (src/RESIDENT/crt0.s at pc0 = 0x8005D600): zero RESIDENT BSS (_fbss.._end)"]
    BOOT["resident_main → boot_initialize_game (BOOT at 0x80010000..pc0): ISO-9660 scan, GT2.VOL index, GT2.OVL table → g_overlay_archive_table"]
    ROOT["overlay_dispatch_entry (src/RESIDENT/boot/overlay_dispatch.c): capture root setjmp(s_overlay_dispatch_context)"]
    SWITCH["overlay_switch_to_entry(mode, entry, args[0..3]): stash s_overlay_entry_args[4] → overlay_load_by_index"]
    SILENCE["spu_wait_for_voice_silence + voice_stop_all (keep SPU reverb, sys.ins, VSync, PAD, CARD, CD live)"]
    DEVKIT{"8 MiB devkit cache (g_overlay_archive_table.base != 0)?"}
    STAGE["Retail 2 MiB: cd_stream_seek_sector reads ~290 KiB GT2.OVL into _edata (0x800A8D5C)"]
    CACHED["Devkit 8 MiB: read GT2.OVL directly from upper RAM (0x80200000+)"]
    INFLATE["load_overlay_with_callback: inflate gzip -9 OVL0_RACE..OVL5_MOVIE into 0x80010000..pc0"]
    FLUSH["FlushCache (invalidate 4 KiB I-cache) → overlay_clear_edata_to_fbss: memset(_edata, 0, _fbss - _edata)"]
    LJMP["longjmp(s_overlay_dispatch_context, entry) → unwind stack to overlay_dispatch_entry → invoke new overlay entry(args[0..3])"]

    CRT0 --> BOOT --> ROOT --> SWITCH --> SILENCE --> DEVKIT
    DEVKIT -->|"No"| STAGE --> INFLATE
    DEVKIT -->|"Yes"| CACHED --> INFLATE
    INFLATE --> FLUSH --> LJMP
    LJMP -.->|"next mode switch"| SWITCH
```

## The eight logical programs (47 distinct executables)

Each of the six discs carries 8 logical programs (`BOOT`, `RESIDENT`, and `OVL0_RACE`..`OVL5_MOVIE`),
totaling 48 logical programs and 47 distinct binaries because Europe's Disc 1 and Disc 2 ship an
identical `OVL3_CARPREP.bin`. This repository names the boot program `BOOT` alongside `OVL0_RACE`
through `OVL5_MOVIE` (rather than numbering seven overlays `OVL0`..`OVL6`) because `BOOT` is
concatenated directly into the main PS-X executable at `0x80010000..pc0` ahead of `RESIDENT` and
never occupies a slot inside `GT2.OVL`: both `GT2.OVL`'s 48-byte directory header and
`src/RESIDENT/boot/overlay_dispatch.c` (`struct OverlayArchive.entries[6]` and
`s_overlay_default_entries[6]`) index strictly the six runtime overlays `0..5`.

| Program | Directory | Role | Routines (US Sim / US Arc / JP Sim / JP Arc / EU Sim / EU Arc) | Own code size |
| --- | --- | --- | --- | ---: |
| `BOOT` | `src/BOOT/` | Hardware init, splash logos, ISO-9660 and `GT2.VOL`/`GT2.OVL` indexing, initial state defaults | 47 / 47 / 47 / 47 / 47 / 47 | 7.3 KiB |
| `RESIDENT` | `src/RESIDENT/` + `src/lib/` | Permanent kernel, overlay switcher, streaming/inflate, GTE car renderers, 24-voice SPU engine, memory cards, `CRUNTIME.LIB`, Sony Runtime Library 4.6/4.7 | 843 / 842 / 843 / 842 / 843 / 843 (+ 173 lib) | 168.3–168.6 KiB |
| `OVL0_RACE` | `src/OVL0_RACE/` | 30/25 Hz vehicle physics, track collision, AI, HUD, replays, post-race results, track GTE renderers | 728 / 728 / 728 / 727 / 728 / 728 | 293.1–294.3 KiB |
| `OVL1_TITLE` | `src/OVL1_TITLE/` | Title screen, 15 s attract demos, key config, options, EU 5-language picker, autoload and GT1 import | 301 / 300 / 301 / 296 / 301 / 301 | 66.8–67.9 KiB |
| `OVL2_ARCADE` | `src/OVL2_ARCADE/` | Arcade 1P/2P/Time Trial menus, preview movies, records, unlockable Class S/Rally cars and Goodies | 347 / 347 / 347 / 347 / 347 / 347 | 89.2–89.9 KiB |
| `OVL3_CARPREP` | `src/OVL3_CARPREP/` | Arcade-to-race car/HSV color selection and opponent grid preparation (identical on EU Disc 1 and 2) | 16 / 16 / 16 / 16 / 16 (5 distinct binaries) | 11.2 KiB |
| `OVL4_GTMENU` | `src/OVL4_GTMENU/` | Gran Turismo Mode map, dealerships, 100-car garage, 600-day used cars, tuning, 248 events, licenses | 314 / 314 / 311 / 311 / 314 / 314 | 73.4–74.4 KiB |
| `OVL5_MOVIE` | `src/OVL5_MOVIE/` | `"IS"`-framed 16/24-bit MDEC opening and ending movie streaming player | 55 / 55 / 55 / 55 / 55 / 55 | 5.3–5.4 KiB |

## Source tree overview

The repository contains 390 source units (`331` compiled C/C++ units — `308` game and `23` Sony
Runtime Library — plus `59` assembly units: `18` retained game `.s`, `1` zero-instruction
`overlay_exports.s`, and `40` Sony Runtime Library `.s`) and `329` `.h` headers (plus `kernel.inc`)
under `include/` organized by subsystem domain:

| Directory | `.c` | `.cpp` | `.s` | Other | Domain layout and contents |
| --- | ---: | ---: | ---: | --- | --- |
| `src/BOOT/` | 21 | 1 | 0 | 1 `.h` | Bootloader, ISO-9660 reader, splash logo sequence, state defaults (22 units) |
| `src/RESIDENT/` | 108 | 6 | 15 | `CRUNTIME.LST`, 1 `.h` | 12 domain subdirs (`audio`, `boot`, `car`, `card`, `cd`, `crt`, `memory`, `menu`, `pad`, `render`, `runtime`, `save`) + root kernel units: `CRUNTIME.LIB` (17 C units), GTE car renderers, 24-voice SPU engine, view loops (129 units) |
| `src/OVL0_RACE/` | 50 | 10 | 4 | 6 `.h` | 9 domain subdirs (`ai`, `camera`, `course`, `hud`, `menus`, `physics`, `render`, `results`, `session`): race loops, vehicle physics, track geometry, AI, HUD, track/object GTE renderers (64 units) |
| `src/OVL1_TITLE/` | 44 | 7 | 0 | 4 `.h` | 5 domain subdirs (`core`, `menu`, `race`, `render`, `selection`): title screen, attract mode, options, memory card autoload, race setup builders (51 units) |
| `src/OVL2_ARCADE/` | 30 | 2 | 0 | 3 `.h` | 4 domain subdirs (`car`, `core`, `menu`, `records`): Arcade Mode menus, 1P/2P dispatch, records, Goodies (32 units) |
| `src/OVL3_CARPREP/` | 2 | 0 | 0 | - | Arcade car/opponent selection bridge (2 units) |
| `src/OVL4_GTMENU/` | 21 | 2 | 0 | 3 `.h` | GT Mode map, dealerships, garage, tuning, license center, event synthesizer (23 units) |
| `src/OVL5_MOVIE/` | 3 | 1 | 0 | - | MDEC FMV playback loop and ring buffer (4 units) |
| `src/lib/` | 23 | 0 | 40 | 8 `.lst`, 2 `.h` | 9 library subdirs (`api`, `c2`, `card`, `cd`, `etc`, `gte`, `libpad`, `libpress`, `press`): decompiled Sony PlayStation Programmer Tool Runtime Library 4.6 and 4.7 modules (63 code units) |
| `include/` | - | - | - | 329 `.h`, 1 `.inc` | 17 domain subdirs (`arcade`, `audio`, `boot`, `car`, `card`, `cd`, `gtmenu`, `menu`, `movie`, `pad`, `race`, `race_ui`, `render`, `runtime`, `save`, `title`, `title_ui`) + 27 root files (`26` `.h` + `kernel.inc`) |

## Native GNU C++ 2.8.1 polymorphic hierarchy (18 game classes)

Gran Turismo 2 compiles 28 game C++ translation units with `-frtti -fno-exceptions -fvtable-thunks`
(plus `src/RESIDENT/rtti_cast.cpp` under the `libgcc` recipe without `-fvtable-thunks`, 29 `.cpp`
units total), organizing its 18 polymorphic game classes into two inheritance trees (alongside the
4 `libgcc2` RTTI runtime classes in `src/RESIDENT/rtti_cast.cpp`: `type_info`, `__user_type_info`,
`__si_type_info`, `__class_type_info`):

- `ScreenViewLoop` (`src/RESIDENT/menu/screen_view_loop.cpp`): abstract base screen loop (`_vptr` at `+0x00`)
  - `psxViewLoop` (`src/RESIDENT/menu/psx_view_loop.cpp`): VSync hook registration, controller polling, display mode setup
    - `psxMovieLoop` (`src/OVL5_MOVIE/psx_movie_loop.cpp`): MDEC video streaming view loop (inherits directly from `psxViewLoop` for custom 24-bit VRAM paging)
    - `psxViewLoopDoubleBuffer` (`src/RESIDENT/menu/psx_view_loop_double_buffer.cpp`): double-buffered `ViewOtPool` and `ViewPrimBuf` frame loop
      - `VendorBootLogo` (`src/BOOT/boot_logo_sequence.cpp`): regional boot splash logo sequence
      - `RaceViewLoop` (`src/OVL0_RACE/session/race_menu_loop.cpp`): 3D race/replay simulation and draw loop
        - `RaceDevelopment` (`src/OVL0_RACE/session/race_development.cpp`): bare-metal developer race harness (unreachable in retail)
      - `QuickMenu` (`src/OVL0_RACE/menus/quick_menu.cpp`, `quick_menu_stack.cpp`): pre-race, pause, and post-race menu overlay
      - `PreQuickMenuIO` (`src/OVL0_RACE/menus/quick_menu.cpp`): pre-race I/O and transition view loop
      - `BaseMenu` (`src/OVL1_TITLE/menu/base_menu.cpp`): stacked page-controller menu engine for title screen, options, language select, and autoload
      - `ArcadeMenu` (`src/OVL2_ARCADE/menu/arcade_menu.cpp`): Arcade Mode car/course/class UI and 3D spinning car preview
      - `ArcadeRacingMenu` (`src/OVL2_ARCADE/menu/arcade_racing_menu.cpp`): Arcade Mode pre-race grid and course splash
      - `GTMenu` (`src/OVL4_GTMENU/gt_menu.cpp`): GT Mode world map, garage, dealerships, and tuning UI
      - `GTLoadingMenu` (`src/OVL4_GTMENU/gt_menu.cpp`): 13-frame GT Mode transition wipe
      - `GTBattleMenu` (`src/OVL4_GTMENU/gt_battle_menu.cpp`): Event Synthesizer opponent builder
- `RaceMenuLoop` (`src/OVL0_RACE/session/race_menu_loop.cpp`): GNU computed-`goto` (`&&label` / `goto *ptr`) state machine driving pre-race -> race -> replay -> results -> retry (composing `RaceViewLoop`, `PreQuickMenuIO`, and `QuickMenu` as value members)
  - `ArcadeRaceLoop` (`src/OVL0_RACE/session/arcade_race_loop.cpp`)
  - `GranTurismoRaceLoop` (`src/OVL0_RACE/session/gran_turismo_race_loop.cpp`)

```mermaid
flowchart TD
    subgraph TREE1["ScreenViewLoop hierarchy (15 classes, _vptr at +0x00)"]
        SVL["ScreenViewLoop (RESIDENT)"]
        PVL["psxViewLoop (RESIDENT): VSync, PAD, display"]
        PMV["psxMovieLoop (OVL5_MOVIE): 24-bit MDEC paging"]
        PDB["psxViewLoopDoubleBuffer (RESIDENT): ViewOtPool + ViewPrimBuf"]
        VBL["VendorBootLogo (BOOT)"]
        RVL["RaceViewLoop (OVL0_RACE)"]
        RDEV["RaceDevelopment (OVL0_RACE, unreachable)"]
        QM["QuickMenu (OVL0_RACE)"]
        PQM["PreQuickMenuIO (OVL0_RACE)"]
        BM["BaseMenu (OVL1_TITLE)"]
        AM["ArcadeMenu (OVL2_ARCADE)"]
        ARM["ArcadeRacingMenu (OVL2_ARCADE)"]
        GTM["GTMenu (OVL4_GTMENU)"]
        GTL["GTLoadingMenu (OVL4_GTMENU)"]
        GTB["GTBattleMenu (OVL4_GTMENU)"]
        SVL --> PVL
        PVL --> PMV
        PVL --> PDB
        PDB --> VBL
        PDB --> RVL --> RDEV
        PDB --> QM
        PDB --> PQM
        PDB --> BM
        PDB --> AM
        PDB --> ARM
        PDB --> GTM
        PDB --> GTL
        PDB --> GTB
    end

    subgraph TREE2["RaceMenuLoop hierarchy (3 classes, _vptr at +0x0C, computed-goto FSM)"]
        RML["RaceMenuLoop (OVL0_RACE)"]
        ARL["ArcadeRaceLoop (OVL0_RACE)"]
        GTRL["GranTurismoRaceLoop (OVL0_RACE)"]
        RML --> ARL
        RML --> GTRL
    end

    RML -.->|"value members"| RVL
    RML -.->|"value members"| PQM
    RML -.->|"value members"| QM
```

## Subsystem guides (`docs/systems/`)

Each subsystem chapter traces one architectural layer from hardware registers and RAM budgets
through named routines and data formats. Deep behavioral audits live in [findings.md](findings.md)
and all ten dossiers under `docs/findings/`.

### Platform, memory, storage, and I/O

- [Boot sequence, resident kernel, and overlay switching](systems/boot-and-overlays.md) — `crt0` -> `BOOT` -> `RESIDENT` handoff, six-build RAM budgets, ISO-9660/`GT2.VOL` indexing, `setjmp`/`longjmp` switching, and 8 MiB devkit cache.
- [Streaming, compression, and asynchronous CD I/O](systems/streaming-and-compression.md) — three-mode `inflateGzipStream()`, `$sp`-pivot coroutine decompression, `gtzip` LZSS, and asynchronous CD sector ring VM.
- [Memory architecture, CRUNTIME heap, and packed databases](systems/memory-and-runtime-allocators.md) — GCC 2.95.2 `CRUNTIME.LIB` block heap, 64 KiB stack guard, `_edata.._fbss` overlay scratch, Scratchpad arenas, `packed_table.c` record loaders, and `libgcc2` runtime.
- [Controllers, analog calibration, and force feedback](systems/controllers-and-force-feedback.md) — Sony Runtime Library 4.7 `LIBPAD`, dual-port VSync polling, deadzone and NeGcon calibration, DualShock dual-motor vibration, 1997 single-motor fallback, and Namco JogCon directional force feedback.
- [Saves, Memory Card driver, and regional formats](systems/saves-and-memory-card.md) — interrupt-driven card manager, verify-after-write bad-sector remapping, unified 32,416-byte `*GAME` saves, `*REPLAY` mini-FAT container, CRC-32, and GT1 import.
- [Edition capability macros, fonts, and localization](systems/edition-and-localization.md) — `gt2_config.h` feature axes, physical unit conversions, 4bpp glyph cache and Kanji ROM, animated `text_slot.c`, EU 5-language picker, and Vauxhall/Opel masking.

### Rendering, cameras, and HUD

- [C++ view loops, double buffering, and COP2/GTE renderers](systems/view-loops-and-rendering.md) — 18-class GNU C++ 2.8.1 hierarchy, `ViewOtPool`/`ViewPrimBuf` double buffering, DMA2/DMA6 pipelining, PAL 256p/512i overscan, and the 8 COP2/GTE Scratchpad renderers.
- [Track sectors, sky dome, lighting, and car rendering](systems/track-sky-and-car-rendering.md) — course pack pointer relocation, sector GTE scaling, sky dome batching, car CLUT blending and custom wheels, LOD/gloss, particle fade pool, and regional billboard blacklists.
- [Race HUD, gauges, telemetry, and result overlays](systems/hud-and-telemetry.md) — tachometer/speedometer needles, boost gauge, replay pedal/steering telemetry, tire-wear RGB gauges, minimap, countdown/finish banners, and post-race result pages.
- [Replays, ghosts, and camera paths](systems/replays-ghosts-and-cameras.md) — delta-RLE varint `InputStream`, deterministic ghost physics and flying-lap pose interpolation, 9-camera replay cycler, `CameraEventList` cubic splines, and GTE `LZCS`/`LZCR` direction normalization.

### Simulation, physics, AI, and rules

- [Vehicle dynamics](systems/vehicle-dynamics.md) — 30/25 Hz fixed-point cadence, Q-formats, per-tick pipeline, 15-step pedals, speed-sensitive steering, countersteer unlock, TCS/ASM/ABS, aerodynamics/slipstream, and 810 kg weight floor.
- [Engine curves, drivetrains, tires, and suspension](systems/engine-drivetrain-and-suspension.md) — 16-point dyno curves, twin-stage turbo and BOV, Prius Hybrid and CVT, 4-state clutch, 7 AWD/2WD topologies, 8 differentials including AYC, tire wear/combined slip, and 5-pass suspension.
- [Track surface, collision, replays, and AI](systems/track-collision-and-ai.md) — `TrackNode` ring, 4×4 `FaceGrid` GTE `NCLIP` road queries, quad centroid height interpolation, NTSC FIR vs PAL IIR filtering, GTE `MVMVA` wall sweeps, and massless time-scale car impacts.
- [AI racing lines, overtaking, and pit strategy](systems/ai-lines-and-pit-strategy.md) — 7-line `CourseLineSetupRecord` architecture, curvature/banking corner speeds, grade-adjusted braking, pure-pursuit + rally drift steering, 8-zone proximity overtaking, and 5.0 s pit stops.
- [Race rules, timing clock, and session lifecycle](systems/race-rules-and-session-lifecycle.md) — `RaceMenuLoop` computed-`goto` FSM, `QuickMenu`/`PreQuickMenuIO`, 1/3 ms race clock, start/finish and reverse-crossing lap validation, championship scoring, license rules, and `dt` rubber-banding.

### Audio and streaming media

- [24-voice SPU sound engine and `SEQG` sequencer](systems/sound-and-sequencer.md) — direct SPU MMIO/DMA4 driver, linear SPU RAM allocator, 10 reverb presets, 3-state lock-byte 24-voice assembly pool, and `SEQG` 16-track sequencer.
- [Engine synthesizer, race effects, and XA music](systems/engine-synth-and-race-audio.md) — dual-channel `ENGN` RPM crossfade, 3D Doppler pitch and distance attenuation, turbo BOV and tire screech synthesis, regional `bgm_table.c` XA music streams, and ghost muting.
- [Full-motion movie playback](systems/movie-playback.md) — `"IS"`-framed MDEC decoder, `europe/arcade` 26×22,176 B ring split, planar `gtzip` DC + GTE `LZCR` VLC, concurrent DMA arbitration, and 24-bit VRAM paging.

### Menus, progression, and Arcade

- [Title shell and Gran Turismo Career Mode](systems/career-and-menus.md) — `BaseMenu`, attract mode, options/calibration, Trade/Merge, `GTMenu`/`GTLoadingMenu`/`GTBattleMenu`, 100-car garage, 600-day used cars, tuning/Car Wash, 248 events, and 6×10 licenses.
- [Arcade Mode and car preparation bridge](systems/arcade-and-carprep.md) — 1P/2P Battle/Time Trial page stack, dynamic garage classification, Class S/Rally unlocks, embedded course preview FMV, Goodies, Guest Garage, and `OVL3_CARPREP` HSV paint re-roll.

## Investigation dossiers (`docs/findings/`)

- [Compiler archaeology and ABI contracts](findings/compiler-archaeology-and-abi.md)
- [Regional and disc revision deltas](findings/regional-and-disc-revisions.md)
- [Vehicle physics and simulation anomalies](findings/physics-and-simulation-anomalies.md)
- [Hidden mechanics and cut content](findings/hidden-mechanics-and-cut-content.md)
- [Completion accounting, prize draws, and career economy](findings/completion-accounting-and-prize-draws.md)
- [Garage encoding, hybrid car hydration, and integer dyno pipelines](findings/garage-encoding-and-hybrid-mechanics.md)
- [AI braking inversion, timestep catch-up, tire wear, and endurance pit stops](findings/ai-catchup-tire-wear-and-endurance-pits.md)
- [Two-disc overlay architecture, 0-byte retail heap, and Scratchpad pipeline](findings/two-disc-overlay-and-scratchpad-pipeline.md)
- [Event Synthesizer, license grading, and Machine Tests](findings/event-synthesizer-license-grading-and-machine-tests.md)
- [Fixed-point tire slip, aerodynamics, drivetrain topologies, and ABS/TCS](findings/fixed-point-tire-slip-aero-and-drivetrain-model.md)
