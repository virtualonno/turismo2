# Track sectors, sky dome, lighting, and car rendering

Above the eight assembly polygon rasterizers sits a C rendering orchestration layer in `OVL0_RACE`
(`race_course_pack.c`, `race_sector_transform_and_reloc.c`, `race_texture_load.c`,
`race_course_render.c`, `race_car_geometry_sound_and_sky.c`, `race_view_setup.c`,
`race_simulation_and_audio.c`, and `race_draw_timer.cpp`). It relocates inflated course packs in
place, dynamically shifts GTE sector matrices to prevent 16-bit coordinate overflow across multi-
kilometer circuits, draws the sky dome and billboard trees, composites per-course car CLUT lighting
banks and aftermarket wheels, and manages split-screen and rear-view mirror passes.

## Course pack loading and in-place pointer relocation

At race startup, `race_load_course_assets_once()` (`src/OVL0_RACE/render/race_texture_load.c`) inflates
four asset groups into `g_race_context`:

1. **Course code icon (`race_load_course_code_texture`):** Inflates the course emblem into
   `state + 0xe5700` (borrowing the primitive buffer before rendering begins) and uploads its CLUT
   at `(368, 508, 16×1)` and image at `(576, 144, 24×96)`.
2. **Main course TIMs and geometry (`race_load_course_assets`):** Inflates the course TIM pack into
   `state + 0xb534`, uploads all textures with `race_load_tim_pack()`, then inflates the geometry
   pack over `state + 0xb534` and calls `race_relocate_course_pack()` (`src/OVL0_RACE/course/race_course_pack.c`).
3. **Auxiliary course pack (`race_load_auxiliary_course_pack`):** Uploads sky/auxiliary TIMs and
   inflates auxiliary geometry into `state + 0x5d34`.
4. **Course sprites and randomized billboards (`race_load_course_sprite_textures`,
   `race_load_randomized_course_textures`):** Uploads smoke/dust/headlight sprite sheets (selecting
   tarmac, dusk/night, or rally variants from `course_entry->flags & 3`) and populates 19 trackside
   billboard VRAM slots across 5 `race_texture_groups` (`{ 7, 3, 4, 2, 3 }` slots at
   `x = 640..688`).

`race_relocate_course_pack()` converts relative offsets inside the inflated course binary into live
PlayStation pointers across five structures: the doubly-linked `TrackNode` ring and its 4×4
`FaceGrid` cells (`race_relocate_course_node_table()`), trackside object LOD tables with
pre-squared distance thresholds (`race_relocate_model_lod_directory()`, calling
`model_lod_square_distance_thresholds()`), sector offset directories
(`race_relocate_course_offset_directory()`), 33 object-list pointers, and `sect20`
(`race_setup_course_section20()`).

### Seeded billboard selection and regional texture blacklists

When `!(course_entry->flags & 0x40)`, `race_load_randomized_course_textures()` inflates
`GT2_VOL_RACE_TEXTURES`, matches `profile_name` (defaulting to `"General01"`), seeds
`next_seeded_random()` from `disp_wait_vsync(-1)` (persisted inside `g_race_block_base + 0xbf7c`
so replays reproduce the exact billboards), shuffles each group's slots, and skips region-blocked
candidate IDs: `{ 0, 30, 33, 76 }` in Japan (`GT2_LOCALE_JP`), `{ 19 }` in North America, and
`{ 20 }` in Europe (`GT2_LOCALE_EU`), filling any remaining slots from the group's fallback TIM.

## Dynamic sector scaling, trackside objects, and sky dome

```mermaid
flowchart TD
    FRAME["race_render_frame (race_view_setup.c): single screen + optional mirror OR 2P split screen"] --> SKY["Sky dome (race_car_geometry_sound_and_sky.c): zero TRX/TRY/TRZ, double-buffered F3/G3/FT3/GT4 sky batches"]
    SKY --> SEC["Sector pass (race_course_render.c): visibility_list -> race_setup_sector_gte_transform (shift 0..2) -> unclipped/clipped sector GTE .s"]
    SEC --> OBJ["Trackside objects (race_render_course_object_list): scaled squared-distance LOD -> object GTE .s + tree billboards & course lights"]
    OBJ --> CARS["Vehicles (race_render_car_lod_for_view): octagonal L-inf distance sort -> LOD/gloss -> render_vehicle_model_lod"]
    CARS --> FX["Particles & fade pool (race_draw_timer.cpp: 256-slot SpriteEntry pool; suppressed if frame_interval < 2)"]
```

