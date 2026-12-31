# AI racing lines, overtaking, and pit strategy

Autonomous opponents, pre-race rolling starts, post-finish autopilot, and pit-lane choreography all
share one unified AI driver implemented in `src/OVL0_RACE/ai/car_course_line_pit_and_ai.c` (1,351
lines) and `src/OVL0_RACE/course/course_line_surface_and_placement.c` (303 lines). Rather than scripting
per-track triggers, every course supplies up to seven waypoint splines (`g_race_course_lines`) that
AI cars read dynamically for corner speeds, kinematic braking, pure-pursuit steering, traffic
overtaking, and pit stops.

## Seven-line `CourseLineSetupRecord` architecture

Each course packs up to seven arrays of 40-byte `CourseLineSetupPoint` waypoints (`flags`, `x`,
`y`, `height`, `sector`, `surfaces`, `distance`, `radius`, `pitch`, `bank`, `angle`) initialized
from `src/OVL0_RACE/physics/car_spec_and_init.c` and selected via `race_select_available_course_line()` and
`race_set_car_course_line()`:

| Line index | Role | Consumers & behavior |
| ---: | --- | --- |
| `6` | Primary racing line | Default racing line selected on start (`race_select_return_to_default_line`) |
| `0` | Alternate racing line | Secondary line used for grid staggering or overtaking fallback |
| `1` | Right passing line | Selected via `race_select_right_passing_line`; swaps meaning with line 2 inside `lines[5]` zones |
| `2` | Left passing line | Selected via `race_select_left_passing_line`; swaps meaning with line 1 inside `lines[5]` zones |
| `3` | Pit-lane transit line | High-speed approach and exit corridor (`race_select_pit_lane_line`) |
| `4` | Pit-service waypoints | Structured marker list: AI entry, player entry, speed-limit start, 6 pit boxes (`8 - car_index`), speed-limit end, and exit handover |
| `5` | Passing-swap region mask | Distance spans where left/right passing lines `1` and `2` invert (`race_are_passing_lines_swapped`) |

## Corner-speed solver and grade-adjusted kinematic braking

```mermaid
flowchart TD
    UPD["race_update_ai_driver_controls -> race_ai_update_driving_controls"] --> SPD["car_compute_course_line_corner_speed: curvature |radius| + grip + favorable banking only"]
    SPD --> BRK["race_update_ai_braking_and_throttle_scale: (v^2 - v_target^2)*(1 - sin(pitch)) / (2 * a_brake)"]
    BRK --> PROX["8-zone proximity map (20 m): closing >36 km/h -> 4096, TTC <3.0s -> 2048, gap <2.0m -> 1024"]
    PROX -->|"Blocked"| PASS["Scale throttle by (4096 - danger)/4096 or switch to open inside passing line (1 / 2)"]
    PROX -->|"Clear"| STEER["race_ai_compute_lookahead_vector (10..48 m) -> yaw-rate controller + front slip-angle countersteer"]
    STEER -->|"Rally course"| DRIFT["Lift ±data->limit slip clamp so rally AI holds full drift angles"]
    STEER -->|"Pit required"| PIT["race_update_pit_stop_state: 102 -> 79 -> 20 km/h -> 5.0 s service timer"]
```

- **Curvature and banking speed (`car_compute_course_line_corner_speed()`):** Derives target speed
  from each waypoint's curvature `|radius|`, current tire/surface grip, and *favorable* banking
  only (off-camber banking is ignored rather than subtracted), then scales by
  `g_race_tire_slip_params[tier]` (`1.05×` on tarmac; `1.00× + 5 km/h` on rally courses).
