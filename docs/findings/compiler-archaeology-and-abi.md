---
schema: monograph.findings.v1
slug: compiler-archaeology-and-abi
title: Compiler archaeology and ABI contracts
kind: toolchain
status: evidenced
basis: [source, toolchain]
builds: [japan-arcade, usa-arcade, japan-sim, europe-arcade, europe-sim, usa-sim]
order: 10
---

# Compiler archaeology and ABI contracts

Gran Turismo 2's 47 retail executables preserve a layered 1999 Unix PlayStation toolchain history:
game C and C++ units witnessing GNU C/C++ 2.8.1 (`-frtti -fno-exceptions -fvtable-thunks`), a
17-unit `CRUNTIME.LIB` witnessing EGCS / GCC 2.95.2 (`base_alias_check`), `libgcc2` RTTI compiled
without vtable thunks, 63 Sony PlayStation Programmer Tool Runtime Library 4.6/4.7 modules built
with Sony's Unix MIPS toolchain (`gcc 2.7.2` / `gcc 2.8.1` / `egcs`/`gcc 2.95.x`), a 4-byte-aligned
GNU `as`/`ld` 2.9.1 ECOFF link + `eco2exe` (never SN Systems `PSYLINK`), and RFC 1952 `gzip -9`
streams in `GT2.OVL` carrying `OS = 3` (Unix) whose 36 of 36 streams and 6 of 6 containers
reproduce bit-for-bit under 1993 Unix **GNU `gzip 1.2.4`** (uniquely witnessed on `japan/arcade`
`OVL0_RACE.bin`, where `gzip 1.2.4` `deflate.c` leaves stale byte `raw[283144] = 0x10` unzeroed in
`window[]` past EOF and does not clamp `nice_match` to `lookahead = 26`, picking `dist = 196` over
`dist = 36` at token `#6906` for a `+3`-bit / `+1`-byte / `align4` shift relative to modern
`gzip`). To rebuild retail objects byte-for-byte, this
repository pins SN Systems' Win32 PsyQ 4.4 (`CC1PSX.EXE`/`CC1PLPSX.EXE`, `2.8.1 SN32 BUILD 4.0.0010`) and PsyQ
4.6 (`CC1PSX.EXE`, `2.95.2 19991024 BUILD 4.0.0030`); those binaries match strictly through
**upstream GCC backend codegen equivalence**, not as evidence that Polyphony Digital compiled GT2
with Win32 PsyQ. Every finding below is verified directly against the matched source tree and pinned
reconstruction compilers across all six retail discs.

## Compiler mix, Unix build evidence, and reconstruction equivalence

| Code layer | Units | Binary codegen / pinned reconstruction compiler | Key ABI / codegen signature |
| --- | ---: | --- | --- |
| Game C (`BOOT`, `RESIDENT`, `OVL0`–`OVL5`) | 257 | GCC 2.8.1 (pinned PsyQ 4.4 `CC1PSX.EXE`, `2.8.1 SN32 BUILD 4.0.0010`) | `-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float` |
| Game C++ (18 classes + 5 classless units) | 28 | G++ 2.8.1 (pinned PsyQ 4.4 `CC1PLPSX.EXE`, `2.8.1 SN32 BUILD 4.0.0010`) | `-frtti -fno-exceptions -fvtable-thunks` (4-byte vtable slots) |
| `CRUNTIME.LIB` (`src/RESIDENT/CRUNTIME.LST`) | 17 | EGCS / GCC 2.95.2 (pinned PsyQ 4.6 `CC1PSX.EXE`, `2.95.2 19991024 BUILD 4.0.0030`) | EGCS `alias.c` `base_alias_check` stack-restore reordering |
| `libgcc2` and RTTI (`rtti_cast.cpp`, `libgcc_division.c`) | 6 | GCC/G++ 2.8.1 (pinned PsyQ 4.4 `CC1PSX`/`CC1PLPSX`, `libgcc` recipe) | `-fexceptions`, classic 8-byte vtable entries without `-fvtable-thunks`, checked `divu` |
| Sony Runtime Library 4.6/4.7 C modules (`src/lib/`) | 23 | Sony Unix MIPS `gcc 2.7.2` / `2.8.1` recipes | Three per-archive recipes (`runtime-library-4-1`, `4-6-cd-pad`, `ecoff-v1`) |

