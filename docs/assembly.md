# Assembly units and hardware-operation headers

Every compiled C and C++ routine in Gran Turismo 2 is decompiled to C or C++; zero compiled-C/C++ routines remain in assembly. The tree retains 18 hand-written own-code MIPS assembly units (14 in `src/RESIDENT/` and 4 in `src/OVL0_RACE/`), 1 symbol-export bridge (`src/RESIDENT/overlay_exports.s`, 0 code bytes), and 40 hand-written Sony PsyQ Runtime Library assembly modules under `src/lib/`.

## Own-code hand-written assembly (18 code units + 1 export bridge)

### Startup, ABI, and hardware primitives (7 code units + 1 export bridge)

| Unit | Exports | Role and assembly provenance |
| --- | --- | --- |
| `src/RESIDENT/overlay_exports.s` | `xref` bridge (0 code B) | Retains Sony SDK and runtime symbols in exact link-extraction order for dynamically loaded overlays (`BOOT`, `OVL0_RACE`..`OVL5_MOVIE`). |
| `src/RESIDENT/crt0.s` | `crt0_resident_entry`, `g_crt_argc`, `g_crt_argv`, `g_crt_saved_regs`, `g_crt_saved_sp` | Program entry point (`_start`): clears `.sbss`/`.bss`, initializes `$sp`/`$gp`, saves BIOS registers, and invokes `resident_main`. |
| `src/RESIDENT/setjmp.s` | `setjmp`, `longjmp` | Hand-written MIPS callee-saved register (`$s0`–`$s7`, `$fp`, `$sp`, `$ra`) snapshot and restore used by overlay switching and gzip coroutines. |
| `src/RESIDENT/dma_wait.s` | `dma_wait_mdec_in`, `dma_wait_mdec_out`, `dma_wait_gpu`, `dma_wait_cdrom`, `dma_wait_spu`, `gpu_frame_reset` | Shared-body tail-chained DMA channel wait loops polling `0x1F801080` channel control registers without stack frames. |
| `src/RESIDENT/gpu_vram_move.s` | `gpu_submit_vram_move`, `gpu_submit_packet_words` | Direct `0x1F801810` GP0 FIFO submission routines interleaving GPU status polling with word writes. |
| `src/RESIDENT/card_events.s` | `card_event_flag_handlers` | Four-entry hardware memory-card interrupt handler table setting event bits in `g_card_manager_state` directly from interrupt context. |
| `src/RESIDENT/cd_get_sector.s` | `cd_get_sector` | 9-line minimal thunk forwarding sector transfers directly to `CdGetSector` with register-level tail transfer. |
| `src/RESIDENT/matrix_gte.s` | `TransformLongVector3x3Add`, `TransposeMatrix3x3`, `TransformLongVector3x3` | Hand-written COP2/GTE matrix transforms loading `R11..R33` and issuing `MVMVA` directly; preserves the retail in-place `TransposeMatrix3x3` quirk ([findings.md](findings.md)). |

### In-house 24-voice SPU driver (3 code units)

| Unit | Exports | Role and assembly provenance |
| --- | --- | --- |
| `src/RESIDENT/sound_voice_alloc.s` | `voice_alloc`, `voice_start` | Hand-written MIPS 24-voice allocator and key-on starter manipulating `$at` directly under `opt at-`, `nor`/`xor` idioms, and lock-byte writes in `jr $ra` delay slots. |
| `src/RESIDENT/sound_voice_control.s` | `voice_set_priority`, `voice_set_pitch`, `voice_set_volume`, `voice_key_off`, `voice_release` | Lock-byte-guarded per-voice parameter setters computing 40-byte voice strides via `$at` and releasing locks in `jr $ra` delay slots. |
| `src/RESIDENT/sound_voice_mute.s` | `sound_voice_set_mute_flag` | Atomic per-voice mute-flag update matching the same lock-byte handshake protocol. |

### Hand-tuned COP2/GTE Scratchpad (`0x1F800000`) 3D renderers (8 code units, 71,480 B)

All eight geometry renderers keep their active matrices, clipping planes, frustum bounds, and OT pointers pinned inside the PlayStation's 1 KiB Scratchpad RAM (`0x1F800000..0x1F8003FF`) while issuing unrolled `RTPT`/`RTPS`/`NCLIP`/`AVSZ4`/`MVMVA` pipelines and using `$at` and `$gp` as extra general-purpose registers (`opt at-`) to avoid stack spills:

