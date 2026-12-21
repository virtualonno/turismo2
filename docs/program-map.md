# Program map and architecture

Gran Turismo 2 replaces Gran Turismo 1's five self-replacing BIOS `Exec` executables with a single permanent `RESIDENT` kernel (`pc0.._edata`, zero-padded on disc to the 2 KiB sector-aligned PS-X EXE envelope) anchored above a shared `0x80010000` overlay slot. At boot, the main PS-X executable loads `BOOT` into `0x80010000..pc0` and `RESIDENT` at `pc0.._edata`; once `BOOT` indexes `GT2.VOL` and `GT2.OVL`, `RESIDENT` stays loaded for the lifetime of the process while `overlay_load_by_index()` inflates whichever of the six `GT2.OVL` overlays (`OVL0_RACE` through `OVL5_MOVIE`) the active game mode requires into `0x80010000`.

## Memory map (`0x80010000..0x801FFF00`)

| Address range (`usa/sim` `SCUS_944.88`) | Size | Owner | Role |
| --- | ---: | --- | --- |
| `0x80000000..0x8000FFFF` | 64 KiB | PlayStation BIOS | Kernel vectors, IRQ dispatch, memory card & CD-ROM BIOS state. |
| `0x80010000..0x8005D5FF` | 309.5 KiB | Active overlay (`BOOT` or `OVL0`–`OVL5`) | Overlaid code, `.rdata`, and `.data`. Size is `align16(sizeof(OVL0_RACE))` (`0x4D600` B on `usa/sim`). |
| `0x8005D600..0x800A8D5B` | 301.8 KiB (`0x4B75C` B) | `RESIDENT` (live image to `_edata`) | Permanent kernel: `crt0`, overlay loader, gzip/LZSS, CD streaming, GTE car renderers, 24-voice SPU engine, view loops, memory card manager, `CRUNTIME.LIB`, and Sony PsyQ 4.6/4.7 libraries. On disc, `SCUS_944.88` appends 676 zero bytes (`0x800A8D5C..0x800A8FFF`) to pad the PS-X EXE body to a 2 KiB sector boundary (`0x800A9000`, `628,736` B file including the `0x800` B header). |
| `0x800A8D5C..0x801C93AF` | 1,153.6 KiB (1,181,268 B) | Active overlay `.bss` / `COMMON` + game state | Starts at linker symbol `_edata` (`0x800A8D5C`) and spans to `_fbss` (`0x801C93B0`); cleared on every overlay switch by `overlay_clear_edata_to_fbss()` (`src/RESIDENT/overlay_bss_clear.c`) and temporarily holds the ~290 KiB `GT2.OVL` CD staging buffer on retail 2 MiB consoles. Holds overlay-scoped working buffers, race context (`g_race_context`), menu arenas, and `g_race_block_base`. |
| `0x801C93B0..0x801F0D5F` | 158.4 KiB (162,224 B) | `RESIDENT` `.sbss` / `.bss` / `COMMON` | Permanent kernel state zeroed once in `crt0` (`g_display_vsync_state`, `g_card_manager_state`, `g_pad_ports_state`, `g_overlay_archive_table`, `g_global_text_table`, `g_cd_stream_state`, `g_sound_voice_state`). |
| `0x801F0D60..0x801FFF00` | ~60.7 KiB | CRT block heap & stack (grows down from `0x801FFF00`) | 0 B heap on 5 of 6 retail 2 MiB discs (3,680 B on `japan/arcade`), reserving 64 KiB of stack headroom guarded by `check_stack_heap_gap()` (`src/RESIDENT/runtime_hooks.c`); expands to ~6 MiB on 8 MiB devkits. |
| `0x1F800000..0x1F8003FF` | 1 KiB | Scratchpad RAM (D-cache) | Shared working RAM for the 8 GTE renderers, 6-level affine subdivision stack, Sutherland-Hodgman clipper, and per-tick physics state. |

### `RESIDENT` + `GT2.OVL` dynamic inflation and `longjmp` root dispatch