### CRUNTIME.LIB compilation with GCC 2.95.2 base-alias scheduling

The 17 own-code C runtime and heap units listed in `src/RESIDENT/CRUNTIME.LST` (`crt_init.c`
through `hp_merge.c`) witness EGCS / GCC 2.95.x scheduling rather than GCC 2.8.1. In
`crt_vsprintf()` (`src/RESIDENT/crt/crt_vspr.c`), the retail epilogue schedules `lw $ra, 20($sp)`
ahead of the NUL-terminator store `sb $zero, 0($s0)`. GCC 2.8.1 cannot legally perform that reorder
because `base_alias_check` (distinguishing `$sp`-based stack slots from pointer arguments in
`alias.c`) was introduced in EGCS / GCC 2.95. Reconstructing all 17 units with the pinned PsyQ 4.6
`CC1PSX.EXE` (`2.95.2 19991024 BUILD 4.0.0030`) rather than PsyQ 4.4's `CC1PSX.EXE`
(`2.8.1 SN32 BUILD 4.0.0010`) reproduces every byte identically across all six discs via upstream
GCC 2.95.2 backend equivalence.

Basis: source, toolchain
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/CRUNTIME.LST`, `src/RESIDENT/crt/crt_vspr.c`, `crt_vsprintf()`, `config/gt2/builds.tsv`, `docs/building.md`.

### Free-list coalescing bug in CRUNTIME heap_free()

`heap_free()` (`src/RESIDENT/memory/hp_free.c`) contains a latent coalescing loop defect that hangs or
corrupts the heap if a freed block has an immediately preceding free neighbor (`block->prev`).
After clearing `block->used = 0`, the first `while` loop walks forward across any contiguous free
successors (`block = neighbor; neighbor = neighbor->next`), leaving `block` on the rightmost free
block whose `block->next` is either `NULL` or allocated. The second loop then executes
`while ((neighbor = block->prev) && !neighbor->used) heap_merge_next(block);` — passing `block`
instead of updating `block = neighbor` before calling `heap_merge_next(block)`. Because
`heap_merge_next()` merges `block` with `block->next` rather than `block->prev`, `block->prev`
remains unchanged and free: the loop absorbs every subsequent block until `block->next == NULL`
and then spins indefinitely. Retail 2 MiB consoles never trigger the loop because the CRT heap is
0 bytes on five discs (3,680 B on `japan/arcade`) and `heap_free()` is only reachable through
`__builtin_delete()` (`src/RESIDENT/builtin_delete.c`).

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/memory/hp_free.c`, `heap_free()`, `src/RESIDENT/memory/hp_merge.c`, `heap_merge_next()`, `src/RESIDENT/memory/hp_init.c`, `crt_init_heap()`, `src/RESIDENT/builtin_delete.c`, `__builtin_delete()`.

### Unaligned memset() returns the word-aligned advanced pointer

