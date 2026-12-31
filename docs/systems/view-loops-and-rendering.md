# C++ view loops, double buffering, and COP2/GTE renderers

Gran Turismo 2 pairs a GNU C++ 2.8.1 screen-loop framework (18 polymorphic game classes compiled
with `-frtti -fno-exceptions -fvtable-thunks`) with eight hand-written MIPS/COP2 assembly renderers
(71,480 bytes of `.text` in main RAM across `RESIDENT` and `OVL0_RACE`) that stage their hot
transforms, ordering-table cursors, clip buffers, and midpoint subdivision stacks inside the
PlayStation's 1 KiB Scratchpad data RAM (`0x1F800000..0x1F8003FF`).

## GNU C++ 2.8.1 ABI and the 18-class view hierarchy

Game C++ units compile with `-fvtable-thunks` (4-byte vtable slots: offset-to-top, RTTI thunk
`__tf*`, virtual pointers), whereas `src/RESIDENT/rtti_cast.cpp` (`libgcc2` RTTI runtime:
`type_info`, `__user_type_info`, `__si_type_info`, `__class_type_info`) compiles without
`-fvtable-thunks` (8-byte classic GCC vtable entries plus DWARF2 `.eh_frame`), and
`src/RESIDENT/builtin_delete.c` routes `__builtin_delete()` to `heap_free()`. Under GCC 2.8.1's
pre-Itanium layout, `_vptr` sits after the data members of the base class that introduces virtuals
(`+0x00` for `ScreenViewLoop` and all 14 descendants, `+0x04` for `type_info`, and `+0x0C` for
`RaceMenuLoop`).

The 18 classes split into two inheritance trees (full diagram in [program-map.md](../program-map.md)):

1. `ScreenViewLoop` -> `psxViewLoop` -> `psxMovieLoop` (direct child) and
   `psxViewLoopDoubleBuffer` -> `VendorBootLogo`, `RaceViewLoop` (-> `RaceDevelopment`),
   `QuickMenu`, `PreQuickMenuIO`, `BaseMenu`, `ArcadeMenu`, `ArcadeRacingMenu`, `GTMenu`,
   `GTLoadingMenu`, and `GTBattleMenu`.
2. `RaceMenuLoop` -> `ArcadeRaceLoop` and `GranTurismoRaceLoop` (each composing `RaceViewLoop`,
   `PreQuickMenuIO`, and `QuickMenu` as value members).

## Double-buffered ordering tables, primitive pools, and PAL overscan

`psxViewLoop` (`src/RESIDENT/menu/psx_view_loop.cpp`) embeds a 32-byte `ViewOtPool`
(`src/RESIDENT/render/ordering_table.cpp`, `ot_pool.c`, `packet_pool.c`) and a 12-byte
`ViewPrimBuf` (`src/RESIDENT/render/prim_buffer.c`). Every frame overlaps CPU geometry generation
with GPU rasterization:

```mermaid
flowchart LR
    PREV["Frame N-1 OT finalized"] --> DMA2["ot_pool_end: GPU Linked-List DMA2 (gpu_start_linked_list_dma)"]
    DMA2 --> SWAP["ot_pool_swap + ot_pool_clear_half: DMA6 OTC reverse clear (ot_clear_dma)"]
    SWAP --> PRIM["prim_buf_reset: toggle bump cursor (g_prim_buf_ptr / g_prim_buf_end, 8 KiB 3D guard)"]
    PRIM --> BEG["ot_pool_begin: emit 0xE3/0xE4/0xE5 clip/offset per layer -> wait OTC (gpu_frame_reset)"]
    BEG --> DRAW["on_draw(): populate Frame N primitives into active OT"]
    DRAW --> FIN["ot_pool_finalize: splice clip + 0x01000000 (clear tex cache) + draw mode onto OT tail"]
    FIN --> SYNC["on_step: gpu_dma_sync + disp_wait_vsync(m_frame_interval) -> flip display + GPUSTAT field parity"]
```

