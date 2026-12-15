# Program Map and Architecture

Gran Turismo 2 replaces Gran Turismo 1's five self-replacing BIOS `Exec` executables with a **single permanent `RESIDENT` kernel** (`pc0..end`) anchored above a **shared `0x80010000` overlay slot**. At boot, the main PS-X executable loads `BOOT` into `0x80010000..pc0` and `RESIDENT` at `pc0..end`; once `BOOT` indexes `GT2.VOL` and `GT2.OVL`, `RESIDENT` stays loaded for the lifetime of the process while `overlay_load_by_index()` inflates whichever of the six `GT2.OVL` overlays (`OVL0_RACE` through `OVL5_MOVIE`) the active game mode requires straight into `0x80010000`.

## Memory Map (`0x80010000..0x801FFF00`)

| Address Range (`usa/sim` `SCUS_944.88`) | Size | Owner | Role |
| --- | ---: | --- | --- |
| `0x80000000..0x8000FFFF` | `64` KiB | PlayStation BIOS | Kernel vectors, IRQ dispatch, memory card & CD-ROM BIOS state. |
| `0x80010000..0x8005D5FF` | `309.5` KiB | Active overlay (`BOOT` or `OVL0`–`OVL5`) | Overlaid code, `.rdata`, and `.data`. Size is `align16(sizeof(OVL0_RACE))` (`0x4D600` B on `usa/sim`). |
| `0x8005D600..0x800A8FFF` | `302.5` KiB | `RESIDENT` | Permanent kernel: `crt0`, overlay loader, gzip/LZSS, CD streaming, GTE car renderers, 24-voice SPU engine, view loops, memory card manager, `CRUNTIME.LIB`, and Sony PsyQ 4.6/4.7 libraries. |
| `0x800A9000..0x801C93AF` | `1,152.9` KiB | Active overlay `.bss` / `COMMON` + game state | Overlay-scoped working buffers, race context (`g_race_context`), menu arenas, and `g_race_block_base` persistent save/session state. |
| `0x801C93B0..0x801F1xxx` | `~160` KiB | `RESIDENT` `.sbss` / `.bss` / `COMMON` | Permanent kernel state (`g_display_vsync_state`, `g_card_manager_state`, `g_pad_ports_state`, `g_overlay_archive_table`, `g_global_text_table`, `g_cd_stream_state`, `g_sound_voice_state`). |
| `0x801Fxxxx..0x801FFF00` | Dynamic | Stack (grows down from `0x801FFF00`) | Guarded by `check_stack_heap_gap()` (`src/RESIDENT/runtime_hooks.c`). |
| `0x1F800000..0x1F8003FF` | `1` KiB | Scratchpad RAM (D-cache) | Shared zero-wait-state arena for the 8 GTE renderers, 6-level affine subdivision stack, Sutherland-Hodgman clipper, and per-tick physics workspaces. |

## The Eight Logical Programs (`47` Distinct Executables)

Each of the six discs carries `8` logical programs (`BOOT`, `RESIDENT`, and `OVL0_RACE`..`OVL5_MOVIE`) — `48` logical programs total, `47` distinct binaries because Europe's Disc 1 and Disc 2 ship an identical `OVL3_CARPREP.bin`:

| Program | Directory | Role | Routines (US Sim / US Arc / JP Sim / JP Arc / EU Sim / EU Arc) | Own Code Size |
| --- | --- | --- | --- | ---: |
| `BOOT` | `src/BOOT/` | Hardware init, splash logos, ISO-9660 & `GT2.VOL`/`GT2.OVL` indexing, initial state defaults | `47 / 47 / 47 / 47 / 47 / 47` | `7.3` KiB |
| `RESIDENT` | `src/RESIDENT/` + `src/lib/` | Permanent kernel, overlay switcher, streaming/inflate, GTE car renderers, 24-voice SPU engine, memory cards, `CRUNTIME.LIB`, PsyQ 4.6/4.7 | `843 / 842 / 843 / 842 / 843 / 843` (+ `173` lib) | `168.3`–`168.6` KiB |
| `OVL0_RACE` | `src/OVL0_RACE/` | 30/25 Hz vehicle physics, track collision, AI, HUD, replays, post-race results, track GTE renderers | `728 / 728 / 728 / 727 / 728 / 728` | `293.1`–`294.3` KiB |
| `OVL1_TITLE` | `src/OVL1_TITLE/` | Title screen, 15 s attract demos, key config, options, EU 5-language picker, autoload & GT1 import | `301 / 300 / 301 / 296 / 301 / 301` | `66.8`–`67.9` KiB |
| `OVL2_ARCADE` | `src/OVL2_ARCADE/` | Arcade 1P/2P/Time Trial menus, preview movies, records, unlockable Class S/Rally cars & Goodies | `347 / 347 / 347 / 347 / 347 / 347` | `89.2`–`89.9` KiB |
| `OVL3_CARPREP` | `src/OVL3_CARPREP/` | Arcade-to-race car/HSV color selection and opponent grid preparation (identical on EU Disc 1 & 2) | `16 / 16 / 16 / 16 / 16` (`5` distinct binaries) | `11.2` KiB |
| `OVL4_GTMENU` | `src/OVL4_GTMENU/` | Gran Turismo Mode map, dealerships, 100-car garage, 600-day used cars, tuning, 248 events, licenses | `314 / 314 / 311 / 311 / 314 / 314` | `73.4`–`74.4` KiB |
| `OVL5_MOVIE` | `src/OVL5_MOVIE/` | `"IS"`-framed 16/24-bit MDEC opening and ending movie streaming player | `55 / 55 / 55 / 55 / 55 / 55` | `5.3`–`5.4` KiB |

