# Boot Sequence, Resident Kernel, and Overlay Switching

Every Gran Turismo 2 retail disc boots a single PlayStation executable (`t_addr = 0x80010000`, `gp0 = 0`, `$sp = 0x801FFF00`, `TCB = 4`, `EVENT = 10`) that packs the one-shot `BOOT` program at `0x80010000..pc0` ahead of the permanent `RESIDENT` kernel at `pc0.._edata`. On every disc, `pc0 - 0x80010000 == align16(sizeof(OVL0_RACE))`, reserving an overlay slot sized for the largest runtime overlay (`OVL0_RACE`).

## 2 MiB Main RAM Layout (`0x80010000..0x801FFF00`)

| Region | Bounds (`usa/sim` `SCUS_944.88`) | Lifetime | Role |
| --- | --- | --- | --- |
| Overlay slot | `0x80010000..0x8005D5FF` (`0x4D600` B) | Replaced per overlay switch | Initially holds `BOOT`; overwritten at runtime by `OVL0_RACE`..`OVL5_MOVIE`. |
| `RESIDENT` kernel | `0x8005D600..0x800A8D5B` (`0x4B75C` B) | Permanent | `crt0`, overlay dispatcher, gzip/LZSS, CD stream VM, GTE car renderers, 24-voice SPU engine, C++ view loops, memory cards, `CRUNTIME.LIB`, PsyQ 4.6/4.7. |
| Shared overlay BSS scratch | `0x800A8D5C..0x801C93AF` (`1,181,268` B) | Cleared on every overlay switch | `.sbss`/`.bss` of whichever overlay is loaded; also used as the temporary `GT2.OVL` CD staging buffer on retail 2 MiB consoles. |
| `RESIDENT` persistent BSS | `0x801C93B0..0x801F0D5F` (`162,224` B) | Zeroed once in `crt0` | Survives all overlay switches (`g_volume_directory`, `g_overlay_archive_table`, `g_cd_stream_state`, `g_sound_voice_state`, `g_game_state`, `g_display_vsync_state`, `g_card_manager_state`, `g_pad_ports_state`). |
| CRT block heap & stack | `0x801F0D60..0x801FFF00` | Permanent | `0` B heap on 5 of 6 retail 2 MiB discs (`3,680` B on `japan/arcade`), reserving 64 KiB of stack headroom below `0x801FFF00`; expands to ~6 MiB on 8 MiB devkits. |

## Startup Flow (`crt0_resident_entry` -> `BOOT` -> `resident_main`)

1. **`crt0_resident_entry` (`src/RESIDENT/crt0.s` at `pc0`):** Saves `argc`/`argv` and callee-saved BIOS registers, zeroes `RESIDENT`'s persistent BSS (`_fbss.._end`) backwards in 32-bit words, and invokes `crt_init_heap_and_hardware()` (`src/RESIDENT/crt_init.c`).
2. **Heap & hardware bring-up (`src/RESIDENT/hp_init.c`, `src/BOOT/boot_hardware.c`):**
   - `crt_init_heap()` initializes the block heap between `align16(_end)` and `($sp & ~15) - 0x10000`.
   - `boot_init_hardware()` zeroes `BOOT`'s own BSS (`overlay_clear_edata_to_fbss()`), calls `ResetCallback`, blanks display output for 4 VBlanks (`boot_wait_for_vsync_count_four()`), initializes CD (`CdInit`), SPU (`spu_init_hardware`), memory cards (`InitCARD`, `StartCARD`, `_bu_init`), controllers (`PadInitDirect` pointing into `g_pad_ports_state`), GPU (`gpu_reset`), MDEC (`DecDCTReset`), GTE (`InitGeom`), and Root Counter 2 (`boot_init_tick_counter()`, seeding `g_race_tick_offset` by XORing `RCNT0..3` at `0x1F801100..0x1F801130`).
3. **`resident_main()` (`src/RESIDENT/resident_main.c`):**
   - Runs global C++ constructors from `g_runtime_ctor_list` via `__main()` (`src/RESIDENT/runtime_ctors.c`).
   - Calls `boot_initialize_game()` (`src/BOOT/boot_logo_sequence.cpp`), which starts display, sound, reverb, CD streaming, pad polling, memory card manager, and Kanji ROM lookup (`Krom2RawAdd`); renders the regional splash logos (`VendorBootLogo`, staging into the 768 KiB `BOOT` scratch buffer `g_boot_volume_work_entries`); indexes the disc; loads `/sound/sys.ins`; and resets default game state (`src/BOOT/boot_game_state_defaults.c`).
   - Calls `overlay_dispatch_entry()` to establish the root `setjmp` frame, then launches the initial overlay via `overlay_switch_to_default_entry()`: **`OVL5_MOVIE` (slot 5, Opening FMV)** on Arcade discs, or **`OVL1_TITLE` (slot 1, Title Menu)** on Simulation / GT Mode discs.