- **Kinematic stopping distance (`race_update_ai_braking_and_throttle_scale()`):** Scans upcoming
  waypoints and computes grade-adjusted stopping distance
  `(v² - v_target²) * (1 - sin(pitch)) / (2 * a_brake)`, adding up to `+20 m` early braking margin
  when `car->danger != 0` in traffic, and enforcing per-event throttle caps and coasting/braking
  margins from `g_race_options[12..19]`. (Retains an unclamped `entries[car->point_idx]` read when
  `point_idx == count`; see [physics-and-simulation-anomalies.md](../findings/physics-and-simulation-anomalies.md).)

## Pure-pursuit steering, rally drift unlock, and 8-zone overtaking

- **Pure-pursuit lookahead and countersteer (`race_ai_compute_lookahead_vector()`,
  `race_ai_update_driving_controls()`):** Computes a speed-scaled lookahead point `10..48 m` ahead
  along the active spline (`race_interpolate_course_line_position()` /
  `race_interpolate_pit_line_position()`), driving a yaw-rate controller summed with front
  slip-angle feedforward countersteer `(slip_FL + slip_FR) / 2`. On tarmac, desired slip angle
  clamps to `±data->limit`; on rally/dirt courses (`course_entry[4] & 4`), that clamp is lifted
  so AI opponents pitch sideways and hold full rally drifts.
- **8-zone traffic proximity and overtaking (`race_update_car_pair_proximity()`):** Evaluates all
  opponents within 20 m into 8 directional zones and computes a closing danger score (`4096` if
  closing faster than `36 km/h`, `2048` if time-to-collision `< 3.0 s`, `1024` if longitudinal gap
  `< 2.0 m`). Boxed-in AI cars either scale throttle by `(4096 - danger) / 4096` or swap onto an
  unobstructed passing line (`1` or `2`), preferring the inside of the upcoming corner.
- **Regional spin and wall recovery (`car_course_line_pit_and_ai.c`):**
  - *Japan (`GT2_LOCALE_JP`):* 40 m reverse lookahead with a static ~60° heading-error threshold
    and `< 40°` exit alignment.
  - *North America (`GT2_LOCALE_US`):* Shortens recovery lookahead to 10 m, tightens exit alignment
    to `< 10°`, replaces the static angle trigger with a speed-interpolated threshold, and adds
    wall-stuck detection and pit-wall rescue.
  - *Europe (`GT2_LOCALE_EU`):* Keeps USA's tighter recovery and adds a `car->state == 4`
    forward-recovery guard preventing AI cars from oscillating into reverse mid-recovery.

## Pit-lane entry, abort thresholds, and 5.0-second service choreography

`race_update_pit_stop_state()` (`src/OVL0_RACE/ai/car_course_line_pit_and_ai.c`) manages both AI
strategy pits (triggered by tire wear or bent-suspension wheel damage) and player autopilot pits
once a car enters the pit corridor (`race_is_distance_in_pit_lane()`):

| Pit phase | Speed / timing rule | Behavior |
| --- | --- | --- |
| Approach (`lines[3]`) | `102 km/h` target | Guides car off the racing line toward the pit entrance |
| Pit lane transit | `79 km/h` speed limit | Enforces pit lane speed and assigns box slot `8 - car_index` in `lines[4]` |
| Box abort check | `25 m` before box at `> 100 km/h` | Aborts the pit stop and converts it into a drive-through |
| Box entry | `20 km/h` crawl | Decelerates smoothly onto the assigned pit box marker |
| Pit service timer | `5.0 s` total (`0.5 s` jack lift, fresh tires & damage repair at `4.0 s`, `0.5 s` jack drop) | Resets tire wear to cold initial condition, zeroes all 4 wheels' `impact_damage`, and clears `PIT_SERVICE` notice |
| Pit exit handover | Up to speed-limit end marker | Returns control to human player or releases AI back onto `lines[6]` |

Proof: `src/OVL0_RACE/ai/car_course_line_pit_and_ai.c`, `src/OVL0_RACE/course/course_line_surface_and_placement.c`, `src/OVL0_RACE/physics/car_spec_and_init.c`, `src/OVL0_RACE/physics/car_proximity_and_wall_collision.c`.