`on_step()` synchronizes `gpu_dma_sync()` against `disp_wait_vsync(m_frame_interval)` (or defers
`gpu_wait_idle()` after VSync when `m_async_draw == 1` in `GTMenu` / `GTLoadingMenu`), flips the
display origin in `on_vsync()`, and synchronizes interlace field parity (`GPUSTAT` bit 31).

```timing
v1
title "Double-buffered psxViewLoop frame pacing (30 Hz NTSC, frame_interval = 2)"
caption "Each rendered frame overlaps GPU DMA2 rasterization of frame N-1 with DMA6 OTC clearing and CPU geometry generation for frame N."
unit "VSync ticks (16.67 ms NTSC)"
lane "CPU (psxViewLoop)"
lane "DMA6 (OTC clear)"
lane "DMA2 (GPU OT)"
lane "Display / VSync"
event "Display / VSync" at=0 label="VSync 0: flip buf 0"
span "CPU (psxViewLoop)" range=0.05..0.30 label="begin_draw" fill=light
span "DMA2 (GPU OT)" range=0.10..1.45 label="Rasterize frame N-1 OT" fill=solid
span "DMA6 (OTC clear)" range=0.16..0.32 label="Clear OT half N" fill=white
span "CPU (psxViewLoop)" range=0.32..1.35 label="on_update + on_draw (frame N)" fill=light
span "CPU (psxViewLoop)" range=1.35..1.50 label="ot_pool_finalize + gpu_dma_sync" fill=white
event "Display / VSync" at=1 label="VSync 1 (interval wait)"
span "CPU (psxViewLoop)" range=1.50..2.00 label="disp_wait_vsync(2)" fill=white
event "Display / VSync" at=2 label="VSync 2: flip buf 1"
span "CPU (psxViewLoop)" range=2.05..2.30 label="begin_draw (N+1)" fill=light
span "DMA2 (GPU OT)" range=2.10..3.45 label="Rasterize frame N OT" fill=solid
span "DMA6 (OTC clear)" range=2.16..2.32 label="Clear OT half N+1" fill=white
span "CPU (psxViewLoop)" range=2.32..3.35 label="on_update + on_draw (N+1)" fill=light
event "Display / VSync" at=3 label="VSync 3"
edge from="begin_draw" to="Rasterize frame N-1 OT" label="ot_pool_end"
edge from="begin_draw" to="Clear OT half N" label="ot_clear_dma"
edge from="Rasterize frame N-1 OT" to="ot_pool_finalize + gpu_dma_sync" label="DMA2 done"
edge from="VSync 2: flip buf 1" to="begin_draw (N+1)" label="apply_disp_offset"
```

### Per-view pool budgets and PAL video modes

| View class | Resolution | Primitive buffer | OT pool | PAL (50 Hz, 256p/512i) overscan behavior |
| --- | --- | ---: | ---: | --- |
| `VendorBootLogo` | 640×480i/512i | 768 KiB | 256 B | `m_scroll = 0` (16 on NTSC) to center 512-line logos. |
| `RaceViewLoop` | 320×240p/256p | 224 KiB (`0x38000`) | 68,144 B (`0x10a30`) | Full native 320×256p (`GT2_SCREEN_HEIGHT = 256`, mirror shifted +8 px). |
| `QuickMenu` / `BaseMenu` / `ArcadeMenu` | 352×480i/512i | 64–128 KiB | 5,040–68,160 B | Letterboxed to `y = 16, h = 480`. |
| `ArcadeRacingMenu` | 320×240p/256p | 400–408 KiB (`0x64000`/`0x66000`) | 176 KiB | Letterboxed to `y = 8, h = 240`. |
| `GTMenu` / `GTLoadingMenu` / `GTBattleMenu` | 512/352×480i/512i | 35–64 KiB | 9,024 B | Mild overscan crop `y = 4, h = 504`. |

`src/RESIDENT/render/display_state.c` sets GP1 bit 3 (`mode |= 8`) under `GT2_VIDEO_PAL`, shifts
the vertical display range by +21 scanlines (PAL base scanline 37 vs NTSC 16), and scales
horizontal dot-clock divisors `{ 10, 8, 5, 4, 7 }` across widths `{ 256, 320, 512, 640, 352 }`.
When `gpu_wait_command_ready()` (`src/RESIDENT/render/resident_font_and_math.c`) spins past timeout
`0x2efb44` without seeing `GPUSTAT` bit 26 (`0x4000000`), it invokes `gpu_reset()` to recover.

