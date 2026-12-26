# Where GT2 uses assembly

The clearest sign of hand scheduling is what happens **between** GTE commands.
A C function can issue `RTPS` through an intrinsic. That alone says little about
its origin. In the race renderers, the CPU writes the previous vertex while the
GTE projects the next one, keeps values live in the assembler temporary `$at`,
and uses MIPS load and branch delays as part of the algorithm. We reconstruct
those schedules in assembly. A matching image verifies the instructions, not
the original filenames, macros or authors' intentions.

## Race geometry: four paths, one GPU

[The course renderer](../src/OVL0_RACE/race_course_render.c) selects a path
for each visible part. The CPU and GTE build primitive packets and link them
into an ordering table. The **GPU** rasterizes them.

| Input | Inside the frustum | Intersects a clip plane |
| --- | --- | --- |
| Track sector | [Unclipped sector](../src/OVL0_RACE/race_render_unclipped_sector_part.s) | [Clipped sector](../src/OVL0_RACE/race_render_clipped_sector_part.s) |
| Trackside object | [Unclipped object](../src/OVL0_RACE/race_render_unclipped_object_part.s) | [Clipped object](../src/OVL0_RACE/race_render_clipped_object_part.s) |

The fast paths avoid building frustum masks. The clipped paths use `MVMVA`
with the GTE light and color matrices repurposed as plane coefficients. They
cache projected vertices and six-bit masks on the stack. The PS1's 1 KiB
scratchpad holds shared state, including the ordering-table pointer at `+100`,
packet cursor at `+104` and separate object and sector depth shifts at `+152`
and `+154`. The vertex cache would not fit there.

For a worked example, follow the projection loop in the clipped object path
(US Simulation, `0x8001C1E4`): stores from the preceding iteration sit between
`RTPS` and the reads of `IR1`–`IR3`. In the clipped sector path at `0x8002363C`,
`$at` holds the fixed-point value 4096 across three writes to the rotation
matrix diagonal. Scheduling these operations explicitly lets the CPU do useful
work during GTE latency without spilling that state or inserting a call.

The reconstruction names CPU registers and the separate COP2 data and control
banks. In both object files, four macros cover plain and textured triangles
and quads. Each expands twice, for flat and Gouraud shading. For example,
`plain_triangles` takes streams 0 and 2 (F3 and G3); the two calls specify
different live registers. There is no runtime shading switch in the inner loop.

## Small entries in C files

[psx_thunks.h](../include/psx_thunks.h) defines **47 fallthrough entries** in
21 C units: 43 in `RESIDENT`, three in `OVL0_RACE` and one in `OVL4_GTMENU`.
The entry must sit immediately above its body. It borrows the caller's return
address and needs neither a branch to that body nor a second stack frame.

* `cd_stream_seek_sector` shifts `$a1` left by 11 to convert sectors to bytes.
  At `0x8007AB74` in US Simulation that single instruction occupies four bytes;
  `cd_stream_seek_bytes` starts at `0x8007AB78`.
* `cd_stream_get_sector_address` spends eight bytes loading the state address
  into `$a0`. Entries that first move incoming arguments to the right are
  longer. The local `overlay_load_by_index` moves `$a0` to `$a1` before loading
  the archive address; it does not export a global label.

**Compiler check.** We put each ordinary C wrapper immediately before its
externally visible callee in the same file and compiled at `-O2 -G0`:

| Wrapper expression | CC1PSX 2.8.1 | CC1PSX 2.95.2 |
| --- | --- | --- |
| `return body(&state, n);` | `jal body`, address low half in delay slot | Same |
| `return bytes(out, lba << 11, size);` | `jal bytes`, shift in delay slot | Same |

Both compilers allocated a 24-byte frame, saved and restored `$ra`, and issued
a separate return. Neither produced the branch-free entry. This tests those
wrappers, not every possible C spelling. Keeping the short entries avoids
extra code in RAM even where the argument setup fits in a call delay slot.

## The inflater changes stacks

[The inflater](../src/RESIDENT/inflate_stream.c) saves the caller with
`setjmp`. Four bytes after the state align the pool at workspace offset
`0x50`; 1,536 entries later the stack starts at `0x3050`. The dedicated
`PSX_START_INFLATE` macro in [psx_intrinsics.h](../include/psx_intrinsics.h)
saves `$sp` in `$v1` and installs `&workspace->stack[1003]` in the delay slot
of `jal inflate_stream_worker`. The worker thus enters on its own stack.
Suspension and completion return via `longjmp` with values 1 and 2 respectively,
not by returning through that call site.

## Other boundaries

The four race units and these fourteen `src/RESIDENT/` units account for the
18 non-library assembly code files:

| Units | Machine contract |
| --- | --- |
| `model_render_gte.s`, `model_part_render_gte.s`, `quad_strips.s`, `vehicle_clip_render_gte.s` | Packed model passes, clipped parts, strip and shadow packet generation share GTE and scratchpad state. |
| `matrix_gte.s` | Splits long vectors across three GTE inputs and combines differently shifted matrix products. |
| `crt0.s`, `setjmp.s` | Save and restore registers and stack pointers outside ordinary C prologues. |
| `dma_wait.s`, `card_events.s` | Six channel selectors and nine event-mask entries each converge on a shared body. |
| `gpu_vram_move.s`, `cd_get_sector.s` | Two entries feed one GP0 writer; the CD entry jumps directly to `CdGetSector` without linking. |
| `sound_voice_alloc.s`, `sound_voice_control.s`, `sound_voice_mute.s` | Use `$at` for the 40-byte voice stride and commit state or release a lock in return delay slots. |

`overlay_exports.s` retains linker references and contributes no instructions.
The [Sony library inventory](building.md#sony-runtime-library-mix) accounts for
40 separate assembly modules. Compiled code uses [gte_inline.h](../include/gte_inline.h)
for COP2 transfers and commands, `psx_intrinsics.h` for processor operations
and [psx_hw.h](../include/psx_hw.h) for memory-mapped hardware.

The same evidence rule applies to the compiler front end. Of 16 classless
C++ units tested as C, **11 matched** and now use `.c`. The other five retain
`CC1PLPSX.EXE`: three changed instruction sequences and two changed literal
or pointer layout. See the [per-unit measurements](building.md#which-classless-units-need-c).
