# C++ View Loops, Double Buffering, and COP2/GTE Renderers

Gran Turismo 2 pairs a native **GNU C++ 2.8.1** screen-loop framework (`18` polymorphic game classes compiled with `-frtti -fno-exceptions -fvtable-thunks`) with **eight hand-tuned MIPS/COP2 assembly renderers (`71,480` bytes)** executing out of the PlayStation's 1 KiB Scratchpad RAM (`0x1F800000..0x1F8003FF`).

## GNU C++ 2.8.1 ABI and the 18-Class View Hierarchy

- **Dual vtable ABI in `RESIDENT`:** Game C++ units compile with `-fvtable-thunks` (4-byte vtable slots: offset-to-top, RTTI thunk `__tf*`, virtual pointers). `src/RESIDENT/rtti_cast.cpp` (`libgcc2` RTTI runtime: `type_info`, `__user_type_info`, `__si_type_info`, `__class_type_info`) compiles without `-fvtable-thunks` (8-byte classic GCC vtable entries + DWARF2 `.eh_frame`), and `src/RESIDENT/builtin_delete.c` routes `__builtin_delete` straight to `heap_free()`.
- **Pre-Itanium `_vptr` placement:** GCC 2.8.1 places `_vptr` after the data members of the base class that introduces virtuals (`+0x00` for `ScreenViewLoop` and all 14 descendants; `+0x04` for `type_info`; `+0x0C` for `RaceMenuLoop`).
- **Two class trees:**
  1. `ScreenViewLoop` -> `psxViewLoop` -> `psxMovieLoop` (direct child) and `psxViewLoopDoubleBuffer` -> `VendorBootLogo`, `RaceViewLoop` (-> `RaceDevelopment`), `QuickMenu`, `PreQuickMenuIO`, `BaseMenu`, `ArcadeMenu`, `ArcadeRacingMenu`, `GTMenu`, `GTLoadingMenu`, and `GTBattleMenu`.
  2. `RaceMenuLoop` -> `ArcadeRaceLoop` and `GranTurismoRaceLoop` (each composing `RaceViewLoop`, `PreQuickMenuIO`, and `QuickMenu` as value members).

## Double-Buffered Ordering Tables, Primitive Pools, and PAL Overscan

`psxViewLoop` (`src/RESIDENT/psx_view_loop.cpp`) embeds a 32-byte `ViewOtPool` (`src/RESIDENT/ordering_table.cpp`, `ot_pool.c`, `packet_pool.cpp`) and 12-byte `ViewPrimBuf` (`src/RESIDENT/prim_buffer.cpp`). Every frame executes asynchronously across CPU and GPU:

1. **`ot_pool_end()`** launches GPU Linked-List DMA (`DMA2`, `gpu_start_linked_list_dma`) for **frame `N - 1`** while the CPU prepares frame `N`.
2. **`ot_pool_swap()` + `ot_pool_clear_half()`** toggles the OT half and fires **DMA Channel 6 (OTC)** reverse clear (`ot_clear_dma`).
3. **`prim_buf_reset()`** toggles the primitive bump allocator (`g_prim_buf_ptr` / `g_prim_buf_end`, reserving an 8 KiB overflow guard during 3D rendering).
4. **`ot_pool_begin()`** emits per-layer `0xE3`/`0xE4`/`0xE5` clip/offset packets clamped to `g_draw_bounds`, waits for OTC completion (`gpu_frame_reset`), runs `on_draw()`, and **`ot_pool_finalize()`** splices each layer's clip packet and `0x01000000` (clear texture cache) + draw mode onto the OT tail.
5. **`on_step()`** synchronizes `gpu_dma_sync()` against `disp_wait_vsync(m_frame_interval)` (or defers `gpu_wait_idle()` after VSync when `m_async_draw == 1` in `GTMenu` / `GTLoadingMenu`), flips display origin in `on_vsync()`, and syncs interlace field parity (`GPUSTAT` bit 31).

### Per-View Pool Budgets and PAL Video Modes

| View Class | Mode | Primitive Buffer | OT Pool | PAL (`50` Hz, `256p`/`512i`) Overscan Behavior |
| --- | --- | ---: | ---: | --- |
| `VendorBootLogo` | `640×480i/512i` | `768` KiB | `256` B | `m_scroll = 0` (`16` on NTSC) to center 512-line logos. |
| `RaceViewLoop` | `320×240p/256p` | `224` KiB | `68,144` B | Full native `320×256p` (`GT2_SCREEN_HEIGHT = 256`, mirror shifted `+8` px). |
| `QuickMenu` / `BaseMenu` / `ArcadeMenu` | `352×480i/512i` | `64`–`128` KiB | `4,704`–`68,160` B | Letterboxed to `y = 16, h = 480`. |
| `ArcadeRacingMenu` | `320×240p/256p` | `400`–`408` KiB | `176` KiB | Letterboxed to `y = 8, h = 240`. |
| `GTMenu` / `GTLoadingMenu` / `GTBattleMenu` | `512`/`352×480i/512i` | `35`–`64` KiB | `9,024` B | Mild overscan crop `y = 4, h = 504`. |