## `RaceMenuLoop`: GNU computed-`goto` state machine

`RaceMenuLoop::run()` (`src/OVL0_RACE/session/race_menu_loop.cpp`) sequences intro -> pre-race -> setup ->
race -> replay -> post-race -> results using GNU C label pointers (`void *prev`, `void *next` held
in `$s1`/`$s0`) and `goto *prev` / `goto *next` across 10 labeled states (`s_intro`, `s_pre_race`,
`s_setup_normal`, `s_race_normal`, `s_finish_normal`, `s_setup_alt`, `s_race_alt`, `s_finish_alt`,
`s_post_race`, `s_results`). Unoverridden virtual `step_*` hooks return `0`, which `resolve_state()`
replaces with sticky `m_default_action` (3 forward / 2 backward), letting `ArcadeRaceLoop` and
`GranTurismoRaceLoop` override only 5 of the 10 hooks.

## The eight COP2/GTE assembly renderers (71,480 B in main-RAM `.text`)

Every 3D polygon is transformed and emitted by eight hand-written MIPS/COP2 assembly routines
residing in main-RAM `.text` (four in `RESIDENT`, four in `OVL0_RACE`) that use Scratchpad RAM
(`0x1F800000..0x1F8003FF`) strictly as a zero-wait-state data workspace:

| Routine | Unit | Size | Role |
| --- | --- | ---: | --- |
| `render_packed_model_gte()` | `src/RESIDENT/render/model_render_gte.s` | 10,076 B | Unclipped vehicle body fast path (`RTPT`/`NCLIP` + 6-level subdivision) |
| `render_visible_model_part()` | `src/RESIDENT/render/model_part_render_gte.s` | 12,292 B | Frustum-clipped vehicle body and menu preview path |
| `render_shaded_quad_strip_gte()` | `src/RESIDENT/render/quad_strips.s` | 504 B | Tire-barrel shaded quad strips via `swc2` |
| `render_vehicle_model_with_clip_parameters()` | `src/RESIDENT/render/vehicle_clip_render_gte.s` | 1,528 B | Subtractive ground shadow (appends GP0 `0xE1000240` per polygon) |
| `race_render_unclipped_object_part()` | `src/OVL0_RACE/render/race_render_unclipped_object_part.s` | 9,764 B | Unclipped trackside objects fast path |
| `race_render_clipped_object_part()` | `src/OVL0_RACE/render/race_render_clipped_object_part.s` | 13,948 B | Frustum-clipped trackside objects path |
| `race_render_unclipped_sector_part()` | `src/OVL0_RACE/render/race_render_unclipped_sector_part.s` | 9,356 B | Unclipped road sectors (4 road-layer OT biases + 2-level mipmaps) |
| `race_render_clipped_sector_part()` | `src/OVL0_RACE/render/race_render_clipped_sector_part.s` | 14,012 B | Frustum-clipped road sectors (`LZCS`/`LZCR` + delay-slot `swc2`) |

### Per-pass Scratchpad workspace ownership (`0x1F800000..0x1F8003FF`)

PlayStation's 1 KiB Scratchpad RAM is never statically partitioned across subsystems: as documented
in `include/psx_scratchpad.h`, each simulation, menu, and rendering pass overlays its own
transient workspace structure at `0x1F800000`:

