---
schema: monograph.findings.v1
slug: ai-catchup-tire-wear-and-endurance-pits
title: AI braking inversion, timestep catch-up, tire wear, and endurance pit stops
kind: mechanics
status: evidenced
basis: [source, build-diff]
builds: [japan-arcade, usa-arcade, japan-sim, europe-arcade, europe-sim, usa-sim]
order: 70
---

# AI braking inversion, timestep catch-up, tire wear, and endurance pit stops

Gran Turismo 2's race AI, rubber-banding, tire degradation, and endurance pit logic interact
directly inside `OVL0_RACE`'s 30 Hz NTSC / 25 Hz PAL fixed-point simulation loop. Four mechanical
couplings drive the race behaviors players feel on track: an AI braking-distance estimator that
multiplies by worn-tire grip instead of dividing by it (shrinking predicted stopping distance as
tires degrade), a catch-up engine that dilates each car's physics integration step `time_step_q16`
(accelerating tire wear alongside velocity while leaving leader slowdown active in the pit lane),
a compound wear slope that doubles abruptly at grip index `175` and feeds degraded `grip_factor`
into the tire load-sensitivity curve before clamping, and a distance-triggered pit-stop state
machine with a `100.0 km/h` entry trap and regional pit-wall rescue divergence.

## AI lookahead tables, banked corners, pure pursuit, and proximity radar

Each AI car reads its driving and lookahead parameters from a 4-entry active table
(`g_race_tire_slip_params[4]`), populated during race initialization from the 5-row static table
`g_race_feedback_table.tires[5]` (`src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`).
Rows `0` through `3` correspond to the four vehicle drivetrain grip groups (`0` = RWD, `1` = FWD
and front-primary AWD, `2` = AWD center-diff / VCD / torque-split, `3` = ATTESA rear-variable AWD),
while row `4` overrides all four groups whenever the course carries `COURSE_FLAG_DIRT`.

Corner speed targets are computed by `car_compute_course_line_corner_speed()`
(`src/OVL0_RACE/ai/car_course_line_pit_and_ai.c`). For favorable banking—`bank < 0` on right turns
(`radius >= 0`), dividing grip-scaled radius by `4096 + gt_sin_tbl[bank & 0xfff]`, or `bank > 0` on
left turns (`radius < 0`), dividing by `4096 - gt_sin_tbl[bank & 0xfff]`—the solver raises cornering
speed; off-camber banking is ignored rather than penalized. Resulting target speed is clamped
between `22,760` Q12 (~`20 km/h`) and `data->top_speed_q12`.

Lateral path tracking in `race_ai_update_driving_controls()` uses pure pursuit: it computes the
required yaw rate as `fixed_mul_q12_trunc((long long)speed * cross / len, 1304)`, where the Q12
constant `1304 / 4096 = 0.31836` approximates `1 / pi` to convert curvature (`2 * v * cross / L^2`
rad/s) into 12-bit binary turns per second. The controller subtracts the average front slip angle
`(wheels[0].slip_angle + wheels[1].slip_angle) / 2` as countersteer and lifts the `±peak_slip_angle`
clamp on dirt courses so rally AI can sustain drift angles. Traffic avoidance runs in
`race_update_car_pair_proximity()` (`src/OVL0_RACE/physics/car_proximity_and_wall_collision.c`),
which bins rivals within `20.0 m` (`0x14000` Q12) into 8 directional zones (`ai_traffic_zones[8]`)
and drives a 3-tier `ai_throttle_reduction`: `4096` (full lift) when closing speed `rel_v < -40968`
(`> 36 km/h`), `2048` (half lift) when time-to-collision `(gap << 12) / -rel_v < 12288` (`< 3.0 s`),
and `1024` (quarter lift) when longitudinal separation `gap < 8192` (`< 2.0 m`).

### Worn-tire AI braking multiplies inverse_grip by grip_factor and shortens stopping distance by 43.75%

Inside `race_update_ai_braking_and_throttle_scale()` (`src/OVL0_RACE/ai/car_course_line_pit_and_ai.c`),
the AI estimates the braking distance required to decelerate from current velocity `v0` to the
upcoming corner target `v1` by multiplying `delta = (v0 + v1) * (v0 - v1) >> 12` by a deceleration
reciprocal term `grip`. Because `data->inverse_grip` (`src/OVL0_RACE/physics/car_spec_and_init.c`)
already stores `4096 / mu` (inversely proportional to tire friction), the tire-wear-off branch sets
`grip = data->inverse_grip >> 1` (representing `1 / (2 * mu)`).

