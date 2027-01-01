# Assembly provenance

The tree contains 390 source units: 331 compiled C or C++ units (308 game units and 23 Sony
PlayStation Programmer Tool Runtime Library units), 18 retained game assembly units, one
zero-instruction linker export bridge, and 40 Sony Runtime Library assembly units. A matching byte
stream proves the output under the pinned
toolchain, not the original source language. The 18 retained game units fall into four evidence
classes indexed below alongside their `usa/sim` binary address witnesses (see
[build-identities.md](build-identities.md) and `config/gt2/builds.tsv` for all six disc builds).

## Game assembly (18 units across four evidence classes)

| Unit | Category | Size (`usa/sim`) | Binary role and contract |
| --- | --- | ---: | --- |
| `src/RESIDENT/crt0.s` | `abi_trampoline_or_crt` | 224 B | `crt0_resident_entry()` (`0x8005d600`) saves BIOS registers and `argc`/`argv`, zeroes persistent `RESIDENT` BSS (`_fbss.._end`) backwards by words, calls `crt_init_heap_and_hardware()` and `resident_main()`, then restores BIOS context. |
| `src/RESIDENT/runtime/setjmp.s` | `abi_trampoline_or_crt` | 112 B | `setjmp()` (`0x8007ad58`, 56 B) saves `$ra`, `$sp`, `$fp`, `$s0`–`$s7`, and `$gp`; `longjmp()` (`0x8007ad90`, 56 B) restores them and returns the supplied value. Drives both overlay root dispatch and stackful gzip coroutines. |
| `src/RESIDENT/cd/cd_get_sector.s` | `abi_trampoline_or_crt` | 8 B | `cd_get_sector()` (`0x8007cfd4`) is a single forwarding tail jump (`j CdGetSector; nop`). |
| `src/RESIDENT/render/matrix_gte.s` | `hardware_isa_only` | 672 B | `TransformLongVector3x3Add()` (`0x8008220c`), `TransposeMatrix3x3()` (`0x80082324`), and `TransformLongVector3x3()` (`0x800823ac`) split 32-bit coordinates into low/mid/high GTE passes via `mtc2`/`mfc2`; `TransposeMatrix3x3()` keeps a `sh` in its `jr $ra` delay slot. |
| `src/RESIDENT/render/model_render_gte.s` | `hardware_isa_only` | 10,076 B | `render_packed_model_gte()` (`0x80061798`) renders unclipped vehicles from Scratchpad (`0x1F800000`) with interleaved `RTPT`/`NCLIP`, `mtc2`/`mfc2`/`swc2` F3/F4/G3/G4/FT/GT packet schedules, and 6-level affine subdivision. |
| `src/RESIDENT/render/model_part_render_gte.s` | `hardware_isa_only` | 12,292 B | `render_visible_model_part()` (`0x80063ef4`) drives frustum-clipped vehicle geometry with 6-bit clip codes, 3D `OP` backface culling, and live COP2 `IR1`–`IR3`, `SXY2`, and `MAC0` handoffs into `ClipAndSubmitGouraudPolygon()`. |
| `src/RESIDENT/render/quad_strips.s` | `hardware_isa_only` | 504 B | `render_shaded_quad_strip_gte()` (`0x80066ef8`) renders tire-barrel quad strips directly from COP2 color/screen banks via `swc2`. |
| `src/RESIDENT/render/vehicle_clip_render_gte.s` | `hardware_isa_only` | 1,528 B | `render_vehicle_model_with_clip_parameters()` (`0x80067a0c`) projects subtractive car ground shadows, computes four signed plane distances from `IR1`–`IR3`, and appends GP0 `0xE1000240` after every polygon. |
| `src/OVL0_RACE/render/race_render_unclipped_object_part.s` | `hardware_isa_only` | 9,764 B | `race_render_unclipped_object_part()` (`0x80019b58`) runs the unclipped trackside-object fast path with `RTPT` and `swc2` packet emission out of Scratchpad. |
| `src/OVL0_RACE/render/race_render_clipped_object_part.s` | `hardware_isa_only` | 13,948 B | `race_render_clipped_object_part()` (`0x8001c17c`) stages COP2 screen, color, and clip registers into stack clip records ahead of `ClipAndSubmitGouraudPolygon()`. |
| `src/OVL0_RACE/render/race_render_unclipped_sector_part.s` | `hardware_isa_only` | 9,356 B | `race_render_unclipped_sector_part()` (`0x8002106c`) renders unclipped road sectors with 4-layer OT bias (+0/+16/+32/+48) and 2-level screen-area mipmap selection. |
| `src/OVL0_RACE/render/race_render_clipped_sector_part.s` | `hardware_isa_only` | 14,012 B | `race_render_clipped_sector_part()` (`0x800234f8`) uses GTE `LZCS`/`LZCR`, reuses color/screen banks across clipping, and places `swc2` in a `beqz` branch delay slot. |
| `src/RESIDENT/audio/sound_voice_alloc.s` | `handwritten_asm_proven` | 476 B | `voice_alloc()` (`0x8007a938`, 348 B) computes the 40-byte voice stride, scans 24 lock-byte slots round-robin with priority stealing, and commits the handle in a return delay slot; `voice_start()` (`0x8007aa94`, 128 B) commits lock release and dirty bits in one 32-bit `sw` in its return delay slot. |
| `src/RESIDENT/audio/sound_voice_control.s` | `handwritten_asm_proven` | 440 B | `voice_set_priority()` (`0x8007a614`), `voice_set_pitch()`, `voice_set_volume()`, `voice_key_off()`, and `voice_release()` share the 3-state lock-byte protocol (`lock = 0/1/2`) with delay-slot state commits across all five entries. |
| `src/RESIDENT/audio/sound_voice_mute.s` | `handwritten_asm_proven` | 88 B | `sound_voice_set_mute_flag()` (`0x8007a118`) shares the lock-byte protocol, updates the dirty flag only for owned handles, and restores the saved lock byte in the `jr $ra` delay slot. |
| `src/RESIDENT/render/gpu_vram_move.s` | `handwritten_asm_proven` | 24 B | `gpu_submit_vram_move()` (`0x800810f8`) stamps GP0 `0x80000000` and tail-jumps to `gpu_write_gp0_words()`; `gpu_submit_packet_words()` (`0x80081108`, 8 B) loads the count byte at `+3`, advances the pointer, and falls straight through into the GP0 writer. |
| `src/RESIDENT/card/card_events.s` | `compiler_unresolved` | 100 B | `card_event_flag_handlers()` (`0x8007ea68`) is a 9-entry table whose first eight entries branch via `j .Lcard_event` with distinct delay-slot bit constants and whose ninth entry falls through. Byte-matched, not proven handwritten. |
| `src/RESIDENT/runtime/dma_wait.s` | `compiler_unresolved` | 108 B | Six DMA wait entries (channels 0–4 and `gpu_frame_reset()` channel 6 at `0x8007c300`) converge on one MMIO polling loop via shared `beq` delay slots. Retained as `compiler_unresolved`. |

