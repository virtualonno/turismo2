# Assembly Units and Hardware-Operation Headers

Every compiled C and C++ routine in Gran Turismo 2 is decompiled to C or C++; zero compiled-C/C++ routines remain in assembly. The tree retains **18 hand-written own-code MIPS assembly units** (`14` in `src/RESIDENT/` and `4` in `src/OVL0_RACE/`), **1 symbol-export bridge** (`src/RESIDENT/overlay_exports.s`, zero code bytes), and **40 hand-written Sony PsyQ Runtime Library assembly modules** under `src/lib/`.

## Own-Code Hand-Written Assembly (`18` Code Units + `1` Export Bridge)

### Startup, ABI, and Hardware Primitives (`7` Code Units + `1` Export Bridge)

| Unit | Exports | Role and Assembly Provenance |
| --- | --- | --- |
| `src/RESIDENT/overlay_exports.s` | `xref` bridge (0 code B) | Retains Sony SDK and runtime symbols in exact link-extraction order for dynamically loaded overlays (`BOOT`, `OVL0_RACE`..`OVL5_MOVIE`). |
| `src/RESIDENT/crt0.s` | `crt0_resident_entry`, `g_crt_argc`, `g_crt_argv`, `g_crt_saved_regs`, `g_crt_saved_sp` | Program entry point (`_start`): clears `.sbss`/`.bss`, initializes `$sp`/`$gp`, saves BIOS registers, and invokes `resident_main`. |
| `src/RESIDENT/setjmp.s` | `setjmp`, `longjmp` | Hand-written MIPS callee-saved register (`$s0`–`$s7`, `$fp`, `$sp`, `$ra`) snapshot and restore used by overlay switching and gzip coroutines. |
| `src/RESIDENT/dma_wait.s` | `dma_wait_mdec_in`, `dma_wait_mdec_out`, `dma_wait_gpu`, `dma_wait_cdrom`, `dma_wait_spu`, `gpu_frame_reset` | Shared-body tail-chained DMA channel wait loops polling `0x1F801080` channel control registers without stack frames. |
| `src/RESIDENT/gpu_vram_move.s` | `gpu_submit_vram_move`, `gpu_submit_packet_words` | Direct `0x1F801810` GP0 FIFO submission routines interleaving GPU status polling with word writes. |
| `src/RESIDENT/card_events.s` | `card_event_flag_handlers` | Four-entry hardware memory-card interrupt handler table setting event bits in `g_card_manager_state` directly from interrupt context. |
| `src/RESIDENT/cd_get_sector.s` | `cd_get_sector` | 9-line minimal thunk forwarding sector transfers directly to `CdGetSector` with register-level tail transfer. |
| `src/RESIDENT/matrix_gte.s` | `TransformLongVector3x3Add`, `TransposeMatrix3x3`, `TransformLongVector3x3` | Hand-written COP2/GTE matrix transforms loading `R11..R33` and issuing `MVMVA` directly; preserves the retail in-place `TransposeMatrix3x3` quirk (`docs/findings.md`). |

### In-House 24-Voice SPU Driver (`3` Code Units)

| Unit | Exports | Role and Assembly Provenance |
| --- | --- | --- |
| `src/RESIDENT/sound_voice_alloc.s` | `voice_alloc`, `voice_start` | Hand-written MIPS 24-voice allocator and key-on starter manipulating `$at` directly under `opt at-`, `nor`/`xor` idioms, and lock-byte writes in `jr $ra` delay slots. |
| `src/RESIDENT/sound_voice_control.s` | `voice_set_priority`, `voice_set_pitch`, `voice_set_volume`, `voice_key_off`, `voice_release` | Lock-byte-guarded per-voice parameter setters computing 40-byte voice strides via `$at` and releasing locks in `jr $ra` delay slots. |
| `src/RESIDENT/sound_voice_mute.s` | `sound_voice_set_mute_flag` | Atomic per-voice mute-flag update matching the same lock-byte handshake protocol. |

### Hand-Tuned COP2/GTE Scratchpad (`0x1F800000`) 3D Renderers (`8` Code Units, `71,480` B)

All eight geometry renderers keep their active matrices, clipping planes, frustum bounds, and OT pointers pinned inside the PlayStation's 1 KiB Scratchpad RAM (`0x1F800000..0x1F8003FF`) while issuing unrolled `RTPT`/`RTPS`/`NCLIP`/`AVSZ4`/`MVMVA` pipelines and using `$at` and `$gp` as extra general-purpose registers (`opt at-`) to avoid stack spills:

| Unit | Export | Size | Role |
| --- | --- | ---: | --- |
| `src/RESIDENT/model_render_gte.s` | `render_packed_model_gte` | `10,076` B | Resident unclipped car/object packed model renderer (`GT3`/`GT4`/`G3`/`G4` + specular/environment passes). |
| `src/RESIDENT/model_part_render_gte.s` | `render_visible_model_part` | `12,292` B | Resident clipped LOD car/wheel/preview part renderer with per-primitive clipping and 6-level affine subdivision. |
| `src/RESIDENT/quad_strips.s` | `render_shaded_quad_strip_gte` | `504` B | Resident Gouraud-shaded quad-strip renderer (tire barrels, road ribbons, UI strips). |
| `src/RESIDENT/vehicle_clip_render_gte.s` | `render_vehicle_model_with_clip_parameters` | `1,528` B | Resident clipped vehicle ground-shadow renderer appending GP0 `0xE1000240` after every polygon. |
| `src/OVL0_RACE/race_render_unclipped_sector_part.s` | `race_render_unclipped_sector_part` | `9,356` B | Fast-path unclipped track sector geometry renderer. |
| `src/OVL0_RACE/race_render_clipped_sector_part.s` | `race_render_clipped_sector_part` | `14,012` B | Near-plane clipped track sector geometry renderer with dynamic triangle/quad splitting. |
| `src/OVL0_RACE/race_render_unclipped_object_part.s` | `race_render_unclipped_object_part` | `9,764` B | Fast-path unclipped trackside object and crowd renderer. |
| `src/OVL0_RACE/race_render_clipped_object_part.s` | `race_render_clipped_object_part` | `13,948` B | Near-plane clipped trackside object renderer. |

## Sony PsyQ Runtime Library Assembly (`40` Units in `src/lib/`)

Every linked Sony PsyQ 4.6 / 4.7 Runtime Library module (`63` modules, `173` routines) is reconstructed and linked from source under `src/lib/`: `23` C modules and `40` hand-written MIPS assembly modules (BIOS A/B/C vector trampolines, memory-card low-level wrappers, C library stubs, and GTE register initialization):

| Library Directory | C Units | Assembly Units | Assembly Contents |
| --- | ---: | ---: | --- |
| `src/lib/api/` | `1` | `23` | BIOS `A0`/`B0`/`C0` system-call trampolines and pad patches (`a07.s`, `a08.s`, `a09.s`, `a12.s`, `a18.s`, `a19.s`, `a21.s`, `a23.s`, `a24.s`, `a25.s`, `a36.s`, `a37.s`, `a81.s`, `a91.s`, `c58.s`, `c68.s`, `c73.s`, `c114.s`, `chclrpad.s`, `l02.s`, `l03.s`, `l10.s`, `patch.s`). |
| `src/lib/card/` | `2` | `10` | Low-level memory card BIOS traps and card patches (`a74.s`, `a75.s`, `a76.s`, `a78.s`, `a79.s`, `a80.s`, `c112.s`, `c171.s`, `end.s`, `patch.s`). |
| `src/lib/c2/` | `0` | `5` | BIOS `A0`-vector C string/memory/printf stubs (`a63.s`, `c24.s`, `c39.s`, `c40.s`, `c63.s`). |
| `src/lib/gte/` | `0` | `2` | COP2/GTE matrix and geometry initialization patches (`msc00.s`, `patchgte.s`). |
| `src/lib/cd/`, `etc/`, `libpad/`, `press/` | `20` | `0` | Compiled Sony C modules (no assembly units). |

## Hardware-Operation Inline Assembly, File-Scope Thunks, and Headers

- **Hardware inline assembly (`include/psx_hw.h` and `src/`):** COP2/GTE inline operations (`mfc2`/`mtc2`/`ctc2`/`cfc2`/`cop2`), unaligned GPU ordering-table tag links (`lwl`/`swl`), hardware DMA/MMIO register definitions, and Scratchpad (`0x1f800000`) memory-barrier guards live in `include/psx_hw.h` and their owning C units.
- **File-scope assembly fallthrough thunks (`47` thunks across `21` C units):** Rather than paying a call frame to forward C/interrupt callbacks onto singleton state objects, `21` C units declare a file-scope `__asm__(".text\n...")` entry stub directly above a `.L_*_body` C function that shifts incoming arguments (`$a0`/`$a1` -> `$a1`/`$a2`), materializes the singleton pointer (`g_display_vsync_state`, `g_cd_stream_state`, `g_card_manager_state`, `g_pad_ports_state`, `g_overlay_archive_table`, etc.) into `$a0`, and falls straight through into the compiled body:
  - `src/RESIDENT/` (`43` thunks in `19` files): `display_state.c` (`9`), `cd_stream_driver.c` (`7`), `runtime_hooks.c` (`5`), `draw_entry.c` (`2`), `load_gtzip_tim.c` (`2`), `pad_port.c` (`2`), `resident_hooks.c` (`2`), `font_and_prim_render.c` (`2`), `volume_directory.c` (`2`), and `1` each in `card_op_busy.c`, `card_sector_transfer.c`, `card_vsync.c`, `cd_stream_seek.c`, `debug_text_and_gpu_utils.c`, `glyph_and_card_format.c`, `overlay_dispatch.c`, `runtime_hooks_tail.c`, `spu_dma.c`, and `spu_init_hardware.c`.
  - `src/OVL0_RACE/race_car_geometry_sound_and_sky.c` (`3` thunks: row-reveal task entry points).
  - `src/OVL4_GTMENU/gtmenu_state_accessor.c` (`1` thunk: `gtmenu_texture_stream_sector_callback`).
- **File-scope symbol aliases (`2` files):** `src/OVL1_TITLE/title_menu_dispatch.c` and `src/OVL2_ARCADE/arcade_work.c` bind overlay-local `g_screen_transition_state` aliases onto their overlay state globals via file-scope `.globl` directives.

These file-scope entry thunks and aliases are maintained directly in `src/` (distinct from the compiler-required C constructs catalogued in [kept-constructs.md](kept-constructs.md)).