When tire wear is active and the car is on track, however, the code sums all four wheels'
`grip_factor` (`4096` fresh down to `3072` at `0.75` max wear) into `short sum` and evaluates
`grip = (sum * data->inverse_grip) >> 15`. Shifting by `15` equals dividing by `4` (mean of 4
wheels), by `4096` (Q12 normalization), and by `2` (`>> 1`), so the formula multiplies
`inverse_grip / 2` by the mean `grip_factor` instead of dividing by it. As tires wear down and
physical braking distance grows as `1 / g_mean`, the AI's predicted braking distance shrinks
linearly as `g_mean`, causing endurance AI cars on red tires to brake progressively later into
corners and overshoot braking zones.

```math
v1
braking_fresh: d_fresh = delta * frac(inverse_grip, 2)
braking_retail: d_retail = delta * ((sum_4 * inverse_grip) >> 15) = d_fresh * g_mean
braking_physical: d_phys = frac(d_fresh, g_mean)
shortfall_ratio: frac(d_retail, d_phys) = g_mean^2 = 0.75^2 = 0.5625
wear_slope_low: v_low = floor(frac((G - 175) << 12, 100)) + 4096
wear_slope_high: v_high = floor(frac((G - 175) << 12, 50)) + 4096
wear_channels: lateral_wear = floor(frac(v * 8, 100))
slip_channel: slip_wear = floor(frac(v * 35, 100))
preset1_ratio: ratio = floor(frac(wear << 12, 160000))
preset1_grip: grip_factor = 4096 - ((614 * ratio) >> 12)
```

*Constructed worked trace:* comparing `race_update_ai_braking_and_throttle_scale()` braking-distance
estimates on flat asphalt (`surface_scale = 256`, `pitch = 0`, `inverse_grip = 418` for `1.00g`
deceleration) braking from `v0 = 180 km/h` (`50.0 m/s = 204,800` Q12) to `v1 = 90 km/h`
(`25.0 m/s = 102,400` Q12, giving `delta = 7,680,000` = `1,875.0 m^2/s^2`):

| Tire condition | Mean `grip_factor` | `grip` term (`Q12`) | Estimated `braking` (`Q12`) | Estimated distance (`m`) | Ratio vs fresh | Deficit vs physical |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Fresh (`1.00`) | `4096` (`1.00`) | `209` | `391,875` | `95.67 m` | `1.000x` | `0.00%` |
| Max wear (`0.75`, retail bug) | `3072` (`0.75`) | `156` (`(12288 * 418) >> 15`) | `292,500` | `71.41 m` | `0.746x` | `-44.02%` (`-56.15 m` late) |
| Max wear (`0.75`, physical `1 / g`) | `3072` (`0.75`) | `279` (`209 / 0.75`) | `522,500` | `127.56 m` | `1.333x` | `0.00%` |

