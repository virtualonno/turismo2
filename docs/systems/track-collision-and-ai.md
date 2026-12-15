# Track Surface, Collision, Replays and AI (`OVL0_RACE`)

Track queries, swept wall collisions, car-to-car contacts, deterministic replays, camera paths, the seven-line AI driver, and per-car time-dilation rubber-banding all execute inside `OVL0_RACE` alongside the vehicle dynamics loop.

## Track Geometry and GTE Surface Queries

Courses are stored as a doubly linked ring of `TrackNode` sectors (`src/OVL0_RACE/track_geometry_queries.c`). Each node holds entry/exit boundary planes, cumulative lap distance, a `WallList`, a chunk-relative 16-bit `CourseVertex` buffer, and a 4×4 spatial hash (`FaceGrid`). Because physics world space and track geometry use opposite Z handedness, every public query entry point (`race_resolve_track_sector`, `race_query_track_surface`, `race_find_nearest_track_wall_hits`, `race_interpolate_distance_along_track`) negates `z` on entry and negates it back on exit.

- **Sector tracking (`resolve_track_sector()`):** walks backward along `node->prev` until on or ahead of the sector plane, then forward along `node->next` until behind the next plane. Initial placement (`find_nearest_track_sector()`) uses a multiplierless sorted-component 3D norm approximation `dx + (dy >> 1) + (dz >> 2)`.
- **GTE `NCLIP` point-in-polygon (`find_grid_face_at_xz()`):** indexes the node's 4×4 `FaceGrid` cell and repurposes the PlayStation GTE's 2D backface-culling instruction `NCLIP` (`c2 0x1400006`) to sign-test all four edges of candidate triangles and quads in hardware while overlapping vertex decoding with GTE latency. A sector miss searches alternating `prev`/`next` nodes up to 8 sectors away before returning void (`surface = 7`, `height = 0x7FFFFFFF`).
- **Centroid-subdivided quad height (`interpolate_track_face_height()`):** quads split into four triangles around their centroid `(p0 + p1 + p2 + p3) >> 2` before 64-bit barycentric plane evaluation, avoiding diagonal crease artifacts on banked turns.
- **Height smoothing, surfaces and procedural ripples (`race_progress.c`):**
  - **NTSC vs. PAL filter divergence:** `race_apply_wheel_surface_results()` applies a 2-tap FIR boxcar average `(h + w->last_height) >> 5` on NTSC, but switches to a 1st-order recursive IIR filter `((h >> 4) + w->height) >> 1` on PAL (`GT2_VIDEO_PAL`).
  - Surface bitfields unpack material (`0..7`), detail (`0..3`), and pit-lane flags (`bit 1`, setting `car->flags |= 0x10`). Surface `6` remaps to `5` while counting off-course wheels (`car->f6fa = 2` disqualifies license tests).
  - Non-zero entries in `race_surface_wave_amplitude[surface]` synthesize a 2D sinusoidal height ripple `amp * speed_scale * (sin(freq * x) + cos(freq * z))` directly into suspension contact height, scaling linearly up to `~180 km/h`.

## Wall and Car-to-Car Collisions

`race_update_car_collisions()` (`src/OVL0_RACE/car_proximity_and_wall_collision.c`) runs a nine-phase pipeline every tick after the pre-race countdown:

### Swept Four-Corner Wall Probes (`car_update_time_step.c`, `track_geometry_queries.c`)

1. `car_probe_corner_wall_hits()` stages all four corner trajectories `(prev -> cur)` in Scratchpad (`0x1F800004`) and searches up to 8 sectors forward/backward (capped at `16 m` cumulative span).
2. `test_track_node_wall_probes()` repurposes the GTE matrix-vector multiply instruction `MVMVA` (`c2 0x406012` / `0x42E012`) to evaluate 2D cross-product straddle tests across all four corner segments in parallel, returning the earliest `Q12` hit fraction `t` and wall tangent.
3. `race_car_test_contact()` rewinds `(pos, yaw)` by `(4096 - t) * delta` and pushes the car inward along the wall normal by `6.25 cm` (`256` `Q12`).
4. **Pure inelastic slide & peak-hold scrub (`car_resolve_wall_impact()`):** projects planar velocity purely onto the wall tangent (zero elastic rebound). Speed scrubbing compares normal impact velocity against a decaying 3-second peak-hold register (`car->impact`), scrubbing toward `60%` (tarmac) or `30%` (rally) only on new peak impacts so continuous wall grinding does not slash velocity every tick.
5. **Wheel damage & license fail:** under rule class `2`, normal hits `>= 30 km/h` accumulate `impact_damage` on the struck corner; in license tests (rule class `1`), hits exceeding `~60 km/h` (tarmac) or `~91 km/h` (rally) fail immediately (`reason = 5`).

