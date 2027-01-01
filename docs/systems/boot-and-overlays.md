# Boot sequence, resident kernel, and overlay switching

Every Gran Turismo 2 retail disc boots a single PlayStation executable (`t_addr = 0x80010000`,
`gp0 = 0`, `$sp = 0x801FFF00`, `TCB = 4`, `EVENT = 10`) that packs the one-shot `BOOT` program at
`0x80010000..pc0` ahead of the permanent `RESIDENT` kernel at `pc0.._edata`. On every disc,
`pc0 - 0x80010000 == align16(sizeof(OVL0_RACE))`, reserving an overlay slot sized for the largest
runtime overlay (`OVL0_RACE`).

## 2 MiB main RAM budget (`0x80010000..0x801FFF00`)

| Region | Bounds (`usa/sim` `SCUS_944.88`) | Size | Lifetime | Role |
| --- | --- | ---: | --- | --- |
| PlayStation BIOS | `0x80000000..0x8000FFFF` | 64.0 KiB | Permanent | Kernel vectors, IRQ dispatch, memory card and CD-ROM BIOS state. |
| Overlay slot | `0x80010000..0x8005D5FF` | 309.5 KiB | Replaced per switch | Initially holds `BOOT`; overwritten at runtime by `OVL0_RACE`..`OVL5_MOVIE`. |
| `RESIDENT` kernel | `0x8005D600..0x800A8D5B` | 301.8 KiB | Permanent | `crt0`, overlay dispatcher, gzip/LZSS, CD stream VM, GTE car renderers, 24-voice SPU engine, C++ view loops, memory cards, `CRUNTIME.LIB`, Sony Runtime Library 4.6/4.7. |
| Shared overlay BSS scratch | `0x800A8D5C..0x801C93AF` | 1,153.6 KiB | Cleared per switch | `.sbss`/`.bss` of whichever overlay is active; temporarily stages ~290 KiB `GT2.OVL` on retail 2 MiB consoles. |
| `RESIDENT` persistent BSS | `0x801C93B0..0x801F0D5F` | 158.4 KiB | Zeroed once in `crt0` | Survives all overlay switches (`g_volume_directory`, `g_overlay_archive_table`, `g_cd_stream_state`, `g_sound_voice_state`, `g_game_state`, `g_display_vsync_state`, `g_card_manager_state`, `g_pad_ports_state`). |
| CRT block heap and stack | `0x801F0D60..0x801FFF00` | 60.7 KiB | Permanent | 0 B heap on 5 of 6 retail 2 MiB discs (3,680 B on `japan/arcade`), reserving 64 KiB stack headroom below `0x801FFF00`; expands to ~6 MiB on 8 MiB devkits. |
| Scratchpad RAM (D-cache) | `0x1F800000..0x1F8003FF` | 1.0 KiB | Per-call scratch | Shared workspace for the 8 GTE renderers, subdivision/clipper stack, dyno builder, and per-tick physics state. |

Across the six retail discs, the raw `BOOT` prefix ranges from `139,824 B` (`europe/arcade`) to
`151,860 B` (`japan/sim`), while the `pc0`, `_edata`, and `_fbss` section boundaries shift per
build to match the 16-byte-aligned `OVL0_RACE` image size (see the six-build boundary table and RAM map plate in
[program-map.md](../program-map.md) and exact binary digests in
[build-identities.md](../build-identities.md)).

## Startup flow (`crt0_resident_entry()` -> `BOOT` -> `resident_main()`)

```mermaid
flowchart TD
    CRT["crt0_resident_entry (pc0): save BIOS regs, clear _fbss.._end"] --> HEAP["crt_init_heap_and_hardware: crt_init_heap + boot_init_hardware"]
    HEAP --> HW["ResetCallback, 4 VBlanks, CdInit, spu_init_hardware, InitCARD/StartCARD, PadInitDirect, gpu_reset, DecDCTReset, InitGeom, RCnt2"]
    HW --> MAIN["resident_main: __main() global C++ ctors -> boot_initialize_game()"]
    MAIN --> LOGO["VendorBootLogo: regional splash logos staged in 768 KiB g_boot_volume_work_entries"]
    LOGO --> DISC["boot_init_disc_file_index + boot_load_volume_directory + boot_load_gt2_overlay"]
    DISC --> SND["Load /sound/sys.ins + boot_game_state_defaults"]
    SND --> ROOT["overlay_dispatch_entry: setjmp(s_overlay_dispatch_context)"]
    ROOT -->|"GT2_DISC_ARCADE"| OVL5["OVL5_MOVIE (slot 5: Opening FMV)"]
    ROOT -->|"GT2_DISC_GT_MODE"| OVL1["OVL1_TITLE (slot 1: Title Menu)"]
```

1. **Startup prologue (`src/RESIDENT/crt0.s`):** `crt0_resident_entry()` saves `argc`/`argv` and
   callee-saved BIOS registers, zeroes `RESIDENT`'s persistent BSS (`_fbss.._end`) backwards in
   32-bit words, and invokes `crt_init_heap_and_hardware()` (`src/RESIDENT/crt/crt_init.c`).