| Active pass | Struct / header | Footprint | Verified Scratchpad contents |
| --- | --- | ---: | --- |
| Car / shadow GTE renderers (`model_render_gte.s`, `model_part_render_gte.s`, `vehicle_clip_render_gte.s`) | `struct Frustum` (`include/render/resident_render_api.h`) | `+0x000..+0x3FF` | `+0x000..+0x053` `transform`, `eye`, `horizontal`/`vertical` frustum planes; `+0x054..+0x063` projection `center_x/y`, `focal`, `width`, `height`, `near_z` (`+0x62`); `+0x064..+0x077` `SP_OT` (`+0x64`), `SP_PRIM_OUT` (`+0x68`), `SP_PRIM_LIMIT` (`+0x6C`), `SP_VERT_CACHE` (`+0x70`), env-map output ptr (`+0x74`); `+0x078..+0x097` `scaled_t[3]` (`+0x78..+0x83`) and `scaled_m[5]` (`+0x84..+0x97`, loaded directly into `GTE_TRX..GTE_RT33` by `model_render_gte.s`); `+0x098..+0x09B` `tshift`/`mshift`; `+0x0E8..+0x327` 6-level subdivision stack or 14-node `ClipBuffer` |
| Track sector & object renderers (`race_render_*_part.s`) | `struct CourseRenderScratch` (`include/psx_scratchpad.h`) | `+0x000..+0x3F3` | `+0x000..+0x063` view matrix, origin, light, projection, `SP_WIDTH`/`HEIGHT`/`NEAR_Z`; `+0x064..+0x073` `SP_OT`, `SP_PRIM_OUT`, `SP_PRIM_LIMIT`, `SP_VERT_CACHE`; `+0x098..+0x09B` `SP_OBJECT_SHIFT` (`+0x98`) & `SP_SECTOR_SHIFT` (`+0x9A`); `+0x09C..+0x0E7` clip bucket/code/tex/input (`SP_CLIP_*`); `+0x0E8..+0x387` 6-level subdivision stack (`SP_SUBDIV_STACK`..`+0x387`); `+0x388..+0x3FF` area thresholds (`SP_SUBDIV_MAX_AREA`, `SP_TRI_AREA`, `SP_QUAD_AREA`), `SP_MIP`, `near_limit`/`far_limit`, billboard `yaw_sine`/`yaw_cosine` |
| Drivetrain & tire pass | `struct DriveScratch` (`DRIVE_SCRATCH`) | `892 B` (`+0x000..+0x37B`) | `+0x000` Q16 `dt`; `+0x004..+0x363` `cars[6]` (`144 B` each: 4 `DriveSlip` records, torque, speed, `inverse_mass`, resistance, scale, yaw/lateral slip); `+0x364..+0x37B` `flags[6][4]` |
| Wall & car contact pass | `struct ContactScratch` (`CONTACT_SCRATCH`) | `276 B` (`+0x000..+0x113`) | `+0x000` `dt`; `+0x004..+0x0B3` four `WallProbe` records (`WALL_PROBES`); `+0x0B4..+0x113` `delta[6][4]` impulse displacements |
| Five-pass suspension | `struct SpadSusp` (`SUSP_SCRATCH`) | `316 B` (`+0x000..+0x13B`) | `+0x000` `dt`; `+0x004..+0x13B` `car[6]` (`inv_scale`, `susp_len[4]`, `spring_f[4]`, `damper_f[4]`) |
| Wheel surface queries | `struct WheelSurfaceScratch` (`SURFACE_SCRATCH`) | `580 B` (`+0x000..+0x243`) | `+0x000` preceding word; `+0x004..+0x243` `queries[6][4]` (surface type/detail/flags, `track_node`, `pos[3]`, `height`) |
| GTMenu dyno & entry init | `gtmenu_init_car_entry()` (`src/OVL4_GTMENU/gtmenu_entries.c`) | `+0x000..+0x1C0+` | `+0x000` temporary `struct EntrySpec`; `+0x1C0` temporary `dyno[]` curve output |

