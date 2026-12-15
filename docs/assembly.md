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
| `src/RESIDENT/model_render_gte.s` | `render_packed_model_gte` | `12,188` B | Resident packed car/object model renderer (`GT3`/`GT4`/`G3`/`G4` + specular/environment passes). |
| `src/RESIDENT/model_part_render_gte.s` | `render_visible_model_part` | `14,912` B | Resident LOD car/wheel/shadow part renderer with per-primitive clipping and 6-level affine subdivision. |
| `src/RESIDENT/quad_strips.s` | `render_shaded_quad_strip_gte` | `664` B | Resident Gouraud-shaded quad-strip renderer (road ribbons, light shafts, UI overlays). |
| `src/RESIDENT/vehicle_clip_render_gte.s` | `render_vehicle_model_with_clip_parameters` | `1,940` B | Resident frustum/near-plane clipped vehicle sub-mesh renderer. |
| `src/OVL0_RACE/race_render_unclipped_sector_part.s` | `race_render_unclipped_sector_part` | `5,672` B | Fast-path unclipped track sector geometry renderer. |
| `src/OVL0_RACE/race_render_clipped_sector_part.s` | `race_render_clipped_sector_part` | `9,348` B | Near-plane clipped track sector geometry renderer with dynamic triangle/quad splitting. |
| `src/OVL0_RACE/race_render_unclipped_object_part.s` | `race_render_unclipped_object_part` | `11,172` B | Fast-path unclipped trackside object and crowd renderer. |
| `src/OVL0_RACE/race_render_clipped_object_part.s` | `race_render_clipped_object_part` | `15,584` B | Near-plane clipped trackside object renderer. |

## Sony PsyQ Runtime Library Assembly (`40` Units in `src/lib/`)

Every linked Sony PsyQ 4.6 / 4.7 Runtime Library module (`63` modules, `173` routines) is reconstructed and linked from source under `src/lib/`: `23` C modules and `40` hand-written MIPS assembly modules (BIOS A/B/C vector trampolines, memory-card low-level wrappers, C library stubs, and GTE register initialization):

| Library Directory | C Units | Assembly Units | Assembly Contents |
| --- | ---: | ---: | --- |
| `src/lib/api/` | `1` | `23` | BIOS `A0`/`B0`/`C0` system-call trampolines (`a07.s`, `a08.s`, `a11.s`, `a17.s`, `a23.s`, `a40.s`, `a42.s`, `a43.s`, `a44.s`, `a49.s`, `a53.s`, `a54.s`, `a55.s`, `a56.s`, `a59.s`, `a60.s`, `a63.s`, `a68.s`, `a71.s`, `a72.s`, `a74.s`, `a75.s`, `a91.s`). |
| `src/lib/card/` | `2` | `10` | Low-level memory card BIOS traps (`c170.s`, `c171.s`, `c172.s`, `c173.s`, `c174.s`, `c175.s`, `c176.s`, `c177.s`, `c178.s`, `c180.s`). |
| `src/lib/c2/` | `0` | `5` | BIOS `A0`-vector C string/memory/printf stubs (`c029.s`, `c036.s`, `c042.s`, `c043.s`, `c063.s`). |
| `src/lib/gte/` | `0` | `2` | COP2/GTE matrix and geometry register setup (`geo_00.s`, `mtx_00.s`). |
| `src/lib/cd/`, `etc/`, `libpad/`, `press/` | `20` | `0` | Compiled Sony C modules (no assembly units). |

## Hardware-Operation Inline Assembly and Headers

Hardware register I/O, COP2/GTE inline operations (`mfc2`/`mtc2`/`ctc2`/`cfc2`/`cop2`), unaligned load/store GPU tag links (`lwl`/`swl`), and the 30 C-to-C++ singleton callback entry thunks (which materialize a singleton pointer in `$a0` before falling through into the compiled body) are documented alongside compiler-required constructs in [kept-constructs.md](kept-constructs.md) and header definitions under `include/`.