Even before integer truncation (`156.75 -> 156`), multiplying instead of dividing leaves the AI
with `g_mean^2 = 0.75^2 = 56.25%` of the physically needed stopping distance—an exact `43.75%`
shortfall at maximum tire wear.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/ai/car_course_line_pit_and_ai.c`, `car_compute_course_line_corner_speed()`, `race_update_ai_braking_and_throttle_scale()`, `race_ai_update_driving_controls()`, `src/OVL0_RACE/physics/car_proximity_and_wall_collision.c`, `race_update_car_pair_proximity()`, `src/OVL0_RACE/physics/car_spec_and_init.c`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `g_race_feedback_table`.

## Timestep-dilation catch-up and pit-lane asymmetry

Rather than altering engine torque or cornering grip, Gran Turismo 2 implements race rubber-banding
by scaling each car's individual physics integration step `car->time_step_q16` inside
`src/OVL0_RACE/physics/car_collision_and_time_scaling.c`. A car running with a `+10%` dilated `dt`
advances `1.10` seconds of physics per real second, increasing speed, acceleration, steering rate,
and tire wear simultaneously.

### Catch-up dilates physics dt alongside wear and leaves leader slowdown active in pit lane

Default 1-player race presets configure `±409 / 4096` (`±9.985%`) timestep bounds:
`car_set_leading_time_scale()` linearly reduces a leading car's `dt` across a `10–50 m` gap
(`655,360..3,276,800` Q16), while `car_set_trailing_time_scale()` linearly boosts a trailing car's
`dt` across a `50–100 m` gap (`3,276,800..6,553,600` Q16). In 2-player Split-Screen races,
`race_apply_setup_triplet_preset()` replaces the boost envelope with Preset 1 (`+15%`, `+614/4096`,
across `20–1,000 m`) or Preset 2 (`+20%`, `+819/4096`, across `10–200 m`).

Two architectural side effects follow directly from scaling `car->time_step_q16`:

1. **Asymmetric pit-lane cancellation:** Both `car_set_trailing_time_scale()` and
   `car_set_pair_catchup_scale()` check `!(car->flags & CAR_FLAG_OFF_TRACK_SURFACE)` (bit `0x10`,
   set while inside the pit lane) and zero the trailing boost while pitting.
   `car_set_leading_time_scale()` omits that check completely, so a leading car entering the pit
   lane continues running at up to `-9.985%` slow-motion physics while traversing pit entry and
   pit exit.
2. **Coupled tire-wear acceleration:** During every simulation tick, `drive_update_wear()`
   (`src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`) multiplies incremental tire wear by
   `DRIVE_SCRATCH->dt` (loaded from `car->time_step_q16`). A trailing car receiving a `+9.985%`
   (1P) or `+20%` (2P) catch-up boost therefore burns through its tires proportionally faster per
   second of wall-clock time.

*Constructed worked trace:* exact Q16 `car->time_step_q16` step durations across NTSC 60 Hz
(`30 Hz` physics, base `2184`) and PAL 50 Hz (`25 Hz` physics, base `2621`):

| Catch-up regime | Q12 scale factor | NTSC `dt` (`Q16`) | NTSC step (`ms`) | PAL `dt` (`Q16`) | PAL step (`ms`) | Pit-lane active |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| 1P Leader slowdown (`-9.985%`, `>= 50 m`) | `3687 / 4096` | `1965` | `29.984 ms` | `2359` | `35.995 ms` | **Yes (unchecked)** |
| Neutral (`0%`) | `4096 / 4096` | `2184` | `33.325 ms` | `2621` | `39.993 ms` | Yes |
| 1P Trailing boost (`+9.985%`, `>= 100 m`) | `4505 / 4096` | `2402` | `36.652 ms` | `2882` | `43.976 ms` | No (cancelled) |
| 2P Preset 1 boost (`+15.0%`, `>= 1000 m`) | `4710 / 4096` | `2511` | `38.315 ms` | `3013` | `45.975 ms` | No (cancelled) |
| 2P Preset 2 boost (`+20.0%`, `>= 200 m`) | `4915 / 4096` | `2620` | `39.978 ms` | `3145` | `47.989 ms` | No (cancelled) |

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_collision_and_time_scaling.c`, `car_set_leading_time_scale()`, `car_set_trailing_time_scale()`, `car_set_pair_catchup_scale()`, `race_apply_setup_triplet_preset()`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `drive_update_wear()`.

## Compound wear kink, load-curve scaling, and piecewise grip telemetry

Tire degradation in Gran Turismo 2 runs through a three-stage fixed-point pipeline: per-compound
wear coefficients generated once at car initialization, per-wheel wear integration into a
four-segment piecewise `grip_factor` and `wear_indicator` curve, and pre-scaling of wheel contact
load before evaluating the tire's nonlinear load-sensitivity table.

```mermaid
flowchart LR
%% caption: Piecewise Preset 1 tire-wear pipeline from compound grip G through cold warm-up, pit trigger at wear 139,180, final-segment cliff, and HUD RGB mapping.
    COMP["Compound grip G: kink at G = 175 (2x slope, 4.375x slip/lateral)"] --> ACC["drive_update_wear(): integrate wheel->tire_wear scaled by time_step_q16"]
    ACC --> COLD["Cold warm-up (-20k..0): grip 3687 -> 4096, indicator -63..0 (Blue -> Green)"]
    COLD --> MID["Mid wear (0..160k): grip 4096 -> 3482, indicator 0..63 (Green -> Orange)"]
    MID -->|"wear = 139,180 (grip 3562 < 3563)"| PIT["CAR_FLAG_PIT_NEEDED / CAR_FLAG_PIT_REQUESTED"]
    MID --> CLIFF["Final cliff (160k..200k, 2.67x slope): grip 3482 -> 3072, indicator 64..127 (Orange -> Red)"]
    CLIFF --> LOAD["load = (grip_factor * contact_load) >> 12 -> eval_engine_curve_clamped(load_curve)"]
    LOAD --> HUD["race_value_to_rgb(wear_indicator) -> race_hud_draw_tire_status()"]
```