| Unit | Export | Size | Role |
| --- | --- | ---: | --- |
| `src/RESIDENT/model_render_gte.s` | `render_packed_model_gte` | 10,076 B | Resident unclipped car/object packed model renderer (`GT3`/`GT4`/`G3`/`G4` + specular/environment passes). |
| `src/RESIDENT/model_part_render_gte.s` | `render_visible_model_part` | 12,292 B | Resident clipped LOD car/wheel/preview part renderer with per-primitive clipping and 6-level affine subdivision. |
| `src/RESIDENT/quad_strips.s` | `render_shaded_quad_strip_gte` | 504 B | Resident Gouraud-shaded quad-strip renderer (tire barrels, road ribbons, UI strips). |
| `src/RESIDENT/vehicle_clip_render_gte.s` | `render_vehicle_model_with_clip_parameters` | 1,528 B | Resident clipped vehicle ground-shadow renderer appending GP0 `0xE1000240` after every polygon. |
| `src/OVL0_RACE/race_render_unclipped_sector_part.s` | `race_render_unclipped_sector_part` | 9,356 B | Fast-path unclipped track sector geometry renderer. |
| `src/OVL0_RACE/race_render_clipped_sector_part.s` | `race_render_clipped_sector_part` | 14,012 B | Near-plane clipped track sector geometry renderer with dynamic triangle/quad splitting. |
| `src/OVL0_RACE/race_render_unclipped_object_part.s` | `race_render_unclipped_object_part` | 9,764 B | Fast-path unclipped trackside object and crowd renderer. |
| `src/OVL0_RACE/race_render_clipped_object_part.s` | `race_render_clipped_object_part` | 13,948 B | Near-plane clipped trackside object renderer. |

## Sony PsyQ Runtime Library assembly (40 units in `src/lib/`)

Every linked Sony PsyQ 4.6 and 4.7 Runtime Library module (63 modules, 173 routines) is reconstructed and linked from source under `src/lib/`: 23 C modules and 40 hand-written MIPS assembly modules (BIOS A/B/C vector trampolines, memory-card low-level wrappers, C library stubs, and GTE register initialization):

| Library directory | C units | Assembly units | Assembly contents |
| --- | ---: | ---: | --- |
| `src/lib/api/` | 1 | 23 | BIOS `A0`/`B0`/`C0` system-call trampolines and pad patches (`a07.s`, `a08.s`, `a09.s`, `a12.s`, `a18.s`, `a19.s`, `a21.s`, `a23.s`, `a24.s`, `a25.s`, `a36.s`, `a37.s`, `a81.s`, `a91.s`, `c58.s`, `c68.s`, `c73.s`, `c114.s`, `chclrpad.s`, `l02.s`, `l03.s`, `l10.s`, `patch.s`). |
| `src/lib/card/` | 2 | 10 | Low-level memory card BIOS traps and card patches (`a74.s`, `a75.s`, `a76.s`, `a78.s`, `a79.s`, `a80.s`, `c112.s`, `c171.s`, `end.s`, `patch.s`). |
| `src/lib/c2/` | 0 | 5 | BIOS `A0`-vector C string/memory/printf stubs (`a63.s`, `c24.s`, `c39.s`, `c40.s`, `c63.s`). |
| `src/lib/gte/` | 0 | 2 | COP2/GTE matrix and geometry initialization patches (`msc00.s`, `patchgte.s`). |
| `src/lib/cd/`, `etc/`, `libpad/`, `press/` | 20 | 0 | Compiled Sony C modules (no assembly units). |

## Hardware-operation headers and remaining inline assembly

All compiled-unit hardware instructions that ANSI C89/GNU C++ 2.8.1 cannot express directly are consolidated into two project-defined inline-assembly headers (83 `__asm__` statements total across 81 `__asm__`-bearing macros), separated from the pure-MMIO register header `include/psx_hw.h` (0 `__asm__` definitions), leaving zero raw COP2/GTE, ordering-table splice, unaligned word, `HI`/`LO`, or `$sp` inline assembly inside `src/**/*.c{,pp}` and zero `<inline_c.h>` includes:

- **`include/gte_inline.h` (47 `__asm__` definitions):** covers all 451 lifted COP2/GTE call sites across 14 C units (533 individual COP2 instructions: 134 `mfc2`, 129 `ctc2`, 108 `mtc2`, 48 `lwc2`, 66 `c2` commands, 27 `swc2`, and 21 `cfc2`), plus the sole former `<inline_c.h>` site (`gte_ldlzc`/`gte_nop` in `src/RESIDENT/runtime_hooks.c::rotation_atan2_i32`). All 66 COP2 command invocations across 20 opcodes (`RTPS`, `RTPT`, `NCLIP`, `INTPL`, `SQR0`, `GPF0`, `GPF12`, `GPL0`, `GPL12`, and 11 `MVMVA` variants with `(sf, mx, v, cv, lm)` documented) are standardized onto GNU `as` `c2 0x<imm25>` syntax (previously 33 `c2` and 33 `cop2`). Leading-`nop` spacing uses `GTE_<OP>_B()` (0 `nop`s), `GTE_<OP>_N1()` (1 `nop`), and `GTE_<OP>()` (2 `nop`s), with `_NR` for `.set noreorder`, `_MEM` for `"memory"` clobbers, and `_NV` where a non-volatile transfer is required.
- **`include/psx_intrinsics.h` (36 `__asm__` statements across 34 `__asm__`-bearing macros; 42 primitive/helper `#define`s):**
  - 24-bit GPU ordering-table tag splicing (`PSX_OT_LINK`, `PSX_OT_LINK_BYTES*`, `PSX_OT_GET_TAG*`, `PSX_OT_SET_TAG*`) using `lwl`/`swl` at byte `+2` to preserve each tag's upper length byte; covers all 98 tag-operation statements (32 three-instruction splices and 2 single-tag writes) and backs `ADD_PRIM24` in `include/race_prim.h`.
  - Unaligned little-endian 32-bit loads and stores (`PSX_READ_U32_UNALIGNED*`, `PSX_WRITE_U32_UNALIGNED`, `PSX_LWR*`, `PSX_LWL*`, `PSX_SWR*`, `PSX_SWL*`); covers all 22 non-OT unaligned statements across `src/BOOT/boot_disc_index.cpp`, `src/BOOT/boot_overlay_loader.c`, `src/RESIDENT/crt_init.c`, `src/RESIDENT/font_and_prim_render.c`, `src/RESIDENT/lzss_decompress.c`, and `src/OVL0_RACE/race_course_render.c`. Direct `__attribute__((packed))` member reads alter GCC 2.8.1 output in both ISO 9660 boot loaders (`-20 B` in `boot_init_disc_file_index`, `+12 B` in `boot_load_gt2_overlay`), so both keep explicit `lwl`/`lwr` via `PSX_READ_U32_UNALIGNED_OFF*`.
  - Asynchronous 32-bit `HI`/`LO` multiply and divide (`MIPS_DIV_START`, `MIPS_MULT_START`, `MIPS_MULTU_START`, `MIPS_MFLO`, `MIPS_MFHI`, `MIPS_MFHI_INOUT`, `MIPS_DIVMOD`, `MIPS_DIV_INPLACE`, `MIPS_MULTU_HILO`); covers all 53 `HI`/`LO` statements, overlapping multiply/divide latency with CPU or GTE work and using three-operand `div $0, a, b` to omit GNU `as`'s `break 7` divide-by-zero trap expansion (`MIPS_DIV_START` omits `hi`/`lo` clobbers because GCC 2.8.1 reload aborts on `hi`/`lo` in `race_render_car_lod_for_view`).
  - Stack-pointer capture (`PSX_READ_SP`, reading `$29`) for `src/RESIDENT/runtime_hooks.c::check_stack_heap_gap`.
- **`include/psx_hw.h` (0 `__asm__` definitions, pure MMIO):** PlayStation hardware register addresses, bitfields, and typed accessor structs/macros (DMA, interrupts, SIO0/SIO1, root counters, CD-ROM, GPU, MDEC, SPU, and scratchpad base).

`include/gte_inline.h` provides register-allocated `GTE_*` macros rather than Sony's `INLINE_C.H` or `INLINE_O.H` for three structural reasons:

1. **No fixed scratch-register clobbers.** Zero `$12`–`$14` (`$t4`–`$t6`) fixed scratch-register clobbers appear anywhere in the codebase; GCC 2.8.1 allocates arbitrary GPRs (`"r"`/`"=r"`) and interleaves memory loads and arithmetic directly between coprocessor transfers.
2. **No `DMPSX` post-processor.** The build runs GNU C/C++ 2.8.1, GNU `as` 2.9.1, and GNU `ld` 2.9.1 outputting MIPS ECOFF directly with native `c2 0x<imm25>` instructions, whereas PsyQ `INLINE_C.H` emits `.word 0x0000007f`-style `DMPSX` placeholders rewritten in PsyQ `LNK` objects.
3. **Hand-pipelined hazard spacing.** Of the 66 COP2 commands in compiled C units, 45 (68%) carry zero leading `nop`s, 11 (17%) carry 1, only 9 (14%) carry 2, and 1 (`INTPL` in `src/RESIDENT/resident_render.c`) carries 3, whereas `INLINE_C.H` defaults to a two-`nop` (`nop; nop;`) prefix.

### Remaining `__asm__` constructs in `src/**/*.c{,pp}` (105 total)

| Category | Count | Location and role |
| --- | ---: | --- |
| File-scope singleton entry thunks | 47 | 21 C units (listed below); frameless `.text` stubs loading a singleton pointer into `$a0` and falling into a `.L_*` body. |
| Symbol-alias declarations | 45 | 21 C/C++ units (39 in thunk-bearing units plus 6 in `src/OVL1_TITLE/menu_car_parts.cpp`, `src/OVL1_TITLE/title_race_setup_dispatch.cpp`, and `src/OVL2_ARCADE/arcade_dispatch.c`). |
| Register-liveness barriers | 6 | `src/RESIDENT/engine_curve.c` (`__asm__ volatile ("" : : "r"(a), "r"(b))` in `fixed_mul_q{12,16,8}_low32_trunc{,_shift}` after `MIPS_MFLO`, keeping `$a0`/`$a1` live across `a ^ b` so GCC 2.8.1 allocates the sign bias in `$v1` instead of overwriting `$a0`). |
| Scratchpad memory barriers | 4 | `src/OVL0_RACE/race_car_geometry_sound_and_sky.c` (`__asm__ volatile ("" : : : "memory")` in `draw_sky_f3`, `draw_sky_g3`, `draw_sky_ft3`, and `draw_sky_gt3`). |
| File-scope `.globl` aliases | 2 | `src/OVL1_TITLE/title_menu_dispatch.c` and `src/OVL2_ARCADE/arcade_work.c` (`g_screen_transition_state`). |
| Alternate-stack `jal` | 1 | `src/RESIDENT/inflate_stream.c:83` (`inflate_stream_start`); saves `$sp` in `$v1` (`$3`) and switches `$sp` to the coroutine workspace stack in the `jal` delay slot before `inflate_stream_worker` (which exits via `longjmp`). Kept at its sole call site because C cannot switch `$sp` across a call and the sequence is unique to `inflate_stream_start`. |

To avoid a call frame when forwarding C or interrupt callbacks onto singleton state objects, the 47 file-scope `__asm__(".text\n...")` entry stubs above each shift incoming arguments (`$a0`/`$a1` to `$a1`/`$a2`), load the singleton pointer (`g_display_vsync_state`, `g_cd_stream_state`, `g_card_manager_state`, `g_pad_ports_state`, `g_overlay_archive_table`, and related globals) into `$a0`, and fall directly into the compiled body:

- `src/RESIDENT/` (43 thunks in 19 files): `display_state.c` (9), `cd_stream_driver.c` (7), `runtime_hooks.c` (5), `draw_entry.c` (2), `load_gtzip_tim.c` (2), `pad_port.c` (2), `resident_hooks.c` (2), `font_and_prim_render.c` (2), `volume_directory.c` (2), and 1 each in `card_op_busy.c`, `card_sector_transfer.c`, `card_vsync.c`, `cd_stream_seek.c`, `debug_text_and_gpu_utils.c`, `glyph_and_card_format.c`, `overlay_dispatch.c`, `runtime_hooks_tail.c`, `spu_dma.c`, and `spu_init_hardware.c`.
- `src/OVL0_RACE/race_car_geometry_sound_and_sky.c` (3 thunks: row-reveal task entry points).
- `src/OVL4_GTMENU/gtmenu_state_accessor.c` (1 thunk: `gtmenu_texture_stream_sector_callback`).

Two additional files (`src/OVL1_TITLE/title_menu_dispatch.c` and `src/OVL2_ARCADE/arcade_work.c`) bind overlay-local `g_screen_transition_state` aliases onto their overlay state globals via file-scope `.globl` directives. These entry thunks and aliases are maintained directly in `src/` alongside the compiler-required C constructs cataloged in [kept-constructs.md](kept-constructs.md).
