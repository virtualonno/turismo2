# Track surface, collision, replays, and AI

Track geometry queries, swept four-corner wall collisions, car-to-car contacts, and spatial
sector traversal execute inside `OVL0_RACE` alongside the vehicle dynamics loop. Detailed AI
racing-line and pit-stop state machines live in [AI lines and pit strategy](ai-lines-and-pit-strategy.md),
and deterministic replays and cameras live in [replays, ghosts, and cameras](replays-ghosts-and-cameras.md).

## Track geometry and GTE `NCLIP` surface queries

Courses are represented as a doubly-linked ring of `TrackNode` sectors
(`src/OVL0_RACE/course/track_geometry_queries.c`). Each `TrackNode` holds entry and exit boundary planes,
cumulative lap distance, a `WallList`, a chunk-relative 16-bit `CourseVertex` buffer, and a 4×4
spatial hash (`FaceGrid`). Because physics world coordinates and track geometry use opposite Z
handedness, every public query entry point (`race_resolve_track_sector()`,
`race_query_track_surface()`, `race_find_nearest_track_wall_hits()`,
`race_interpolate_distance_along_track()`) negates `z` on entry and negates it back on exit.

```mermaid
flowchart LR
    POS["Wheel world (x, y, -z)"] --> SEC["resolve_track_sector: walk node->prev / node->next boundary planes"]
    SEC --> GRID["find_grid_face_at_xz: index 4x4 FaceGrid cell (miss searches ±8 sectors)"]
    GRID --> NCLIP["COP2 GTE NCLIP (c2 0x1400006): 4-edge hardware sign test overlapped with vertex decode"]
    NCLIP --> HGT["interpolate_track_face_height: 4-triangle centroid split + 64-bit barycentric plane"]
    HGT --> FILT["race_apply_wheel_surface_results: NTSC 2-tap FIR vs PAL IIR + sinusoidal ripple + surface flags"]
```

- **Sector tracking and initial placement:** `resolve_track_sector()` walks backward along
  `node->prev` until on or ahead of the sector entry plane, then forward along `node->next` until
  behind the exit plane. Initial placement (`find_nearest_track_sector()`) scores sectors with the
  multiplierless sorted-component 3D norm approximation `dx + (dy >> 1) + (dz >> 2)`.
- **GTE hardware point-in-polygon (`find_grid_face_at_xz()`):** Indexes the sector's 4×4
  `FaceGrid` cell and issues PlayStation GTE's 2D backface-culling instruction `NCLIP`
  (`c2 0x1400006`) to sign-test all four edges of candidate triangles and quads in hardware while
  overlapping vertex decoding with GTE latency. On a cell miss, it searches alternating
  `prev`/`next` nodes up to 8 sectors away before returning void (`surface = 7`,
  `height = 0x7FFFFFFF`).
- **Quad centroid height interpolation (`interpolate_track_face_height()`):** Splits quads into
  four triangles meeting at their centroid `(p0 + p1 + p2 + p3) >> 2` before 64-bit barycentric
  plane evaluation so banked turns never exhibit diagonal fold creases.
- **NTSC FIR vs PAL IIR smoothing and procedural surface ripples (`race_progress.c`):**
  `race_apply_wheel_surface_results()` filters wheel contact height using a 2-tap FIR boxcar
  average `(h + w->last_height) >> 5` on NTSC, but switches to a first-order recursive IIR filter
  `((h >> 4) + w->height) >> 1` on PAL (`GT2_VIDEO_PAL`). Surface bitfields unpack material
  (`0..7`), detail (`0..3`), and pit-lane membership (bit `1`, setting `car->flags |= 0x10`);
  surface `6` remaps to `5` while counting off-course wheels (`car->impact_state_latched = 2`
  triggers license disqualification). Non-zero entries in `race_surface_wave_amplitude[surface]`
  inject a 2D sinusoidal ripple `amp * speed_scale * (sin(freq * x) + cos(freq * z))` directly into
  suspension contact height, scaling linearly up to ~180 km/h.

## Nine-phase collision pipeline

`race_update_car_collisions()` executes a nine-phase pipeline every simulation tick once the
pre-race countdown finishes:

### Swept four-corner wall probes (`test_track_node_wall_probes()`)