### Grip index 175 doubles compound wear rate and Preset 1 triggers pits at wear 139,180

When `race_car_build_physics_from_spec()` (`src/OVL0_RACE/physics/car_spec_and_init.c`) derives
wear rates from each axle's base grip index `G = axle_grip[j]`, it splits around `G = 175`: for
`G < 175`, `v = ((G - 175) << 12) / 100 + 4096`; for `G >= 175`,
`v = ((G - 175) << 12) / 50 + 4096`, floored at `512`. Crossing `G = 175` (soft racing compounds)
instantly doubles the slope of wear sensitivity per grip point. The routine then assigns
`car->lateral_wear[j] = (v * 8) / 100` and `car->slip_wear[j] = (v * 35) / 100`, penalizing
longitudinal wheelspin and lockup `35 / 8 = 4.375x` as harshly as lateral cornering slip.

Each physics tick, `race_update_tire_wear_and_grip()` (`src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`)
maps `wheel->tire_wear` onto Q12 `grip_factor` and signed 8-bit HUD `wear_indicator`, then scales
`load = (wheel->grip_factor * wheel->contact_load) >> 12` *before* evaluating
`eval_engine_curve_clamped(&tire->load_curve, load)`. Because `load_curve` is concave (diminishing
grip per unit load at high weight transfer), reducing `load` before curve lookup produces a gentler
grip drop on heavily loaded outer wheels than scaling output force directly.

`race_apply_extended_setup_preset()` defines two endurance wear presets: Preset 1
(`RACE_SETUP_PRESET_GRIP`) spans `-20,000 -> 0 -> 160,000 -> 200,000` (`reset = 10%` loss = `409`,
`pit_trigger = 13%` loss -> `race_drivetrain_tire_force_scale_q12 = ((100 - 13) << 12) / 100 = 3563`,
`breakpoint = 15%` loss = `614`, `max = 25%` loss = `1024`), while Preset 2 (`RACE_SETUP_PRESET_WEAR`)
halves every wear milestone (`-10,000 -> 0 -> 80,000 -> 100,000`), doubling wear rate. In both
presets, the final segment (`160k -> 200k`, losing `10%` grip over `40,000` units) falls
`(10 / 40) / (15 / 160) = 2.667x` steeper than the `0 -> 160k` mid-wear segment.

`race_hud_draw_tire_status()` (`src/OVL0_RACE/hud/race_hud_race_display_and_sprites.c`) passes
`wear_indicator` to `race_value_to_rgb()` (`src/OVL0_RACE/session/race_progress.c`), mapping cold
tires (`-63..-1`) from blue `(0, 0, 126)` to green `(0, 126, 0)`, mid-wear (`0..31`) from green to
yellow `(124, 126, 0)`, late-mid (`32..63`) from yellow to orange `(126, 64, 0)`, and final-cliff
wear (`64..127`) from orange to pure red `(126, 0, 0)` (with `< -63` returning black).

*Constructed worked trace:* evaluating `race_update_tire_wear_and_grip()` across Preset 1's exact
integer boundaries reveals a 26-unit quantization delay on the AI/HUD pit trigger
(`wheel->tire_wear >= 0 && wheel->grip_factor < 3563`). Under continuous arithmetic, losing `534`
Q12 units (`4096 - 534 = 3562 < 3563`) would occur at `534 / 614 * 160,000 = 139,153.09`
(`139,154`), but integer truncation of `ratio = ((long long)wear << 12) / 160000` holds `ratio` at
`3562` through `wear = 139,179` before crossing to `ratio = 3563` at `wear = 139,180`:

