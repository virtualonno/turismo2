# Memory architecture, CRUNTIME heap, and packed databases

Because PlayStation retail consoles provide exactly 2,048 KiB of main RAM (`0x80000000..0x801FFFFF`)
with no hardware MMU or virtual memory, Gran Turismo 2 eschews dynamic `malloc`-style fragmentation
in gameplay and instead partitions RAM into four deterministic tiers: a static overlay BSS arena
wiped on every mode change, a persistent `RESIDENT` BSS pool, a `CRUNTIME.LIB` best-fit block heap
used only when extra devkit RAM is present, and the 1 KiB Scratchpad data cache.

## Four-tier memory ownership model

| Tier | Address window (`usa/sim`) | Reset lifetime | Primary consumers |
| --- | --- | --- | --- |
| Overlay scratch BSS (`_edata.._fbss`) | `0x800A8D5C..0x801C93AF` (1,181,268 B) | Zeroed on every overlay switch (`overlay_clear_edata_to_fbss()`) | `g_race_context` (course packs, 6 car models, 224 KiB prim buffer, 68 KiB OT), `g_gtmenu_car_data_buffer` (800 KiB), `g_gtmenu_shared_arena` (181 KiB), `g_movie_ring_mem` (563–567 KiB), `g_boot_volume_work_entries` (768 KiB) |
| Persistent `RESIDENT` BSS (`_fbss.._end`) | `0x801C93B0..0x801F0D5F` (162,224 B) | Zeroed once at boot (`crt0_resident_entry()`) | `g_game_state` / `g_race_block_base`, `g_volume_directory` (40–48 KiB), `g_cd_stream_state`, `g_sound_voice_state`, `g_card_manager_state`, `g_pad_ports_state`, `g_overlay_archive_table` |
| `CRUNTIME.LIB` block heap & stack | `0x801F0D60..0x801FFF00` (~60.7 KiB) | Initialized once in `crt_init_heap()` | 64 KiB stack guard (`g_heap_safety_margin_bytes = 65536`); 0 B heap on 5 retail discs (3,680 B on `japan/arcade`); ~6 MiB heap on 8 MiB devkits for `GT2.OVL` caching |
| Scratchpad RAM (D-cache) | `0x1F800000..0x1F8003FF` (1,024 B) | Transient per routine / pass | 8 COP2/GTE renderers, 6-level affine subdivision stack / 14-node `ClipBuffer`, per-tick physics `car->step` and suspension forces, `gtmenu_init_car_entry()` dyno workspace |

## `CRUNTIME.LIB` best-fit block heap and stack guard