1. **Scratchpad staging (`car_probe_corner_wall_hits()`):** Writes all four chassis corner
   trajectories `(prev -> cur)` into Scratchpad (`0x1F800004`) and searches up to 8 sectors forward
   and backward (capped at 16 m cumulative span).
2. **COP2 `MVMVA` parallel segment tests (`test_track_node_wall_probes()`):** Packs probe endpoints
   into GTE vector/matrix registers and runs unshifted `MVMVA` (`c2 0x406012` / `0x42E012`) to
   evaluate 2D cross-product straddle tests across all four corner segments in parallel, returning
   the earliest Q12 hit fraction `t` and wall tangent.
3. **Rewind and inward separation (`race_car_advance_and_test_wall_contact()`):** Rewinds
   `(pos, yaw)` by `(4096 - t) * delta` and nudges the car inward along the wall normal by 6.25 cm
   (`256` Q12).
4. **Inelastic tangent projection and peak-hold speed scrub (`car_resolve_wall_impact()`):**
   Projects planar velocity onto the wall tangent with zero elastic rebound. Normal impact velocity
   is compared against a decaying 3-second peak-hold register (`car->impact`), scrubbing velocity
   toward 60% (tarmac) or 30% (rally) only on new peak impacts so continuous wall grinding does not
   compound every tick.
5. **Mechanical damage and license failure:** Under rule class 2, normal wall hits `>= 30 km/h`
   accumulate `impact_damage` on the struck wheel (bending its steering angle up to ~22.4° until
   pitted); in license tests (rule class 1), hits exceeding ~60 km/h (tarmac) or ~91 km/h (rally)
   immediately fail the test (`reason = 5`).

### Car-to-car impacts and overlap pushout (`car_collision_and_time_scaling.c`)

1. **Local-frame corner transform (`race_update_car_collision_corners()`):** Transforms every car
   `j`'s four corners into car `i`'s local frame inside `g_race_car_collision_cache` (culling
   outside `|dz| <= 2 m`, `|dx|, |dy| <= 16 m`) and computes 4-bit Cohen-Sutherland edge outcodes.
2. **Exact edge crossings (`collision_find_first_corner_edge_hit()`):** Evaluates exact Q12 edge
   intersections whenever `!(prev_outcode & cur_outcode)`.
3. **Time-scale-weighted massless impulse (`race_resolve_car_collision_impulses()`):** Picks the
   earliest hit in pair `(i, j)` and computes
   `speed = (s_a * (n · v_a) - s_b * (n · v_b)) / (s_a + s_b)` where `s_a` and `s_b` are each car's
   Q12 rubber-banding time scale (`car->scale`), not vehicle mass. Both cars receive equal and
   opposite velocity updates `∓speed * n` (zero restitution), transferring blocked nudges to the
   free car if one car is pinned against a wall.
4. **Shrunken-box overlap separation (`race_compute_car_overlap_corrections()`):** Detects corners
   penetrating a 15/16-shrunken bounding box and accumulates symmetric separation forces up to
   78,400 N (~8,000 kgf) along the dominant local axis, applied via `inv_mass * dt` on the next
   tick.

## Standings, AI, and replay integration

`interpolate_track_distance()` (`src/OVL0_RACE/session/race_progress.c`, `car_spec_and_init.c`) maps each
car onto Q16 lap distance, and `race_update_car_positions()` insertion-sorts
`g_race_car_rank_order[6]` by `(adjusted_lap, track_dist)`, subtracting 1 whenever
`CAR_FLAG_PRE_START_LAP` (bit 1) is set so reversing across start/finish never grants a phantom
lap. `race_update_car_pair_proximity()` feeds both slipstream draft and the AI's 8-zone traffic
awareness map, while `car_update_time_step()` scales each car's physics `dt` for rubber-banding
(see [AI lines and pit strategy](ai-lines-and-pit-strategy.md) and
[race rules and session lifecycle](race-rules-and-session-lifecycle.md)).

Proof: `src/OVL0_RACE/course/track_geometry_queries.c`, `src/OVL0_RACE/physics/car_proximity_and_wall_collision.c`, `src/OVL0_RACE/physics/car_collision_and_time_scaling.c`, `src/OVL0_RACE/session/race_progress.c`, `src/OVL0_RACE/physics/car_spec_and_init.c`.