| `tire_wear` | `ratio` (`Q12`) | `grip_factor` (`Q12`) | `wear_indicator` | HUD RGB `(R, G, B)` | Pit trigger (`< 3563`) | Segment |
| ---: | ---: | ---: | ---: | --- | --- | --- |
| `-20,000` | `4096` | `3687` (`0.900x`) | `-63` | `(0, 0, 126)` Blue | No | Cold start (`-10%`) |
| `0` | `0` | `4096` (`1.000x`) | `0` | `(0, 126, 0)` Green | No | Optimal warm peak |
| `80,000` | `2048` | `3789` (`0.925x`) | `+32` | `(126, 126, 0)` Yellow | No | Mid-wear halfway |
| `139,154` | `3562` | `3563` (`0.870x`) | `+55` | `(126, 80, 0)` Amber | **No** (continuous mark, Q12 held) | Pre-trigger hold |
| `139,179` | `3562` | `3563` (`0.870x`) | `+55` | `(126, 80, 0)` Amber | **No** (last non-trigger integer) | Pre-trigger hold |
| `139,180` | `3563` | `3562` (`0.870x`) | `+55` | `(126, 80, 0)` Amber | **Yes** (`3562 < 3563` fires) | Exact pit trigger |
| `160,000` | `0` (cliff) | `3482` (`0.850x`) | `+64` | `(126, 63, 0)` Orange | Yes | Breakpoint (`2.67x` cliff) |
| `200,000` | `4096` | `3072` (`0.750x`) | `+127` | `(126, 0, 0)` Red | Yes | Clamped max wear (`-25%`) |

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_spec_and_init.c`, `race_car_build_physics_from_spec()`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `race_update_tire_wear_and_grip()`, `race_apply_extended_setup_preset()`, `src/OVL0_RACE/hud/race_hud_race_display_and_sprites.c`, `race_hud_draw_tire_status()`, `src/OVL0_RACE/session/race_progress.c`, `race_value_to_rgb()`.

## Endurance pit-stop state machine and regional pit-wall divergence

Pit-lane progression is governed by `race_update_pit_stop_state()` (`src/OVL0_RACE/ai/car_course_line_pit_and_ai.c`)
against the course's `CAR_COURSE_LINE_PIT_SERVICE` sync point table. At race start,
`race_initialize_car()` (`src/OVL0_RACE/physics/car_spec_and_init.c`) assigns each car's pit-box
index via `race_initial_car_reverse_index()` (`src/OVL0_RACE/course/course_line_surface_and_placement.c`),
which returns `8 - car_index` whenever the pit-service line exists—placing car `0` (the player) at
point `8` (the farthest stall down pit road) and AI cars `1..5` at points `7..3` ahead of the
player.

```mermaid
stateDiagram-v2
%% caption: Endurance pit-stop finite state machine showing final-lap lockout, 100.0 km/h speed-trap abort, 5.0 s service stop, and US/EU pit-wall rescue.
    [*] --> NORMAL
    NORMAL --> PIT_ENTRY: Human crosses points[1] on pit surface / AI crosses points[0] with PIT_REQUESTED
    NORMAL --> PIT_ENTRY: US/EU only - stuck AI on pit surface with ai_recovery_flags
    PIT_ENTRY --> NORMAL: Human leaves pit surface before speed trap
    PIT_ENTRY --> PIT_EXIT: Final lap blocked (Notice 8, 2 s) or no service needed (Notice 9, 2 s)
    PIT_ENTRY --> PIT_EXIT: Speed > 100.0 km/h at box - 25.0 m (Notice 7 abort, 2 s)
    PIT_ENTRY --> PIT_SERVICE: Speed <= 100.0 km/h at box - 25.0 m
    PIT_SERVICE --> PIT_EXIT: ai_delay 5.0 s finishes (tires reset at 4.0 s, 1.0 s launch rev)
    PIT_SERVICE --> PIT_EXIT: Overshot box by >= 0.5 m (0x8000)
    PIT_EXIT --> NORMAL: Crosses pit-exit sync mark (Notice 6, 2 s)