```mermaid
flowchart TD
    CRT0["crt0_resident_entry (src/RESIDENT/crt0.s at pc0 = 0x8005D600): zero RESIDENT BSS (_fbss.._end: 0x801C93B0..0x801F0D5F)"]
    BOOT["resident_main → boot_initialize_game (BOOT at 0x80010000..0x8005D5FF): ISO-9660 scan, GT2.VOL index, GT2.OVL table → g_overlay_archive_table"]
    ROOT["overlay_dispatch_entry (src/RESIDENT/overlay_dispatch.c): capture root setjmp(s_overlay_dispatch_context)"]
    SWITCH["overlay_switch_to_entry(mode, entry, args[0..3]): stash s_overlay_entry_args[4] → overlay_load_by_index"]
    SILENCE["spu_wait_for_voice_silence + call_voice_stop_all (keep SPU reverb, sys.ins, VSync, PAD, CARD, CD live)"]
    DEVKIT{"8 MiB devkit cache (g_overlay_archive_table.base != 0)?"}
    STAGE["Retail 2 MiB: cd_stream_seek_sector reads ~290 KiB GT2.OVL into _edata (0x800A8D5C)"]
    CACHED["Devkit 8 MiB: read GT2.OVL directly from upper RAM (0x80200000+)"]
    INFLATE["load_overlay_with_callback: inflate gzip -9 OVL0_RACE..OVL5_MOVIE into 0x80010000..pc0"]
    FLUSH["FlushCache (invalidate 4 KiB I-cache) → overlay_clear_edata_to_fbss: memset(_edata, 0, _fbss - _edata) = 1,181,268 B (erases staged GT2.OVL)"]
    LJMP["longjmp(s_overlay_dispatch_context, entry) → unwind stack to overlay_dispatch_entry → invoke new overlay entry(args[0..3])"]

    CRT0 --> BOOT --> ROOT --> SWITCH --> SILENCE --> DEVKIT
    DEVKIT -->|"No"| STAGE --> INFLATE
    DEVKIT -->|"Yes"| CACHED --> INFLATE
    INFLATE --> FLUSH --> LJMP
    LJMP -.->|"next mode switch"| SWITCH
```

## The eight logical programs (47 distinct executables)

Each of the six discs carries 8 logical programs (`BOOT`, `RESIDENT`, and `OVL0_RACE`..`OVL5_MOVIE`), totaling 48 logical programs and 47 distinct binaries because Europe's Disc 1 and Disc 2 ship an identical `OVL3_CARPREP.bin`:

| Program | Directory | Role | Routines (US Sim / US Arc / JP Sim / JP Arc / EU Sim / EU Arc) | Own code size |
| --- | --- | --- | --- | ---: |
| `BOOT` | `src/BOOT/` | Hardware init, splash logos, ISO-9660 & `GT2.VOL`/`GT2.OVL` indexing, initial state defaults | 47 / 47 / 47 / 47 / 47 / 47 | 7.3 KiB |
| `RESIDENT` | `src/RESIDENT/` + `src/lib/` | Permanent kernel, overlay switcher, streaming/inflate, GTE car renderers, 24-voice SPU engine, memory cards, `CRUNTIME.LIB`, PsyQ 4.6/4.7 | 843 / 842 / 843 / 842 / 843 / 843 (+ 173 lib) | 168.3–168.6 KiB |
| `OVL0_RACE` | `src/OVL0_RACE/` | 30/25 Hz vehicle physics, track collision, AI, HUD, replays, post-race results, track GTE renderers | 728 / 728 / 728 / 727 / 728 / 728 | 293.1–294.3 KiB |
| `OVL1_TITLE` | `src/OVL1_TITLE/` | Title screen, 15 s attract demos, key config, options, EU 5-language picker, autoload & GT1 import | 301 / 300 / 301 / 296 / 301 / 301 | 66.8–67.9 KiB |
| `OVL2_ARCADE` | `src/OVL2_ARCADE/` | Arcade 1P/2P/Time Trial menus, preview movies, records, unlockable Class S/Rally cars & Goodies | 347 / 347 / 347 / 347 / 347 / 347 | 89.2–89.9 KiB |
| `OVL3_CARPREP` | `src/OVL3_CARPREP/` | Arcade-to-race car/HSV color selection and opponent grid preparation (identical on EU Disc 1 & 2) | 16 / 16 / 16 / 16 / 16 (5 distinct binaries) | 11.2 KiB |
| `OVL4_GTMENU` | `src/OVL4_GTMENU/` | Gran Turismo Mode map, dealerships, 100-car garage, 600-day used cars, tuning, 248 events, licenses | 314 / 314 / 311 / 311 / 314 / 314 | 73.4–74.4 KiB |
| `OVL5_MOVIE` | `src/OVL5_MOVIE/` | `"IS"`-framed 16/24-bit MDEC opening and ending movie streaming player | 55 / 55 / 55 / 55 / 55 / 55 | 5.3–5.4 KiB |

## Source tree overview