### Structured linker export bridge

`src/RESIDENT/overlay_exports.s` emits no machine instructions: it holds 81 `xref` export
directives anchoring Sony Runtime Library routines and `CRUNTIME.LIB` symbols in their retail
link-extraction order so all six dynamically inflated overlays resolve resident exports through
the exported resident base-symbol tables.

### Register and Scratchpad ABI conventions in the GTE renderers

The eight COP2/GTE renderers (71,480 bytes total: 24,400 B in `RESIDENT` and 47,080 B in
`OVL0_RACE`) bypass normal MIPS register-usage rules inside their inner loops:
- **Assembler temporary `$at` (`$1`) as live scratch:** All eight renderers operate under
  `.set noat` / `.set noreorder` and hold live packet tags, UV coordinates, or clip masks in `$at`.
- **Scratchpad base `$gp`-independent addressing:** Renderers base Scratchpad accesses off
  `0x1F800000` (`lui $reg, 0x1f80`), holding active transform matrices (`+0x000`), frustum planes
  (`+0x02C..+0x053`), OT/primitive cursors (`+0x064..+0x077`), and the 576-byte dual-use
  subdivision/clipper arena (`+0x0E8..+0x327`).
- **Relocation shiftability:** Because all Scratchpad (`0x1F800000`) and GPU MMIO (`0x1F801810`)
  references target fixed hardware addresses while all code/data symbols (`g_prim_buf_ptr`,
  `ClipAndSubmitGouraudPolygon`, `gpu_dma_sync`) assemble as relocated symbols, all 18 game `.s`
  units shift cleanly under `+0x100` and `+0x1000` byte deltas.