```

### Pit service locks out the final lap, aborts above 100 km/h, resets tires at 4.0 s, and rescues stuck US/EU AI

Four hard boundaries define pit execution in `race_update_pit_stop_state()`:

1. **Final-lap lockout:** If `race_car_check_finish_condition()` returns nonzero upon entering
   `CAR_DRIVING_MODE_PIT_ENTRY`, the state machine immediately forces `CAR_DRIVING_MODE_PIT_EXIT`
   and displays Notice `8` for `2.0 s` (`race_simulation_fps * 2`), prohibiting last-lap service.
   Similarly, entering with zero wear/damage triggers Notice `9` and immediate pass-through.
2. **The `100.0 km/h` speed-trap abort at `25.0 m`:** When a car crosses
   `mark = points[car->reverse_index].distance - 0x190000` (`25.0 m` ahead of its assigned stall),
   if `car->longitudinal_velocity > 0x1bc87` (`113,799` Q12 m/s = `27.783 m/s` ≈ `100.02 km/h`),
   pit entry aborts straight into `CAR_DRIVING_MODE_PIT_EXIT` with Notice `7` (`2.0 s`), denying
   service for excessive pit-entry speed.
3. **The `5.0 s` service stop with `4.0 s` cold reset and `1.0 s` launch rev:** Crossing the stall
   mark (`points[car->reverse_index].distance`) calls `race_car_reset_motion_state()`, arms
   `car->ai_delay = race_simulation_fps * 5` (`150` ticks NTSC / `125` ticks PAL), and raises
   Notice `11`. Exactly `4.0 s` into the stop—when `car->ai_delay == race_simulation_fps`—the
   engine calls `race_car_reset_tire_state()`, restoring all four wheels to cold
   `race_initial_tire_condition` (`-20,000` in Preset 1, `-10%` grip). During the final `1.0 s`,
   `race_ai_update_launch_controls()` modulates throttle against redline to hold launch RPM before
   releasing the car into `CAR_DRIVING_MODE_PIT_EXIT`.

```timing
v1
title "Endurance pit-service 5.0 s stop timeline (NTSC 30 Hz = 150 ticks; PAL 25 Hz = 125 ticks)"
caption "Pit service runs for 5.0 s after reaching the stall mark; fresh cold tires install at t = 4.0 s, followed by 1.0 s of automated launch RPM modulation."
unit "seconds from stall stop"
lane "Pit FSM"
lane "Tire state"
lane "Throttle / Engine"
event "Pit FSM" at=0.0 label="Cross box mark: reset motion, ai_delay = 5 * fps"
span "Pit FSM" range=0.0..5.0 label="CAR_DRIVING_MODE_PIT_SERVICE (Notice 11)" fill=light
span "Tire state" range=0.0..4.0 label="Worn tires on car (service in progress)" fill=white
event "Tire state" at=4.0 label="ai_delay == fps: race_car_reset_tire_state()"
span "Tire state" range=4.0..5.0 label="Cold fresh tires (-20k wear, 0.90x grip)" fill=solid
span "Throttle / Engine" range=0.0..4.0 label="Stationary (drive disengaged)" fill=white
span "Throttle / Engine" range=4.0..5.0 label="race_ai_update_launch_controls() revving" fill=light
event "Pit FSM" at=5.0 label="Release to CAR_DRIVING_MODE_PIT_EXIT"
edge from="ai_delay == fps: race_car_reset_tire_state()" to="race_ai_update_launch_controls() revving" label="final 1.0 s"
```

4. **JP vs US/EU pit-wall rescue divergence (`#if GT2_LOCALE_JP`):** On Japanese pressings
   (`japan/arcade`, `japan/sim`), `RACE_PIT_SKIP_UNREQUESTED_AI` returns immediately from
   `race_update_pit_stop_state()` for any AI car lacking `CAR_FLAG_PIT_REQUESTED`, and
   `race_ai_update_driving_controls()` uses a fixed `40 m` (`40 << 16`) recovery lookahead without
   an automatic reverse-recovery entry. On North American and European pressings (`usa/*`,
   `europe/*`), Polyphony Digital removed the early AI return, added a rescue branch that forces
   stuck off-track AI cars (`CAR_FLAG_OFF_TRACK_SURFACE && ai_recovery_flags && dist < length`)
   into `CAR_DRIVING_MODE_PIT_ENTRY` with `RACE_AI_STATE_RECOVERY_TURN`, and shortened reverse
   recovery lookahead to `10 m` (`10 << 16`)—preventing AI cars knocked into pit-entry walls from
   wedging permanently.

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/ai/car_course_line_pit_and_ai.c`, `race_update_pit_stop_state()`, `race_ai_update_launch_controls()`, `race_ai_update_driving_controls()`, `src/OVL0_RACE/course/course_line_surface_and_placement.c`, `race_initial_car_reverse_index()`, `src/OVL0_RACE/physics/car_spec_and_init.c`, `race_initialize_car()`.