## Source Tree Overview

| Directory | `.c` | `.cpp` | `.s` | Other | Contents |
| --- | ---: | ---: | ---: | --- | --- |
| `src/BOOT/` | `20` | `2` | `0` | — | Bootloader, ISO-9660 reader, splash logo sequence, state defaults |
| `src/RESIDENT/` | `104` | `10` | `15` | `CRUNTIME.LST` | Resident kernel, `CRUNTIME.LIB` (`17` C units), GTE car renderers, 24-voice SPU engine, view loops |
| `src/OVL0_RACE/` | `47` | `10` | `4` | `3` `.h` | Race loops, vehicle physics, track geometry, AI, HUD, track/object GTE renderers |
| `src/OVL1_TITLE/` | `38` | `13` | `0` | `2` `.h` | Title screen, attract mode, options, memory card autoload, race setup builders |
| `src/OVL2_ARCADE/` | `30` | `2` | `0` | `1` `.h` | Arcade Mode menus, 1P/2P dispatch, records, Goodies |
| `src/OVL3_CARPREP/` | `2` | `0` | `0` | — | Arcade car/opponent selection bridge |
| `src/OVL4_GTMENU/` | `21` | `2` | `0` | `3` `.h` | GT Mode map, dealerships, garage, tuning, license center, event synthesizer |
| `src/OVL5_MOVIE/` | `3` | `1` | `0` | — | MDEC FMV playback loop and ring buffer |
| `src/lib/` | `23` | `0` | `40` | `8` `.lst`, `2` `.h` | Decompiled Sony PsyQ 4.6 / 4.7 Runtime Library modules (`63` code units) |
| `include/` | — | — | — | `251` `.h`, `1` `.inc` | Shared structs, capability macros (`gt2_config.h`, `gt2_units.h`, `gt2_timing.h`), hardware headers |

## Native GNU C++ 2.8.1 Polymorphic Hierarchy (`18` Game Classes)

Gran Turismo 2 compiles 40 C++ translation units with `-frtti -fno-exceptions`, organizing its 18 polymorphic game classes into two inheritance trees (alongside the 4 `libgcc2` RTTI runtime classes in `src/RESIDENT/rtti_cast.cpp`: `type_info`, `__user_type_info`, `__si_type_info`, `__class_type_info`):

