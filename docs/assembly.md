# Assembly provenance

The tree contains 387 source units: 328 compiled C or C++ units, 18 retained game assembly units, one zero-instruction linker export unit, and 40 Sony PsyQ library assembly units. A matching byte stream proves the output, not the original source language. The 18 retained game units fall into four evidence classes; the linker export is a separate structured bridge.

## Game assembly

| Unit | Category | Binary role |
| --- | --- | --- |
| `src/RESIDENT/crt0.s` | `abi_trampoline_or_crt` | Startup saves the BIOS register set at `crt0_resident_entry()` (`0x8005d600`, 224 bytes), clears the BSS span, initializes the heap and hardware, calls `resident_main()`, then restores the saved context. |
| `src/RESIDENT/setjmp.s` | `abi_trampoline_or_crt` | `setjmp()` (`0x8007ad58`, 56 bytes) stores `$ra`, `$sp`, `$fp`, `$s0`–`$s7`, and `$gp`; `longjmp()` (`0x8007ad90`, 56 bytes) restores them and returns the supplied value. These are ABI primitives with no C call-frame equivalent in the target source. |
| `src/RESIDENT/cd_get_sector.s` | `abi_trampoline_or_crt` | `cd_get_sector()` (`0x8007cfd4`, 8 bytes) is only `j CdGetSector` plus its delay-slot `nop`. It is a forwarding entry, not evidence of a handwritten CD algorithm. |
| `src/RESIDENT/matrix_gte.s` | `hardware_isa_only` | `TransformLongVector3x3Add()` (`0x8008220c`) splits long coordinates into low, middle, and high contributions, writes GTE vector registers with `mtc2`, and reads `IR1`–`IR3` and `MAC1`–`MAC3` with `mfc2`. The three contribution passes and GTE register contract are the boundary. |
| `src/RESIDENT/model_render_gte.s` | `hardware_isa_only` | `render_packed_model_gte()` (`0x80061798`, 10,076 bytes) keeps projected vertices and colors in COP2 registers while issuing `mtc2`, `mfc2`, and `swc2` schedules for F3, F4, G3, and G4 packets. |
| `src/RESIDENT/model_part_render_gte.s` | `hardware_isa_only` | `render_visible_model_part()` (`0x80063ef4`, 12,292 bytes) interleaves vertex loads, COP2 transfers, depth tests, and packet stores across its primitive paths. The `mfc2` reads of `IR1`–`IR3`, `SXY2`, and `MAC0` are part of the inner-loop contract. |
| `src/RESIDENT/quad_strips.s` | `hardware_isa_only` | `render_shaded_quad_strip_gte()` (`0x80066ef8`, 504 bytes) uses the GTE color and screen-coordinate registers directly and emits packet words with `swc2`. Its strip loop cannot be expressed as a PS1 C operator sequence without a COP2 intrinsic boundary. |
| `src/RESIDENT/vehicle_clip_render_gte.s` | `hardware_isa_only` | `render_vehicle_model_with_clip_parameters()` (`0x80067a0c`, 1,528 bytes) projects vertices, computes four signed plane distances from `IR1`–`IR3`, and branches to clipped or unclipped packet paths while the COP2 values remain live. |
| `src/OVL0_RACE/race_render_unclipped_object_part.s` | `hardware_isa_only` | `race_render_unclipped_object_part()` (`0x80019b58`, 9,764 bytes) runs the fast object path with `mtc2`/`mfc2` projection and `swc2` packet writes. |
| `src/OVL0_RACE/race_render_clipped_object_part.s` | `hardware_isa_only` | `race_render_clipped_object_part()` (`0x8001c17c`, 13,948 bytes) saves COP2 screen, color, and clip values into the stack clip record before `ClipAndSubmitGouraudPolygon()`. |
| `src/OVL0_RACE/race_render_unclipped_sector_part.s` | `hardware_isa_only` | `race_render_unclipped_sector_part()` (`0x8002106c`, 9,356 bytes) uses GTE projection results in the sector fast path and writes the resulting primitive fields directly from COP2 registers. |
| `src/OVL0_RACE/race_render_clipped_sector_part.s` | `hardware_isa_only` | `race_render_clipped_sector_part()` (`0x800234f8`, 14,012 bytes) uses GTE `LZCS`/`LZCR`, reuses the color and screen-coordinate banks for clipping, and has an explicit delay-slot witness: `beqz \v0,3f` carries `swc2 \GTE_SXY2,8+2*\step(\a1)` in its slot. |
| `src/RESIDENT/sound_voice_alloc.s` | `handwritten_asm_proven` | `voice_alloc()` (`0x8007a938`, 348 bytes) computes the 44-byte voice stride as `((index * 5) * 8)`, scans 24 locked slots, and commits the selected handle in a return delay slot. `voice_start()` (`0x8007aa94`, 128 bytes) is a second exported entry in the same unit and writes the SPU register block with a final `sw` in the return delay slot. |
| `src/RESIDENT/sound_voice_control.s` | `handwritten_asm_proven` | `voice_set_priority()` (`0x8007a614`, 84 bytes), `voice_set_pitch()`, `voice_set_volume()`, `voice_key_off()`, and `voice_release()` share lock acquisition and release schedules. Each routine keeps the handle comparison, lock byte, and state commit in a fixed delay-slot arrangement across the exported entries. |
| `src/RESIDENT/sound_voice_mute.s` | `handwritten_asm_proven` | `sound_voice_set_mute_flag()` shares the same lock-byte protocol and writes the global dirty flag only on the owned-handle path. The return delay slot releases the saved lock byte. |
| `src/RESIDENT/gpu_vram_move.s` | `handwritten_asm_proven` | `gpu_submit_vram_move()` (`0x800810f8`) stamps GP0 command `0x80000000` and tail-jumps to `gpu_write_gp0_words()`. `gpu_submit_packet_words()` (`0x80081108`, 8 bytes) loads the packet count from byte `+3`, advances the packet pointer, and falls through into the shared GP0 writer without a return instruction. |
| `src/RESIDENT/card_events.s` | `compiler_unresolved` | `card_event_flag_handlers()` is a nine-entry flag table whose first eight entries use `j .Lcard_event` with a different delay-slot bit constant and whose ninth entry enters the shared body directly. The table is byte matched, but the binary does not by itself prove handwritten origin. |
| `src/RESIDENT/dma_wait.s` | `compiler_unresolved` | Five DMA channel entries select channels 0–4 and converge on one MMIO polling loop; `gpu_frame_reset()` selects channel 6. The channel constants and the shared `beq` delay slots are retained, but this alone is not a handwriting witness. |