2. **Heap and hardware bring-up (`src/RESIDENT/memory/hp_init.c`, `src/BOOT/boot_hardware.c`):**
   `crt_init_heap()` bounds the CRT block heap between 16-byte-aligned `_end` and
   `($sp & ~15) - 65536`. `boot_init_hardware()` zeroes `BOOT`'s own BSS with
   `overlay_clear_edata_to_fbss()`, calls `ResetCallback()`, blanks display output for 4 VBlanks
   (`boot_wait_for_vsync_count_four()`), and initializes CD (`CdInit()`), SPU (`spu_init_hardware`),
   memory cards (`InitCARD()`, `StartCARD()`, `_bu_init()`), controllers (`PadInitDirect()` pointing
   into `g_pad_ports_state`), GPU (`gpu_reset()`), MDEC (`DecDCTReset()`), GTE (`InitGeom()`), and
   Root Counter 2 (`boot_init_tick_counter()`, seeding `g_race_tick_offset` by XORing `RCNT0..3` at
   `0x1F801100..0x1F801130`).
3. **Boot splash and resident initialization (`src/RESIDENT/resident_main.c`,
   `src/BOOT/boot_logo_sequence.cpp`):** `resident_main()` invokes global C++ constructors from
   `g_runtime_ctor_list` via `__main()` (`src/RESIDENT/runtime_ctors.c`), then calls
   `boot_initialize_game()` to start display VSync, sound/reverb, CD streaming, pad polling,
   memory card polling, and Kanji ROM lookup (`Krom2RawAdd()`). `VendorBootLogo` unpacks and
   displays the regional splash logos (`notice.tim`/`notice_eu.tim`, `logo-scea`/`scei`/`scee`,
   `logo-pdi.tim`, clamping lower-half upload height to 255 under `GT2_CLAMP_LOGO_HEIGHT` so row
   511 CLUTs are untouched) while staging into the 768 KiB `BOOT` scratch buffer
   `g_boot_volume_work_entries`. After indexing the disc, loading `/sound/sys.ins`, and writing
   default game state (`src/BOOT/boot_game_state_defaults.c`), `resident_main()` enters
   `overlay_dispatch_entry()` to capture the root `setjmp` frame and jump via
   `overlay_switch_to_default_entry()` into `OVL5_MOVIE` (Arcade discs) or `OVL1_TITLE` (GT Mode
   discs).

## Custom ISO-9660 scanner and `GT2.VOL` / `GT2.OVL` indexing

Gran Turismo 2 never links Sony Runtime Library `CdSearchFile`. `BOOT` embeds its own ISO-9660 reader
(`src/BOOT/boot_iso_*.c`, `src/BOOT/boot_disc_index.c`) layered on `cd_stream_seek_sector`
(`src/RESIDENT/cd/cd_stream_seek.c`, falling through into `cd_stream_seek_bytes()`):

- `boot_init_disc_file_index()` scans ISO-9660 volume descriptors from LBA 16 and records the disc
  LBAs of `gt2.vol` (`g_volume_base_lba`), `music.dat` (`cd_stream_set_track_table()`), and
  `stream.dat` (`g_movie_base_lba`).
- `boot_load_volume_directory()` (`src/BOOT/boot_volume_directory.c`) reads `GT2.VOL`'s
  `"GTFS    "` header and packed offset table into `RESIDENT`'s `g_volume_directory` (40 KiB on
  `japan/arcade`, 48 KiB on the five later discs, holding 9,987 to 11,581 packed offsets), builds
  the temporary 768 KiB `BootEntry` filename tree inside `g_boot_volume_work_entries`, resolves
  every path in `g_archive_paths[]` (`src/RESIDENT/cd/volume_paths.cpp`) into
  `g_volume_file_indices[]`, and populates sorted lookup tables for `/carobj`, `/carlogo`,
  `/carwheel`, `/engine`, `/crsmap`, and `/.crsinfo` (`src/BOOT/boot_vehicle_resource_indices.c`,
  `src/BOOT/boot_course_resources.c`) before abandoning the filename tree when `BOOT` is overwritten.
- `boot_load_gt2_overlay()` (`src/BOOT/boot_overlay_loader.c`) locates `gt2.ovl`
  (`g_overlay_archive_sector`, `g_overlay_archive_size`) and calls `heap_alloc_best_fit(size)`. On
  retail 2 MiB consoles, allocation returns `NULL` and only the 48-byte directory
  (`6 × { offset, size }`) is stored in `g_overlay_archive_table`. On 8 MiB PlayStation development
  units (`0x80200000+`), the entire ~290 KiB `GT2.OVL` remains resident in upper heap RAM.

## Runtime overlay switching

1. `overlay_switch_to_entry(mode, entry, ...)` saves up to 4 variadic arguments after `entry` into
   `RESIDENT` BSS `s_overlay_entry_args[4]` and calls `overlay_load_by_index(mode)` for slot 0..5.