### Car-to-Car Impacts and Overlap Pushout (`car_update_time_step.c`)

1. **Double-buffered local outcode cache (`g_race_car_collision_cache`):** `race_update_car_collision_corners()` transforms each car `j`'s four corners into car `i`'s local frame (culling outside `|dz| <= 2 m`, `|dx|,|dy| <= 16 m`) and records 4-bit Cohen-Sutherland edge outcodes.
2. **Swept corner-edge TOI (`collision_find_first_corner_edge_hit()`):** tests exact `Q12` edge crossings whenever `!(prev_outcode & cur_outcode)`.
3. **Massless time-scale impulses (`race_resolve_car_collision_impulses()`):** picks the earliest hit in pair `(i, j)` and computes:
   `speed = (s_a * (n · v_a) - s_b * (n · v_b)) / (s_a + s_b)`
   where `s_a` and `s_b` are each car's `Q12` rubber-banding time scale (`car->scale`), **not** vehicle mass. Both cars receive equal and opposite velocity changes `∓speed * n` (zero restitution), synchronizing post-impact displacement under time dilation while treating all cars as equal mass. Blocked separation nudges transfer cleanly to the unblocked car when one car is pinned against a wall.
4. **Penetration recovery (`race_compute_car_overlap_corrections()`):** corners penetrating a `15/16`-shrunken bounding box accumulate symmetric separation forces up to `78,400 N` (`~8,000 kgf`) along the dominant local axis, applied via `inv_mass * dt` on the next tick.

## Standings, Deterministic Replays, Ghosts and Cameras

- **Progress & standings (`race_progress.c`, `car_spec_and_init.c`):** `interpolate_track_distance()` projects each car onto `Q16` lap distance. `race_update_car_positions()` insertion-sorts `g_race_car_rank_order[6]` by `(adjusted_lap, distance)`, subtracting `1` while the reverse-crossing flag (`car->flags & 2`) is active so backing across start/finish never grants a phantom lap.
- **Delta-RLE input stream (`src/OVL0_RACE/input_stream.c`, `src/OVL0_RACE/race_input_control.c`):** replays store controller inputs rather than positions. `input_stream_record()` packs `{pad_flags, buttons, steer, throttle | (brake << 4)}` using a 1-byte header (`repeat & 7`, four dirty field bits `0x08..0x40`, and `0x80` introducing a 1–4 byte prefix varint for `repeat >> 3`). Recording trails `5 s` after finish (`1 s` in license tests).
- **Sub-frame ghost interpolation (`car_update_time_step.c`):** slot-1 ghosts execute full vehicle physics from their recorded `InputStream`, then `race_interpolate_recorded_car_pose()` blends consecutive motion snapshots (wrapping yaw and lap distance across start/finish) by the start-crossing phase fraction to eliminate flying-lap jitter.
- **Replay camera paths (`src/OVL0_RACE/camera_path.c`):** matches `(lap % mod, track_pos)` against `CameraEventList` across four camera modes (tracking path with FOV lerp, fixed world camera, car-mounted presets `0..12`, and auto-zoom tracking path computing projection distance from `camera_distance * 13824 / denom`). Paths evaluate piecewise-linear segments or `Q24` cubic splines, while `camera_set_rotation_from_direction()` uses the GTE hardware leading-zero counter (`LZCS`/`LZCR`) to normalize 32-bit direction vectors to 15-bit precision before `fixed_sqrt`.

## Seven-Line AI Driver and Pit Strategy

Every course provides up to seven `CourseLine` arrays of 40-byte waypoints `(flags, x, y, height, sector, surfaces, distance, radius, pitch, bank, angle)` under `g_race_course_lines` (`src/OVL0_RACE/car_spec_and_init.c`, consumed in `car_course_line_pit_and_ai.c` and `course_line_surface_and_placement.c`):