The 17-unit `CRUNTIME.LIB` archive (`src/RESIDENT/CRUNTIME.LST`, witnessing GCC 2.95.2 codegen and
reproduced via SN Systems' pinned Win32 PsyQ 4.6 `CC1PSX.EXE`) implements a doubly-linked 16-byte-aligned block allocator over 16-byte `HeapBlock` headers
(`{ next, prev, size, flag }`):

- **Initialization (`src/RESIDENT/memory/hp_init.c`):** `crt_init_heap()` aligns `_end` up to 16 bytes
  (`heap_start = ((int)(_end + 15) & -16) | 0x80000000`) and reserves
  `g_heap_safety_margin_bytes = 65536` below `g_crt_saved_sp` (`0x801FFF00`). When
  `heap_start >= heap_end` (as on five of the six retail 2 MiB builds), `initBlockHeap()` receives
  `size = 0`.
- **Allocation (`src/RESIDENT/memory/hp_alloc.c`, `hp_split.c`):** `heap_alloc_best_fit(size)` rounds
  `size` up to a 16-byte multiple, scans `heapFirstBlock` for the smallest free block with
  `block->size >= size` (strict `<`, breaking ties in favor of the earlier block), calls
  `heap_split_block()` whenever `blk->size >= size + 32` (requiring room for a 16-byte tail header
  plus at least 16 bytes of free payload), marks `best->flag = 1`, and returns `best + 1`.
- **Freeing and latent coalescing bug (`src/RESIDENT/memory/hp_free.c`, `hp_merge.c`):** `heap_free()`
  walks forward across contiguous free blocks, then attempts to merge backward by calling
  `heap_merge_next(block)` while `block->prev` is free without advancing `block = neighbor`. On any
  freed block preceded by a free neighbor, that loop absorbs trailing blocks and spins indefinitely
  (see [compiler archaeology](../findings/compiler-archaeology-and-abi.md#free-list-coalescing-bug-in-cruntime-heap_free)).
- **Stack-overflow guard (`src/RESIDENT/render/resident_font_and_math.c`):** `check_stack_heap_gap()`
  reads live `$sp` via `PSX_READ_SP(stack)` and compares `stack - (heapFirstBlock + heapTotalBytes)`.
  If negative, it logs `"Stack Overflow (%d bytes)"` along with heap top, heap end, and stack
  addresses via `printf()`.

## `CRUNTIME.LIB` string/format routines and `libgcc2` runtime

Alongside the heap, `CRUNTIME.LIB` supplies `memset()`, `strcpy()`, `crt_memcpy()`, `crt_memcmp()`,
`crt_strcmp()`, `crt_strncasecmp()`, `crt_strncpy_no_pad()`, `crt_strlen()`, `crt_strcat()`,
`crt_abs()`, and callback-driven formatting (`formatToCallback()` in `src/RESIDENT/crt/crt_fmt.c`,
`crt_vsprintf()` in `src/RESIDENT/crt/crt_vspr.c`, `crt_sprintf_gtos_alias` in `crt_sprt.c`). Note
that `memset()` (`src/RESIDENT/crt/crt_init.c`) uses `PSX_SWR_MEM` / `PSX_SWL_SPAN` for unaligned head
and tail bytes and returns the word-aligned advanced destination pointer on unaligned calls of
4+ bytes.

Six units under the `libgcc` recipe (`src/RESIDENT/runtime_ctors.c`, `runtime_dtors.c`,
`rtti_cast.cpp`, `builtin_delete.c`, `libgcc_division.c`, `libgcc_clz.c`) supply C++ constructor
iteration (`__main()`), `__builtin_delete()` forwarding to `heap_free()`, GCC 2.8.1 RTTI
(`__rtti_user()`, `__rtti_si()`, `__rtti_class()`), and software 64-bit signed division
(`__divdi3()` backed by `g_libgcc_clz_table` and inline `MIPS_MULTU_HILO`).

## Packed parameter databases

Rather than holding all 600+ vehicle parameter records permanently in `RESIDENT` BSS, Gran Turismo
2 loads compressed relational table directories (`/carparam/*.dat.gz`) transiently into overlay
scratch arenas (`0xC8000` = 800 KiB in `OVL3_CARPREP` and `OVL4_GTMENU`):

```mermaid
flowchart LR
    VOL["GT2.VOL /carparam/*.dat.gz (packed_table_file_indices)"] --> INF["InflateCdStream into 800 KiB overlay scratch arena"]
    INF --> DIR["TableDirectory (g_car_data_table_directory / override_table_directory / g_combined_table_directory)"]
    DIR --> STR["Fixed-width tables: 31 car-part tables (4..76 B rows) + 3 GT Mode event tables (156/96/128 B rows)"]
    STR --> OPS["Bytecode filter tables (packed_table_filters[140], car_settings_row_lookup_map[25])"]
    OPS --> CAR["448 B RaceCarSpec + 16-point EngineCurve (built in Scratchpad 0x1F800000 in GTMenu)"]
```

- **Row stride catalogs (`src/RESIDENT/car/packed_table.c`):** `car_data_table_strides[31]` defines the
  byte width of every car-part table (from 4 B up to 76 B for suspension/tire/aero tables, plus
  72 B for the final car master directory entry); `gtmenu_event_table_strides[3]` defines the three
  GT Mode event tables (`156`, `96`, and `128` B); combined directory modes (`mode1_table_strides[34]`
  and `mode3_table_strides[32]`) fuse car and event tables for multi-table queries.
- **Regional table sets:** `packed_table_file_indices` carries 7 language rows (`[7][5]`) under
  `GT2_HAS_LOCALIZED_CAR_TABLES` vs 6 rows (`[6][5]`) on `japan/arcade`.
- **Bytecode copy filters:** `packed_table_filters[140]`, `packed_car_settings_input_ops[53]`,
  `packed_car_row_index_ops[28]`, and `packed_car_settings_override_ops[32]` encode compact 32-bit
  field-copy descriptors that unpack database rows directly into the 132-byte garage `settings`
  record and the 448-byte `RaceCarSpec` physics struct without per-field boilerplate.

Proof: `src/RESIDENT/memory/hp_init.c`, `src/RESIDENT/memory/hp_alloc.c`, `src/RESIDENT/memory/hp_free.c`, `src/RESIDENT/memory/hp_split.c`, `src/RESIDENT/memory/hp_merge.c`, `src/RESIDENT/crt/crt_init.c`, `src/RESIDENT/crt/crt_vspr.c`, `src/RESIDENT/render/resident_font_and_math.c`, `check_stack_heap_gap()`, `src/RESIDENT/libgcc_division.c`, `src/RESIDENT/rtti_cast.cpp`, `src/RESIDENT/car/packed_table.c`, `src/RESIDENT/car/stride_table.c`.