## Custom ISO-9660 Scanner and `GT2.VOL` / `GT2.OVL` Indexing

Gran Turismo 2 never links PsyQ `CdSearchFile`. `BOOT` embeds a self-contained ISO-9660 reader (`src/BOOT/boot_iso_*.c`, `src/BOOT/boot_disc_index.cpp`) backed by `cd_stream_seek_sector` (`src/RESIDENT/cd_stream_seek.c`, falling through to `cd_stream_seek_bytes()`):

- **`boot_init_disc_file_index("/")`:** Scans volume descriptors from LBA 16 and records the disc LBAs of `gt2.vol` (`g_volume_base_lba`), `music.dat` (`cd_stream_set_track_table`), and `stream.dat` (`g_movie_base_lba`).
- **`boot_load_volume_directory()` (`src/BOOT/boot_volume_directory.c`):** Reads `GT2.VOL`'s `"GTFS    "` header and offset table into `RESIDENT`'s `g_volume_directory` (`40` KiB on `japan/arcade`, `48` KiB on the other five discs, holding `9,987` to `11,581` packed file offsets), parses the temporary 768 KiB `BootEntry` filename tree in `g_boot_volume_work_entries`, resolves every entry in `g_archive_paths[]` (`src/RESIDENT/volume_paths.cpp`) into `g_volume_file_indices[]`, and builds compact lookup tables for `/carobj`, `/carlogo`, `/carwheel`, `/engine`, `/crsmap`, and `/.crsinfo` (`src/BOOT/boot_vehicle_resource_indices.c`, `src/BOOT/boot_course_resources.c`) before discarding the filename tree when `BOOT` exits.
- **`boot_load_gt2_overlay()` (`src/BOOT/boot_overlay_loader.c`):** Locates `gt2.ovl` (`g_overlay_archive_sector`, `g_overlay_archive_size`) and calls `heap_alloc_best_fit(size)`. On **retail 2 MiB consoles**, allocation returns `NULL`, so only the 48-byte directory (`6 × { offset, size }`) is copied into `g_overlay_archive_table`. On **8 MiB development units**, the entire ~290 KiB `GT2.OVL` stays cached in upper heap RAM.

## Runtime Overlay Switching (`src/RESIDENT/overlay_dispatch.c`)

1. **`overlay_switch_to_entry(mode, entry, ...)`** copies up to 4 variadic arguments following `entry` into `RESIDENT` BSS `s_overlay_entry_args[4]` and passes overlay slot `mode` (`0..5`) to `overlay_load_by_index(mode)`.
2. **`overlay_load_by_index()`** silences and resets all 24 SPU voices (`spu_wait_for_voice_silence()` + `voice_stop_all()`) while keeping SPU hardware, reverb, `/sound/sys.ins`, VSync hooks, PAD, CARD, and the CD driver live.
3. **Stage and inflate into `0x80010000`:**
   - On 8 MiB devkits, inflates directly from heap-cached `GT2.OVL`.
   - On retail 2 MiB consoles, reads the entire ~285–290 KiB `GT2.OVL` synchronously into `_edata` (the start of the ~1.18 MiB shared overlay BSS scratch region) via `cd_stream_seek_sector`, then inflates the selected `gzip -9` slot straight into `0x80010000` via `load_overlay_with_callback()`.
4. **Cache flush and BSS wipe:** Calls `FlushCache` (BIOS `A(44h)`) to invalidate the R3000A's 4 KiB I-cache, then calls `overlay_clear_edata_to_fbss()` (`memset(_edata, 0, _fbss - _edata)`), which simultaneously zeroes the incoming overlay's BSS and erases the staged `GT2.OVL` buffer.
5. **Stack unwind:** `longjmp(s_overlay_dispatch_context, entry)` returns to the root stack frame inside `resident_main()` and invokes the new overlay's entry point with `s_overlay_entry_args[0..3]`.

To let all six overlays link cleanly against `RESIDENT`'s Sony SDK and runtime symbols without code duplication, `src/RESIDENT/overlay_exports.s` anchors 81 `xref` exports in retail extraction order.