- `lines[6]` (primary racing line) and `lines[0]` (alternate line).
- `lines[1]` and `lines[2]` (right and left passing lines, whose meaning dynamically swaps inside regions marked by `lines[5]`).
- `lines[3]` (pit-lane transit line) and `lines[4]` (pit-service waypoints: AI entry, player entry, speed-limit start, six pit boxes in reverse slot order `8 - car_index`, speed-limit end, and exit handover).

### Speed, Braking, Steering and Overtaking

- **Corner speed (`car_compute_course_line_corner_speed()`):** derives target speed from waypoint curvature `|radius|`, current tire/surface grip, and favorable banking only (off-camber banking is ignored), scaled by `g_race_tire_slip_params[tier]` (`1.05×` on tarmac, `1.00× + 5 km/h` on rally).
- **Braking & event difficulty (`race_update_ai_braking_and_throttle_scale()`):** computes grade-adjusted kinematic stopping distance `(v² - v_target²) * (1 - sin(pitch)) / (2 * a_brake)`, adds up to `+20 m` early-braking margin when `car->danger != 0` in traffic, and applies per-event throttle caps and braking/coasting margins from `g_race_options[12..19]`.
- **Steering & rally drift:** pure-pursuit lookahead (`10..48 m` scaling with speed) feeds a yaw-rate controller plus front slip-angle feedforward countersteer `(slip_FL + slip_FR) / 2`. Tarmac clamps desired slip to `±data->limit`; rally courses (`course_entry[4] & 4`) remove that clamp so AI cars hold full rally drift angles.
- **Proximity & passing (`race_update_car_pair_proximity()`):** builds an 8-zone proximity map within `20 m` and closing danger (`4096` if closing `> 36 km/h`, `2048` if TTC `< 3.0 s`, `1024` if gap `< 2.0 m`). Boxed-in AI scales throttle by `(4096 - danger) / 4096` or switches to an open passing line, preferring the inside of the upcoming turn.
- **Regional spin/pit recovery:** Western builds tighten spin-recovery lookahead (`10 m` vs. `40 m` in JP), tighten exit alignment (`< 10°` vs. `< 40°`), add wall-stuck triggers and pit-wall rescue; PAL adds an extra `car->state == 4` forward-recovery guard preventing PAL AI from reversing mid-recovery.
- **Pit stops (`race_update_pit_stop_state()`):** triggered by tire wear or wheel damage; enforces `102 km/h` approach, `79 km/h` pit lane, and `20 km/h` box entry. Passing `25 m` before the box above `100 km/h` aborts the stop to a drive-through. Valid stops run a `5.0 s` timer (jack lift `0.5 s`, fresh tires/repairs at `4.0 s`, drop `0.5 s`).

## Time-Dilation Rubber-Banding

Rather than altering horsepower or tire grip, GT2 rubber-bands opponents by scaling **each car's physics time step `car->step`** independently via `car->scale` (`car_update_time_step()` in `src/OVL0_RACE/car_update_time_step.c`):

- **Default envelope** (overridable per event in `g_race_options[20..28]`): trailing cars ramp from `1.0×` at `50 m` behind up to **`+10%` faster time** at `100 m` (or `>= 1` lap down); leading cars ramp from `1.0×` at `10 m` ahead down to **`-10%` slower time** at `50 m` (or `>= 1` lap ahead).
- **Three operating modes:** player-relative (default), adjacent-rank chain (`g_race_use_adjacent_rank_catchup != 0`), and 2-player split-screen catchup (`race_apply_pair_catchup_scales()`, accelerating only the trailing human player when boost is enabled).
- **Pit-lane exclusion:** cars on pit-lane polygons (`car->flags & 0x10`) have trailing catchup forced back to `1.0×` (`4096`).
- **Early JP Arcade hook:** `GT2_HAS_RACE_TIME_SCALE` (`japan/arcade`, `SCPS-10116`) retains a global `g_race_scale_q12` multiplier (`race_set_scale_percent()` in `src/OVL0_RACE/race_car_performance.c`) that was hardcoded to `4096` in all five later discs.