`src/RESIDENT/display_state.c` sets GP1 bit 3 (`mode |= 8`) under `GT2_VIDEO_PAL`, shifts vertical range by `+21` scanlines (PAL base scanline `37` vs NTSC `16`), and scales horizontal clocks by `{ 10, 8, 5, 4, 7 }` across widths `{ 256, 320, 512, 640, 352 }`.

## `RaceMenuLoop`: GNU Computed-`goto` State Machine

`RaceMenuLoop::run()` (`src/OVL0_RACE/race_menu_loop.cpp`) sequences intro -> pre-race -> setup -> race -> replay -> post-race -> results using GNU C label pointers (`void *prev`, `void *next` held in `$s1`/`$s0`) and `goto *prev` / `goto *next` across 10 labeled states (`s_intro`, `s_pre_race`, `s_setup_normal`, `s_race_normal`, `s_finish_normal`, `s_setup_alt`, `s_race_alt`, `s_finish_alt`, `s_post_race`, `s_results`). Unoverridden virtual `step_*` hooks return `0`, which `resolve_state()` replaces with sticky `m_default_action` (`3` forward / `2` backward), allowing `ArcadeRaceLoop` and `GranTurismoRaceLoop` to override only 5 of the 10 hooks.

## The Eight COP2/GTE Scratchpad (`0x1F800000`) Renderers (`71,480` B)

Every 3D polygon is rendered by eight hand-written assembly routines (`4` in `RESIDENT`, `4` in `OVL0_RACE`):
- **Vehicles & shadows (`RESIDENT`):** `render_packed_model_gte` (`10,076` B, unclipped car body), `render_visible_model_part` (`12,292` B, clipped car body/preview), `render_shaded_quad_strip_gte` (`504` B, tire barrels), `render_vehicle_model_with_clip_parameters` (`1,528` B, subtractive ground shadow appending GP0 `0xE1000240` after every polygon).
- **Track & trackside objects (`OVL0_RACE`):** `race_render_unclipped_object_part` (`9,764` B), `race_render_clipped_object_part` (`13,948` B), `race_render_unclipped_sector_part` (`9,356` B), `race_render_clipped_sector_part` (`14,012` B).

### Shared Scratchpad Arena and Geometry Techniques

- **1 KiB Scratchpad (`0x1F800000..0x1F8003FF`):** Holds the active 3×3+T matrix (`+0x000`), eye position (`+0x020`), horizontal/vertical frustum plane matrices loaded into GTE `LLM`/`LCM` (`+0x02C..+0x053`), projection center/focal/near-Z (`+0x054..+0x063`), OT/packet pointers (`+0x064..+0x077`), depth shifts (`+0x078..+0x09B`), and a **`576`-byte dual-use arena (`+0x0E8..+0x327`)** shared between a **6-level recursive affine texture subdivision stack (`6 × 96` B)** and a **14-node circular doubly-linked 3D Sutherland-Hodgman `ClipBuffer`** (`clip_and_emit_polygon`, `ClipAndSubmitGouraudPolygon`).
- **Two-stage AABB & frustum dispatch (`src/RESIDENT/camera_frustum_and_matrices.c`):** `TestModelBoundsClip` pipelines `RTPS` + `MVMVA(LLM)` + `MVMVA(LCM)` across all 8 AABB corners. Entirely outside objects cull immediately; entirely inside objects take the fast unclipped `RTPT` path; straddling objects take the clipped path, pre-transforming vertices into 16-byte stack caches with 6-bit clip codes and exact 3D camera-space signed-volume culling (`(V1 × V2) · V0` via GTE `OP`).
- **T-junction crack stitching & mipmaps:** Every textured subdivision step (`|NCLIP| > MaxArea` or projection overflow) tests each split edge with `NCLIP` and emits thin stitching triangles (`color - 0x08000000`) whenever integer rounding opens a gap. Track sectors encode 4 road-layer OT biases (`+0/+16/+32/+48`) and a 2-level screen-area mipmap table; car bodies run an extra additive environment-reflection pass using packed 10-bit vertex normals (`transform_packed_model_vectors_to_xy`).
- **Zero-overhead OT chains:** Single primitives splice via unaligned `lwl`/`swl` at byte `+2`; subdivision chains pre-link consecutive packets in one instruction (`subu tag, next_pkt, 0x80000000 - (len << 24)`) and roll back `g_prim_buf_ptr` cleanly on overflow.
- **Preserved retail quirk:** Both `model_render_gte.s` and `race_render_unclipped_sector_part.s` contain a copy-pasted `jal gpu_dma_sync; nop` instead of `cfc2 $2, $31` inside a GT4 midpoint subdivision loop ([findings.md](../findings.md)).