- `ScreenViewLoop` (`src/RESIDENT/screen_view_loop.cpp`) — abstract base screen loop (`_vptr` at `+0x00`)
  - `psxViewLoop` (`src/RESIDENT/psx_view_loop.cpp`) — VSync hook registration, controller polling, display mode setup
    - `psxMovieLoop` (`src/OVL5_MOVIE/psx_movie_loop.cpp`) — MDEC video streaming view loop (inherits directly from `psxViewLoop` for custom 24-bit VRAM paging)
    - `psxViewLoopDoubleBuffer` (`src/RESIDENT/psx_view_loop_double_buffer.cpp`) — double-buffered `ViewOtPool` & `ViewPrimBuf` frame loop
      - `VendorBootLogo` (`src/BOOT/boot_logo_sequence.cpp`) — regional boot splash logo sequence
      - `RaceViewLoop` (`src/OVL0_RACE/race_menu_loop.cpp`) — 3D race/replay simulation & draw loop
        - `RaceDevelopment` (`src/OVL0_RACE/race_development.cpp`) — bare-metal developer race harness (unreachable in retail)
      - `QuickMenu` (`src/OVL0_RACE/quick_menu.cpp`, `quick_menu_stack.cpp`) — pre-race, pause, and post-race menu overlay
      - `PreQuickMenuIO` (`src/OVL0_RACE/quick_menu.cpp`) — pre-race I/O and transition view loop
      - `BaseMenu` (`src/OVL1_TITLE/base_menu.cpp`) — stacked page-controller menu engine for title screen, options, language select, and autoload
      - `ArcadeMenu` (`src/OVL2_ARCADE/arcade_menu.cpp`) — Arcade Mode car/course/class UI and 3D spinning car preview
      - `ArcadeRacingMenu` (`src/OVL2_ARCADE/arcade_racing_menu.cpp`) — Arcade Mode pre-race grid and course splash
      - `GTMenu` (`src/OVL4_GTMENU/gt_menu.cpp`) — GT Mode world map, garage, dealerships, and tuning UI
      - `GTLoadingMenu` (`src/OVL4_GTMENU/gt_menu.cpp`) — 13-frame GT Mode transition wipe
      - `GTBattleMenu` (`src/OVL4_GTMENU/gt_battle_menu.cpp`) — Event Synthesizer opponent builder
- `RaceMenuLoop` (`src/OVL0_RACE/race_menu_loop.cpp`) — GNU computed-`goto` (`&&label` / `goto *ptr`) state machine orchestrating pre-race -> race -> replay -> results -> retry (composing `RaceViewLoop`, `PreQuickMenuIO`, and `QuickMenu` as value members)
  - `ArcadeRaceLoop` (`src/OVL0_RACE/arcade_race_loop.cpp`)
  - `GranTurismoRaceLoop` (`src/OVL0_RACE/gran_turismo_race_loop.cpp`)

## Subsystem Guides (`docs/systems/`)

| Guide | Covers |
| --- | --- |
| [systems/boot-and-overlays.md](systems/boot-and-overlays.md) | `crt0` -> `BOOT` -> `RESIDENT` handoff, ISO-9660/`GT2.VOL` indexing, `setjmp`/`longjmp` overlay switching, 8 MiB devkit cache |
| [systems/streaming-and-compression.md](systems/streaming-and-compression.md) | Three-mode `inflateGzipStream`, stackful `$sp`-pivot coroutine decompression, `gtzip` LZSS, and asynchronous CD sector ring streaming |
| [systems/movie-playback.md](systems/movie-playback.md) | `OVL5_MOVIE` `"IS"`-framed MDEC decoder, DMA pipelining, 2/3-buffer VRAM layout, and PAL Arcade ring buffer split |
| [systems/view-loops-and-rendering.md](systems/view-loops-and-rendering.md) | 18-class C++ 2.8.1 hierarchy, `ViewOtPool`/`ViewPrimBuf` double buffering, `RaceMenuLoop` computed-`goto`, and the 8 COP2/GTE Scratchpad renderers |
| [systems/sound-and-sequencer.md](systems/sound-and-sequencer.md) | Direct SPU DMA4 engine, lock-byte 24-voice assembly pool, `SEQG` 16-track sequencer, reverb presets, and dual-voice `ENGN` synth |
| [systems/vehicle-dynamics.md](systems/vehicle-dynamics.md) | 30/25 Hz fixed-point physics pipeline, 15-step pedals, assists, turbo/Prius/CVT/AYC drivetrains, tire wear, combined slip, and suspension |
| [systems/track-collision-and-ai.md](systems/track-collision-and-ai.md) | GTE `NCLIP`/`MVMVA` road and swept-wall collision, massless time-scale car impacts, replays/ghosts, 7-line AI driver, and `dt` rubber-banding |
| [systems/career-and-menus.md](systems/career-and-menus.md) | `OVL1_TITLE`, `OVL4_GTMENU` world map, 100-car garage, 600-day used cars, tuning/Car Wash, 248 events, Event Synthesizer, and 6×10 licenses |
| [systems/arcade-and-carprep.md](systems/arcade-and-carprep.md) | `OVL2_ARCADE` 1P/2P/Time Trial flow, Class S & Rally unlocks, preview streaming, Goodies, and `OVL3_CARPREP` HSV color/grid builder |
| [systems/saves-and-memory-card.md](systems/saves-and-memory-card.md) | Memory card driver, verify-after-write bad-sector remapping, unified 32,416-byte `*GAME` saves, `*REPLAY` mini-FAT container, CRC-32, and GT1 import |