2. `overlay_load_by_index_body()` (entered via `overlay_load_by_index`) silences and resets all 24 SPU voices (`spu_wait_for_voice_silence()`
   and `call_voice_stop_all()`) while keeping SPU hardware, reverb, `/sound/sys.ins`, VSync hooks, PAD,
   CARD, and CD driver state alive.
3. On 8 MiB devkits, `load_overlay_with_callback()` inflates the selected `gzip -9` stream directly
   from extended RAM into `0x80010000`. On retail 2 MiB consoles, `cd_stream_seek_sector` first
   reads the full ~285–290 KiB `GT2.OVL` synchronously into `_edata` (the base of the 1.18 MiB
   overlay BSS scratch area) before inflating the slot into `0x80010000`.
4. `FlushCache()` (BIOS `A(44h)`) invalidates the R3000A's 4 KiB I-cache, and
   `overlay_clear_edata_to_fbss()` executes `memset(_edata, 0, _fbss - _edata)` to zero the
   incoming overlay's `.sbss`/`.bss` while erasing the staged `GT2.OVL` copy.
5. `longjmp(s_overlay_dispatch_context, entry)` unwinds the stack to `overlay_dispatch_entry()` in
   `resident_main()` and invokes the new overlay's entry point with `s_overlay_entry_args[0..3]`.

### Constructed worked trace: `OVL3_CARPREP` to `OVL0_RACE` (`usa/sim`)

At the end of `carprep_setup.c`, `OVL3_CARPREP` launches a live race by calling
`overlay_switch_to_entry(0, race_session_overlay_entry, 0)` on `usa/sim` (`SCUS_944.88`, retail
2 MiB console with `g_overlay_archive_table.base == NULL`):

| Phase | Concrete action in `overlay_dispatch.c` | State transition |
| --- | --- | --- |
| Argument capture | Stores `s_overlay_entry_args[0] = 0` (and reads 3 trailing stack slots) in `RESIDENT` BSS | **Preserved** across the upcoming BSS wipe and stack unwind |
| Voice shutdown | `spu_wait_for_voice_silence()` polls all 24 `SPU_REGS->v[i].envx` to `0`, then `call_voice_stop_all()` zeroes volumes, sets `KOFF`, and clears voice handles | **Silenced:** all 24 SPU voices; **Preserved:** SPU master/reverb, `/sound/sys.ins` ADPCM, VSync hook list, PAD, CARD, CD driver, and `RESIDENT` BSS (`0x801C93B0..0x801F0D5F`, including `g_game_state` and the 448 B physics specs just written by `OVL3_CARPREP`) |
| Stage & inflate | `cd_stream_seek_sector(_edata, g_overlay_archive_sector, 289752)` reads `GT2.OVL` into `0x800A8D5C`; `load_overlay_with_callback(_edata + 0x30, 0x80010000)` inflates slot 0 (`144,709 B` compressed -> `316,920 B` raw `OVL0_RACE.bin`) | **Overwritten:** `0x80010000..0x8005D5F7` (`OVL3_CARPREP`'s `11,500 B` image is completely replaced by `OVL0_RACE`) |
| Cache & BSS wipe | `FlushCache()` invalidates the 4 KiB I-cache; `overlay_clear_edata_to_fbss()` zeroes `0x800A8D5C..0x801C93AF` (`1,181,268 B`) | **Cleared:** `OVL3_CARPREP`'s 800 KiB `s_carprep_work_buffer`, the temporary `289,752 B` `GT2.OVL` staging copy, and `OVL0_RACE`'s incoming `.sbss`/`.bss` (`g_race_context`) |
| Root unwind | `longjmp(s_overlay_dispatch_context, race_session_overlay_entry)` restores `$sp` to `overlay_dispatch_entry()` in `RESIDENT` (`0x8005D600..`) | **Resumed:** `overlay_dispatch_entry()` receives non-zero `entry` (`0x80011f64`, the `race_session_overlay_entry` symbol in `OVL0_RACE`) and transfers control to it with argument `0` on a clean stack frame |

To let all six overlays link cleanly against `RESIDENT`'s Sony SDK and `CRUNTIME.LIB` routines
without duplicating code, `src/RESIDENT/overlay_exports.s` exports 81 `xref` symbols in retail link
order via the exported resident base-symbol tables.

Proof: `src/RESIDENT/crt0.s`, `src/RESIDENT/crt/crt_init.c`, `src/RESIDENT/memory/hp_init.c`, `src/RESIDENT/resident_main.c`, `src/RESIDENT/boot/overlay_dispatch.c`, `src/RESIDENT/boot/overlay_bss_clear.c`, `src/RESIDENT/overlay_exports.s`, `src/BOOT/boot_hardware.c`, `src/BOOT/boot_logo_sequence.cpp`, `src/BOOT/boot_volume_directory.c`, `src/BOOT/boot_overlay_loader.c`, `src/BOOT/boot_game_state_defaults.c`.