In `src/RESIDENT/crt/crt_init.c`, `memset(void *dest, int value, unsigned int size)` aligns `dest` on
calls with `size >= 4` and `(dest & 3) != 0` by emitting a leading `swr` (`PSX_SWR_MEM`) and
advancing `dest = (unsigned char *)dest + (4 - count)` before its word-fill loop. At function exit,
it executes `return dest;` without preserving the original caller pointer, returning a pointer
1–3 bytes past the start of any unaligned buffer of length 4 or greater.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/crt/crt_init.c`, `memset()`, `include/psx_intrinsics.h`, `PSX_SWR_MEM`, `PSX_SWL_SPAN`.

### GNU as 2.9.1 unsigned division delay-slot expansion versus Gran Turismo 1

Under `.set noreorder`, `binutils-2.9.1` expands checked unsigned division (`divu $d, $s, $t`)
into `bne $t, $0, +8` with `divu $0, $s, $t` inside the branch delay slot, followed by `break 7`
and `mflo $d`. GNU `as` 2.8.1 (used on Gran Turismo 1) emits `divu` before `bne` with a delay-slot
`nop`. The five checked divisions inside `__divdi3()` (`src/RESIDENT/libgcc_division.c`) directly
witness the GNU `as` 2.9.1 expansion. Simultaneously, GNU `ld` 2.9.1 links ECOFF objects with
4-byte input section alignment (removing stock BFD's 16-byte section padding while preserving
16-byte `COMMON` alignment) and emits `COMMON`/`SCOMMON` symbols in object link order (`*.LNK`)
rather than by hash table order.

Basis: source, toolchain
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/libgcc_division.c`, `__divdi3()`, `config/gt2/builds.tsv`, `config/gt2/RESIDENT.LNK`, `docs/building.md`.

## C++ ABI layout and classless front-end witnesses

### GNU C++ 2.8.1 vtable-thunk ABI versus classic libgcc2 RTTI

The 28 game C++ units compile with `-frtti -fno-exceptions -fvtable-thunks`, producing compact
4-byte vtable entries (`offset-to-top`, RTTI thunk `__tf*`, virtual function pointers). By
contrast, `src/RESIDENT/rtti_cast.cpp` (implementing `type_info`, `__user_type_info`,
`__si_type_info`, and `__class_type_info` from `libgcc2` `cp/tinfo.cc`) compiles under the `libgcc`
recipe with `-frtti -fexceptions` and *without* `-fvtable-thunks`, producing classic 8-byte GCC
vtable entries (`{ delta, index, pfn }`) and DWARF2 `.eh_frame`. Under GCC 2.8.1's pre-Itanium
object layout, `_vptr` is placed after the data members of the base class that introduces virtuals:
`+0x00` for `ScreenViewLoop` and all 14 descendants, `+0x04` for `type_info`, and `+0x0C` for
`RaceMenuLoop` (`ArcadeRaceLoop` and `GranTurismoRaceLoop`).

Basis: source, toolchain
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/rtti_cast.cpp`, `src/RESIDENT/menu/screen_view_loop.cpp`, `src/OVL0_RACE/session/race_menu_loop.cpp`, `docs/building.md`.

### Five classless translation units requiring the C++ front end

Testing 16 classless units under the pinned GCC 2.8.1 C compiler (`CC1PSX.EXE`, `-O2 -G0`) proves
that 11 produce byte-identical output as C while five require the G++ 2.8.1 C++ front end
(`CC1PLPSX.EXE`) even without classes: `menu_car_parts.cpp` (+4 B in
`GTMenuBuildRandomCarEntry`..`GTMenuGetWheelFilenameKey` plus in-place diffs in
`GTMenuBuildCarPartsCache()`), `title_race_entries.cpp` (+8 B across the `CarRecord` reference
loop), `ordering_table.cpp` (+8 B with first diffs in `ot_pool_finalize()`), `menu_race_codes.cpp`
(60 literal bytes and 26–52 relocated pointer bytes reordered), and `volume_paths.cpp` (a pure data
unit with zero functions whose path literal emission order shifts 3,423–6,325 bytes across the six
discs).

Basis: source, toolchain
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL1_TITLE/race/menu_car_parts.cpp`, `GTMenuBuildCarPartsCache()`, `src/OVL1_TITLE/race/title_race_entries.cpp`, `src/RESIDENT/render/ordering_table.cpp`, `ot_pool_finalize()`, `src/OVL1_TITLE/race/menu_race_codes.cpp`, `src/RESIDENT/cd/volume_paths.cpp`, `docs/building.md`.

## Relocation shiftability and cross-overlay ABI contracts