## Standard-library and runtime assembly (40 units)

The 40 assembly units under `src/lib/` are kept separate from game provenance. They reconstruct
Sony PlayStation Programmer Tool Runtime Library 4.6 modules linked from source under their archive
recipes:

| Library area | `.s` units | Provenance |
| --- | ---: | --- |
| `src/lib/api/` | 23 | Runtime Library 4.6 `LIBAPI` startup, event, interrupt, pad, BIOS call, and SDK patch modules |
| `src/lib/c2/` | 5 | Runtime Library 4.6 `LIBC2` runtime modules (`bcopy`, `bzero`, `strncmp`, `printf`, `puts`) |
| `src/lib/card/` | 10 | Runtime Library 4.6 `LIBCARD` memory-card protocol, event, and patch modules |
| `src/lib/gte/` | 2 | Runtime Library 4.6 `LIBGTE` geometry initialization modules |

The exact archive members, release recipes, and digests are recorded in [building.md](building.md)
and [build-identities.md](build-identities.md).

## Hardware boundary in C

COP2/GTE inline operations are confined to [include/gte_inline.h](../include/gte_inline.h), MIPS
R3000A processor, OT splice, unaligned word, and stack-pivot (`PSX_START_INFLATE`, called from
`src/RESIDENT/cd/inflate_stream.c`) primitives are confined to
[include/psx_intrinsics.h](../include/psx_intrinsics.h), and all 47 fallthrough entry thunks are
confined to [include/psx_thunks.h](../include/psx_thunks.h). Memory-mapped hardware register
structures in [include/psx_hw.h](../include/psx_hw.h) contain pure C declarations with no inline
assembly. Outside the 18 retained game `.s` units and those three headers, compiled game C and C++
units under `src/` contain zero symbol-alias or fallthrough `__asm__` declarations and retain
exactly 10 empty `__asm__ volatile` scheduling and register-liveness barriers:

- `src/RESIDENT/car/engine_curve.c` (`6` barriers): `__asm__ volatile ("" : : "r"(a), "r"(b));`
  across `fixed_mul_q{12,16,8}_low32_trunc{,_shift}`, keeping `a` and `b` live across the sign-bias
  XOR so GCC 2.8.1 allocates the bias in `$v1` instead of overwriting `$a0`.
- `src/OVL0_RACE/render/race_car_geometry_sound_and_sky.c` (`4` barriers):
  `__asm__ volatile ("" : : : "memory");` in `draw_sky_f3()`, `draw_sky_g3()`, `draw_sky_ft3()`,
  and `draw_sky_gt3()`, preventing GCC 2.8.1 from hoisting the Scratchpad base `0x1F800000` ahead of
  the primitive-buffer index reload.

See [kept-constructs.md](kept-constructs.md) for the full audited catalog.

## Open provenance questions

`compiler_unresolved` is a provenance classification, not a byte mismatch. The current source
reproduces the declared executable bytes across all six discs; it does not prove whether
`card_events.s` or `dma_wait.s` was originally handwritten assembly or period compiler output.
Short forwarding stubs such as `cd_get_sector.s` remain classified by their ABI action rather than
being described as handwritten algorithms.