`src/RESIDENT/overlay_exports.s` is a separate structured-data linker bridge: it contains external export declarations used by overlay links and emits no instructions.

The four race renderers are the clearest hardware boundary. In the clipped sector path, `LZCS`/`LZCR`, COP2 screen registers, and a store in a branch delay slot form one schedule; in the object paths, `RGB0`–`RGB2`, `SXY0`–`SXY2`, and stack clip records are interleaved before the polygon call. The assembly classification does not claim that every unusual instruction order was handwritten.

## Standard-library and runtime assembly

The 40 units under `src/lib/` are kept separate from game provenance. They are Sony PsyQ Runtime Library modules, not reconstructed game algorithms:

| Library area | Units | Provenance |
| --- | ---: | --- |
| `src/lib/api/` | 17 | PsyQ `LIBAPI` startup, pad, interrupt, and utility modules. |
| `src/lib/c2/` | 5 | PsyQ `LIBC2` low-level runtime modules. |
| `src/lib/card/` | 9 | PsyQ `LIBCARD` card protocol and event modules. |
| `src/lib/gte/` | 2 | PsyQ `LIBGTE` geometry support modules. |
| `src/lib/` patches and remaining SDK units | 7 | Period SDK patch and support objects, retained under their archive recipes. |

The exact archive members, release recipes, and hashes are recorded in [docs/building.md](building.md) and [docs/build-identities.md](build-identities.md). Library provenance is not evidence that a same-shaped game unit came from the SDK.

## Hardware boundary in C

COP2 operations are confined to [include/gte_inline.h](../include/gte_inline.h), processor operations to [include/psx_intrinsics.h](../include/psx_intrinsics.h), and hardware declarations to [include/psx_hw.h](../include/psx_hw.h). Two source files retain narrow non-hardware assembly declarations because their link contracts require them: `src/OVL1_TITLE/title_menu_dispatch.c` aliases one global symbol, and `src/OVL4_GTMENU/gtmenu_state_accessor.c` names a fallthrough label. These are separate from the GTE intrinsic header and are not counted as retained assembly units.

## What remains open

`compiler_unresolved` is a provenance classification, not a byte mismatch. The current source reproduces the declared executable bytes; it does not prove whether the card-event or DMA source was originally assembly or compiler output. Short forwarding stubs such as `cd_get_sector.s` remain classified by their ABI action rather than being described as handwritten algorithms.