```memory-map
v1
title "1 KiB Scratchpad render workspace (0x1F800000..0x1F800400)"
caption "Half-open [lo, hi) Scratchpad layout during 3D model and course rendering; non-rendering physics and menu passes repurpose the same 1 KiB block."
region 0x1F800000..0x1F800054 label="Camera transform, eye, and frustum planes" note="84 B: MATRIX transform, eye[3], horizontal/vertical planes" fill=light
region 0x1F800054..0x1F800064 label="Projection and viewport bounds" note="16 B: center_x/y, focal, width (+0x5E), height (+0x60), near_z (+0x62)" fill=white
region 0x1F800064..0x1F800078 label="OT, primitive cursor, and vertex cache" note="20 B: SP_OT, SP_PRIM_OUT, SP_PRIM_LIMIT, SP_VERT_CACHE, env ptr" fill=solid
region 0x1F800078..0x1F800098 label="Scaled GTE transform (scaled_t, scaled_m)" note="32 B: loaded into GTE TRX..TRZ (+0x78) and RT11..RT33 (+0x84)" fill=light
region 0x1F800098..0x1F80009C label="Depth shifts (tshift/mshift or object/sector)" note="4 B: +0x98/+0x9A shift halfwords" fill=white
region 0x1F80009C..0x1F8000E8 label="Clip staging (SP_CLIP_* / AABB corners)" note="76 B: bucket, code, tex, 64 B clip input" fill=white
region 0x1F8000E8..0x1F800388 label="Subdivision stack / 14-node ClipBuffer" note="672 B: 6-level affine midpoint stack (96 B frames) or ClipBuffer" fill=solid
region 0x1F800388..0x1F800400 label="Area thresholds, mip, and pass temporaries" note="120 B: MAX_AREA, TRI/QUAD_AREA, MIP, saved ptrs, billboard yaw" fill=light
marker at=0x1F800068 label="SP_PRIM_OUT (+0x68)"
marker at=0x1F800078 label="GTE TR/RT (+0x78)"
marker at=0x1F8000E8 label="SP_SUBDIV_STACK (+0xE8)"
marker at=0x1F800388 label="SP_SUBDIV_FIRST (+0x388)"
```

`TestModelBoundsClip()` (`src/RESIDENT/render/camera_frustum_and_matrices.c`) pipelines
`RTPS` + `MVMVA(LLM)` + `MVMVA(LCM)` across all 8 AABB corners. Entirely outside objects cull
immediately; entirely inside objects take the fast unclipped `RTPT` path; straddling objects take
the clipped path, pre-transforming vertices into 16-byte stack caches with 6-bit clip codes and 3D
camera-space signed-volume culling (`(V1 × V2) · V0` via GTE `OP`).

Every textured subdivision step (`|NCLIP| > MaxArea` or projection overflow) tests each split edge
with `NCLIP` and emits thin stitching triangles (`color - 0x08000000`) whenever integer rounding
opens a T-junction crack. Track sectors encode 4 road-layer OT biases (`+0/+16/+32/+48`) and a
2-level screen-area mipmap table; car bodies run an additive environment-reflection pass using
packed 10-bit vertex normals (`transform_packed_model_vectors_to_xy()`). Single primitives splice
into the OT via unaligned `lwl`/`swl` at byte `+2` (`PSX_OT_LINK`), while subdivision chains
pre-link consecutive packets in one instruction (`subu tag, next_pkt, 0x80000000 - (len << 24)`)
and roll back `g_prim_buf_ptr` on overflow. Both `model_render_gte.s` and
`race_render_unclipped_sector_part.s` retain an identical `jal gpu_dma_sync; nop` defect inside a
GT4 midpoint subdivision loop ([findings.md](../findings.md#stray-jal-gpu_dma_sync-inside-two-gte-gt4-renderers)).

Proof: `include/psx_scratchpad.h`, `include/render/resident_render_api.h`, `src/RESIDENT/menu/psx_view_loop.cpp`, `src/RESIDENT/menu/psx_view_loop_double_buffer.cpp`, `src/RESIDENT/render/ordering_table.cpp`, `src/RESIDENT/render/display_state.c`, `src/RESIDENT/render/camera_frustum_and_matrices.c`, `src/RESIDENT/render/model_render_gte.s`, `src/RESIDENT/render/model_part_render_gte.s`, `src/RESIDENT/render/quad_strips.s`, `src/RESIDENT/render/vehicle_clip_render_gte.s`, `src/OVL0_RACE/render/race_render_unclipped_object_part.s`, `src/OVL0_RACE/render/race_render_clipped_object_part.s`, `src/OVL0_RACE/render/race_render_unclipped_sector_part.s`, `src/OVL0_RACE/render/race_render_clipped_sector_part.s`, `src/OVL0_RACE/session/race_menu_loop.cpp`, `src/OVL4_GTMENU/gtmenu_entries.c`.