| Directory | `.c` | `.cpp` | `.s` | Other | Contents |
| --- | ---: | ---: | ---: | --- | --- |
| `src/BOOT/` | 20 | 2 | 0 | - | Bootloader, ISO-9660 reader, splash logo sequence, state defaults |
| `src/RESIDENT/` | 104 | 10 | 15 | `CRUNTIME.LST` | Resident kernel, `CRUNTIME.LIB` (17 C units), GTE car renderers, 24-voice SPU engine, view loops |
| `src/OVL0_RACE/` | 47 | 10 | 4 | 3 `.h` | Race loops, vehicle physics, track geometry, AI, HUD, track/object GTE renderers |
| `src/OVL1_TITLE/` | 38 | 13 | 0 | 2 `.h` | Title screen, attract mode, options, memory card autoload, race setup builders |
| `src/OVL2_ARCADE/` | 30 | 2 | 0 | 1 `.h` | Arcade Mode menus, 1P/2P dispatch, records, Goodies |
| `src/OVL3_CARPREP/` | 2 | 0 | 0 | - | Arcade car/opponent selection bridge |
| `src/OVL4_GTMENU/` | 21 | 2 | 0 | 3 `.h` | GT Mode map, dealerships, garage, tuning, license center, event synthesizer |
| `src/OVL5_MOVIE/` | 3 | 1 | 0 | - | MDEC FMV playback loop and ring buffer |
| `src/lib/` | 23 | 0 | 40 | 8 `.lst`, 2 `.h` | Decompiled Sony PsyQ 4.6 and 4.7 Runtime Library modules (63 code units) |
| `include/` | - | - | - | `.h`, `.inc` | Shared structs, build-feature headers (`gt2_config.h`, `gt2_units.h`, `gt2_timing.h`), hardware headers |

## Native GNU C++ 2.8.1 polymorphic hierarchy (18 game classes)

Gran Turismo 2 compiles 40 C++ translation units with `-frtti -fno-exceptions`, organizing its 18 polymorphic game classes into two inheritance trees (alongside the 4 `libgcc2` RTTI runtime classes in `src/RESIDENT/rtti_cast.cpp`: `type_info`, `__user_type_info`, `__si_type_info`, `__class_type_info`):

- `ScreenViewLoop` (`src/RESIDENT/screen_view_loop.cpp`): abstract base screen loop (`_vptr` at `+0x00`)
  - `psxViewLoop` (`src/RESIDENT/psx_view_loop.cpp`): VSync hook registration, controller polling, display mode setup
    - `psxMovieLoop` (`src/OVL5_MOVIE/psx_movie_loop.cpp`): MDEC video streaming view loop (inherits directly from `psxViewLoop` for custom 24-bit VRAM paging)
    - `psxViewLoopDoubleBuffer` (`src/RESIDENT/psx_view_loop_double_buffer.cpp`): double-buffered `ViewOtPool` & `ViewPrimBuf` frame loop
      - `VendorBootLogo` (`src/BOOT/boot_logo_sequence.cpp`): regional boot splash logo sequence
      - `RaceViewLoop` (`src/OVL0_RACE/race_menu_loop.cpp`): 3D race/replay simulation & draw loop
        - `RaceDevelopment` (`src/OVL0_RACE/race_development.cpp`): bare-metal developer race harness (unreachable in retail)
      - `QuickMenu` (`src/OVL0_RACE/quick_menu.cpp`, `quick_menu_stack.cpp`): pre-race, pause, and post-race menu overlay
      - `PreQuickMenuIO` (`src/OVL0_RACE/quick_menu.cpp`): pre-race I/O and transition view loop
      - `BaseMenu` (`src/OVL1_TITLE/base_menu.cpp`): stacked page-controller menu engine for title screen, options, language select, and autoload
      - `ArcadeMenu` (`src/OVL2_ARCADE/arcade_menu.cpp`): Arcade Mode car/course/class UI and 3D spinning car preview
      - `ArcadeRacingMenu` (`src/OVL2_ARCADE/arcade_racing_menu.cpp`): Arcade Mode pre-race grid and course splash
      - `GTMenu` (`src/OVL4_GTMENU/gt_menu.cpp`): GT Mode world map, garage, dealerships, and tuning UI
      - `GTLoadingMenu` (`src/OVL4_GTMENU/gt_menu.cpp`): 13-frame GT Mode transition wipe
      - `GTBattleMenu` (`src/OVL4_GTMENU/gt_battle_menu.cpp`): Event Synthesizer opponent builder
- `RaceMenuLoop` (`src/OVL0_RACE/race_menu_loop.cpp`): GNU computed-`goto` (`&&label` / `goto *ptr`) state machine driving pre-race -> race -> replay -> results -> retry (composing `RaceViewLoop`, `PreQuickMenuIO`, and `QuickMenu` as value members)
  - `ArcadeRaceLoop` (`src/OVL0_RACE/arcade_race_loop.cpp`)
  - `GranTurismoRaceLoop` (`src/OVL0_RACE/gran_turismo_race_loop.cpp`)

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