### PlayStation relocation shiftability across 0x100 and 0x1000 byte deltas

All 47 distinct Gran Turismo 2 executables (`BOOT`, `RESIDENT`, and `OVL0_RACE`..`OVL5_MOVIE`
across all six retail discs) link cleanly under uniform origin shifts at both `+0x100` bytes
(within-page `%lo` and 26-bit `J`/`JAL` shift) and `+0x1000` bytes (forcing `%hi`/`%lo` 64 KiB
page-boundary carries). Uniform shifting proves that main-RAM symbol references resolve through
linker relocations rather than pinned `0x80xxxxxx` literals, while moving adjacent sections and
objects together preserves relative adjacency (distinct from inserting intra-section padding).
During shifted linking, `config/gt2/*.LNK` `org` and `group org(...)` directives, overlay load
addresses (`0x80010000`), `RESIDENT` entry addresses (`pc0`), `.bss`/`.sbss` starts, and exported
cross-overlay main-RAM base symbols shift coherently while remaining inside PlayStation 2 MiB RAM
(`0x80000000..0x80200000`), whereas hardware addresses outside main RAM — Scratchpad
(`0x1F800000..0x1F8003FF`), MMIO (`0x1F801000..0x1F801FFF`), and BIOS ROM — stay pinned at their
fixed absolute addresses.

Basis: source, toolchain
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `config/gt2/builds.tsv`, `config/gt2/RESIDENT.LNK`, `config/gt2/OVL0_RACE.LNK`, `docs/runtime-verification.md`.

### GTE COP2 inline primitives, fallthrough thunks, and the 81-symbol overlay bridge

Gran Turismo 2 isolates every hardware and ABI boundary behind four clean-room interfaces:
1. **COP2/GTE inline primitives (`include/gte_inline.h`):** Direct register-allocated `c2 0x<imm25>`
   opcodes (`RTPS`, `RTPT`, `MVMVA`, `NCLIP`, `INTPL`, `SQR0`, `GPF`, `GPL`) and `mtc2`/`mfc2`/
   `ctc2`/`cfc2` macros with explicit leading-`nop` suffixes (`_N1`, `_B`, `_NR`) avoiding Sony
   Runtime Library `inline_c.h`'s fixed `$t4`–`$t6` clobbers.
2. **MIPS R3000A primitives (`include/psx_intrinsics.h`):** 24-bit GPU ordering-table tag splices
   (`PSX_OT_LINK` via `lwl`/`swl` at byte `+2` preserving the upper word-count byte), unaligned
   32-bit word loads/stores (`lwr`/`lwl`/`swr`/`swl`), overlapped `MIPS_DIV_START`/`MIPS_MFLO`
   asynchronous divide sequences, and the branch-delay-slot coroutine stack pivot
   (`PSX_START_INFLATE`).
3. **47 fallthrough entry thunks (`include/psx_thunks.h`):** Zero-overhead entry labels placed
   immediately ahead of their C `static` bodies that shift `$a0`–`$a2` right-to-left, inject a
   singleton state pointer (`g_cd_stream_state`, `g_card_manager_state`, `g_pad_ports_state`,
   `g_display_vsync_state`) or `sll $5, $5, 11` sector-to-byte conversion, and fall straight into
   the C body without allocating a stack frame or saving `$ra`.
4. **Cross-overlay export contract (`src/RESIDENT/overlay_exports.s`):** 81 `xref` directives force
   `RESIDENT` to retain and export Sony SDK and `CRUNTIME.LIB` routines in retail link order so all
   six overlays bind dynamically through the exported resident symbol tables and `RESIDENT` binds
   back to `OVL0_RACE` through the shared race overlay symbol tables.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/gte_inline.h`, `include/psx_intrinsics.h`, `include/psx_thunks.h`, `src/RESIDENT/overlay_exports.s`, `config/gt2/RESIDENT.LNK`, `config/gt2/OVL0_RACE.LNK`.