- **Dynamic GTE coordinate shift (`race_setup_sector_gte_transform()`,
  `src/OVL0_RACE/course/race_sector_transform_and_reloc.c`):** Because the GTE's 16-bit vertex registers
  overflow on large courses, each visible sector computes 64-bit squared distance plus
  `sectorRadius^2`, picks a left-shift factor `shift` in `0..2` against `1LL << 50`, scales the 3×3
  rotation matrix via `matrix3x3_shift_left()`, aligns the sector origin to 4 MiB blocks
  (`origin & -4194304`), rotates `(state + aligned_origin) >> 10` through `GTE_RTIR_N1()`, and
  writes `TRX`/`TRY`/`TRZ`.
- **Tree billboards and lights (`src/OVL0_RACE/render/race_course_render.c`):** Trackside object and
  sector lists carry `tree_count` billboard records and `light_count` `CourseLightRecord` entries
  (20 B each, emitting headlight/lamp glow quads). Because tree billboards temporarily borrow the
  GTE light matrix (`LLM`) for yaw-aligned camera facing, `race_finish_tree_batch()` publishes the
  updated `spad->primitive` cursor and immediately restores all five `light_matrix` words into
  COP2 `LIGHT0..LIGHT4`.
- **Sky dome (`src/OVL0_RACE/render/race_car_geometry_sound_and_sky.c`):** `race_clear_sky_translation()`
  zeros `TRX`/`TRY`/`TRZ` so the sky sits at infinity. `draw_sky_f3`, `draw_sky_g3`, `draw_sky_ft3`,
  and quad batches alternate `race_sky_primitive_buffer_index` (`^= 1`), project directly with
  `GTE_RTPT_B()` / `GTE_GET_SXY012_RTPS_NR()`, cull vertices with negative `FLAG` or offscreen
  sign-bit intersection `(sxy_and & 0x80008000)`, and splice packets into the far OT bucket with
  `ADD_PRIM24`.

## Vehicle CLUT lighting, custom wheels, LOD, and gloss

`race_prepare_car_render_resources()` (`src/OVL0_RACE/render/race_view_setup.c`) allocates six 20 KiB
(`0x5000` B) car model buffers inside `g_race_context + 0xb6394` and assigns VRAM texture slots
descending from slot `26` down to `21`:

- **Night/day model variant:** Reads `palette_config->variant_flags & 1` from `get_course_entry()`
  and adds `<< 1` (`+2`) to `car_resource_index` on night courses so lit headlight geometry loads.
- **Aftermarket wheel compositing:** If `load_wheel_file_by_code()` succeeds for the car's equipped
  wheel code, it copies the 32-byte wheel CLUT into `palette_entry` and uploads the wheel TIM onto
  the car's texture page via `place_tim_on_texture_page()`.
- **Four-bank course-adjusted CLUTs:** Loops `palette_index = 0..3`, blending the car's 256-entry
  paint CLUT against three course ambient/lighting RGB888 colors (`blend_masked_clut_256()`) for
  banks 0..2 and clearing bank 3 to black (for shadows/night silhouettes), uploading each with
  `transfer_texture_page_clut_bank()`.
- **Per-frame LOD, distance sort, and dirt gloss (`race_render_car_lod_for_view()`,
  `src/OVL0_RACE/render/race_simulation_and_audio.c`):** Computes an octagonal 3D distance approximation
  `max + (mid >> 1) + (min >> 2)`, overlaps hardware division (`MIPS_DIV_START`) for audio
  attenuation with back-to-front insertion sorting into `g_race_context.sorted`, chooses dominant
  surface detail (`road`/`grass`/`gravel`) for material variant, maps `dust_accumulator` (0..600,000)
  linearly to `params.gloss_intensity = ((4096 - frac) * 3) >> 7` (96 clean down to 19 at 480,000
  cap), passes brake-light state and 4 wheel camber/steer/spin angles, and calls
  `render_vehicle_model_lod()`.
- **256-slot particle fade pool (`src/OVL0_RACE/session/race_draw_timer.cpp`):** `race_replay_reset()`
  initializes a 256-entry free-list of `SpriteEntry` dust/smoke puffs with 16-entry cyclic decay
  scales (`g_race_fade_decay_scales_q12`). `race_fade_pool_alloc_entry()` suppresses all particles
  if `frame_interval < 2` (Gran Turismo 1 Hi-Fi carry-over).

Proof: `src/OVL0_RACE/course/race_course_pack.c`, `src/OVL0_RACE/course/race_sector_transform_and_reloc.c`, `src/OVL0_RACE/render/race_texture_load.c`, `src/OVL0_RACE/render/race_course_render.c`, `src/OVL0_RACE/render/race_car_geometry_sound_and_sky.c`, `src/OVL0_RACE/render/race_view_setup.c`, `src/OVL0_RACE/render/race_simulation_and_audio.c`, `src/OVL0_RACE/session/race_draw_timer.cpp`.
