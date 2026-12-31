---
schema: monograph.findings.v1
slug: physics-and-simulation-anomalies
title: Vehicle physics and simulation anomalies
kind: mechanics
status: evidenced
basis: [source, build-diff]
builds: [japan-arcade, usa-arcade, japan-sim, europe-arcade, europe-sim, usa-sim]
order: 30
---

# Vehicle physics and simulation anomalies

Gran Turismo 2 runs a 30 Hz NTSC / 25 Hz PAL fixed-point vehicle simulation in `OVL0_RACE`
(`src/OVL0_RACE/physics/car_update_control_and_recording.c`, `car_collision_and_time_scaling.c`, `car_drivetrain_tires_and_sim_init.c`,
`car_suspension_and_gears.c`, `car_wheel_update.c`, `car_proximity_and_wall_collision.c`, and
`race_car_performance.c`). Reading the matched physics loop line by line exposes ten concrete
arithmetic bugs, surviving Gran Turismo 1 quirks, and non-obvious design mechanisms that govern
every retail race.

## Summary of simulation anomalies

| Anomaly or mechanism | Source unit | Effect on gameplay |
| --- | --- | --- |
| Hardcoded `wheels[0].lateral_force` in induced drag | `car_drivetrain_tires_and_sim_init.c` | Reads Front-Left lateral force for all four wheels; symmetric rear toe cancels to zero |
| Braking zero-crossing multiplies by `time_step_q16` not `inverse_time_step` | `car_drivetrain_tires_and_sim_init.c` | Sets `longitudinal_velocity = 0` but adds a ~56.26× (NTSC) / ~39.07× (PAL) underscaled term to `longitudinal_accel` |
| Roll damper uses `front_pitch_gain` / `rear_pitch_gain` | `car_suspension_and_gears.c` | Surviving GT1 bug cuts effective roll damping by 40–70% |
| Negated `slip` before sign test in feedback | `race_progress.c` | Eliminates negative slip magnitudes (`slip < -128` dead; `else` only runs at `slip == 0` with zero brake-slope term) |
| `if (value < 750) value = 750;` above `<= 400` | `race_car_performance.c` | Floors every lightweight car at 810 kg in physics regardless of displayed garage weight |
| Collision impulse weighted by `car->scale` | `car_collision_and_time_scaling.c` | Massless car-to-car collisions: kei cars and heavy coupes exchange equal momentum |
| Slipstream without trailing heading check | `car_proximity_and_wall_collision.c`, `car_update_control_and_recording.c` | Cuts both drag and downforce by 75%, even when facing backward or spinning |
| Per-car `dt` scaling rubber-banding | `car_collision_and_time_scaling.c` | Scales each car's physics time step by ±10% (up to +20% in 2P) instead of horsepower |
| Asymmetric AYC `+7/16` / `-9/16` transfer | `car_wheel_update.c` | Costs 2/16 (12.5%) net slowing drag whenever Active Yaw Control engages |
| Stale Scratchpad `dt` and AI boundary omissions | `car_update_control_and_recording.c`, `car_course_line_pit_and_ai.c`, `race_clock_and_sector_timing.c` | Last car's dilated `dt` drives all chase cameras; same-tick sector shifts drop car index |

## Tire, braking, and suspension bugs

### Repeated Front-Left lateral force in induced cornering drag

In `race_update_drivetrains_and_tire_forces()` (`src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`),
the four-wheel braking and induced-drag loop (`j = 0..3`) reads `car->wheels[0].lateral_force`
(Front-Left) on every iteration instead of `car->wheels[j].lateral_force`:

```math
v1
F_drag_induced = - sum_j(x_j * F_lat_FL) = - F_lat_FL * (x_FL + x_FR + x_RL + x_RR)
```

where `x_j` is `DRIVE_SCRATCH->cars[i].wheels[j].x` (each wheel's lateral projection factor from
steering and toe). Because `F_lat_FL` factors cleanly out of the four-wheel sum, the source
strictly proves two structural consequences: (1) symmetric rear toe (`x_RL = -x_RR`) cancels
identically to zero, and (2) Front-Right and rear-axle lateral forces never enter the induced
cornering-drag sum directly, leaving the entire term proportional solely to Front-Left lateral
force. Although asymmetric Front-Left load transfer between left- and right-hand turns breaks
left/right force symmetry in this term, quantifying net vehicle drag across opposite-hand corners
would require a matched turn-pair test rather than inferring it from this loop alone.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `race_update_drivetrains_and_tire_forces()`.

### Braking zero-crossing multiplies by `time_step_q16` instead of `inverse_time_step`

When braking and induced-drag deceleration would reverse `car->longitudinal_velocity` across zero
inside `race_update_drivetrains_and_tire_forces()` (`(car->longitudinal_velocity ^ speed) < 0`),
the sign-change branch immediately clamps local `speed = 0` (which is stored back into
`car->longitudinal_velocity = speed`) and accumulates an adjustment into `car->longitudinal_accel`
by multiplying `-car->longitudinal_velocity` by the Q16 time step `car->time_step_q16` (`2,184` at
30 Hz NTSC, `2,621` at 25 Hz PAL) through a Q12 multiply instead of `car->inverse_time_step`
(`122,880` Q12 Hz on NTSC, `102,400` Q12 Hz on PAL):

```math
v1
Delta_a_retail = trunc((time_step_q16 * (-v_lon)) / 4096)
Delta_a_expected = trunc((inverse_time_step * (-v_lon)) / 4096)
Ratio_NTSC = frac(122880, 2184) = 56.26
Ratio_PAL = frac(102400, 2621) = 39.07
```

That adds only `0.533 * (-v_lon)` on NTSC (`0.640 * (-v_lon)` on PAL) into
`car->longitudinal_accel` — a `56.26×` deficit on NTSC and a `39.07×` deficit on PAL relative to
canceling `v_lon` in one step. Later in the same function, `car->longitudinal_accel` is read once
during the planar world-velocity update (`car_drivetrain_tires_and_sim_init.c`): if the car is
grounded, `|longitudinal_velocity| < 1,138`, all four `wheels[k].slip_gain == 0`, and at least one
wheel has `CAR_WHEEL_FLAG_BRAKING` set, the stop-snap branch zeroes `car->velocity[0..1]`,
`car->longitudinal_accel`, and `car->longitudinal_velocity` outright; otherwise the `else` branch
integrates `forward = fixed_mul_q16_trunc(car->longitudinal_accel, work->dt)` into
`car->velocity[0..1]`, and `car->longitudinal_accel` is reset to `0` at the top of the next tick.

**Constructed check (30 Hz NTSC, `time_step_q16 = 2,184`):** Entering the sign-change branch with
`car->longitudinal_velocity = +4,096` (1.0 m/s), the retail branch stores
`car->longitudinal_velocity = 0` and adds `fixed_mul_q12_trunc(2184, -4096) = -2,184` to
`car->longitudinal_accel` (versus `-122,880` using `inverse_time_step = 122,880`). If the later
stop-snap guard does not fire on that tick (for example, while a wheel still reports nonzero
`slip_gain`), that `-2,184` term contributes only `fixed_mul_q16_trunc(-2184, 2184) = -72` Q12 m/s
to the world-space `forward` velocity delta rather than `-4,096` Q12 m/s.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `race_update_drivetrains_and_tire_forces()`.

### Surviving Gran Turismo 1 roll-damper pitch-inertia mismatch

In Pass 4 of `update_car_suspensions()` (`src/OVL0_RACE/physics/car_suspension_and_gears.c`), roll spring
torque multiplies by `cfg->front_roll_gain` and `cfg->rear_roll_gain`, but roll damper torque
multiplies by `cfg->front_pitch_gain` and `cfg->rear_pitch_gain` (computed from
`spec->pitch_inertia * 400` in `src/OVL0_RACE/physics/car_spec_and_init.c`). Because longitudinal
pitch inertia is 3–6× larger than roll inertia, this bug — carried straight over from Gran Turismo
1 — cuts effective roll damping by 40–70% and bypasses the `12,000` roll-inertia floor enforced by
`race_clamp_scaled_spec_f59()`.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_suspension_and_gears.c`, `update_car_suspensions()`, `src/OVL0_RACE/physics/car_spec_and_init.c`, `src/OVL0_RACE/physics/race_car_performance.c`, `race_clamp_scaled_spec_f59()`.

### Lost negative slip magnitude in feedback squeal and smoke branches

Inside `race_update_car_feedback()` (`src/OVL0_RACE/session/race_progress.c`), negative
`w->slip_ratio` executes `slip = -slip >> 5; if (slip < -128) slip = -128;` before testing
`if (slip > 0)`. Because `-slip > 0` for every negative `w->slip_ratio`, `-slip >> 5` is always
non-negative (`>= 0`). Two distinct consequences follow:

- The `if (slip < -128)` clamp is unreachable dead code, and no negative `slip` value ever survives
  normalization.
- The `else` branches of `if (slip > 0)` (for both tire skid/squeal and dust/smoke) are **not**
  dead control flow: they execute whenever normalized `slip == 0` (such as zero input or raw
  `w->slip_ratio` in `-31..+31`, where `-(-31) >> 5 == 0`). Because `slip` is strictly `0` on
  entry, the slope products `-slip * skid_brake_slip_slope / 100` and
  `-slip * dust_brake_slip_slope[offroad] / 100` always evaluate to `0`, leaving only the constant
  `skid_slip_bias` / `dust_slip_bias[offroad]` terms active. Every negative slip magnitude with
  `w->slip_ratio <= -32` becomes `slip >= 1` and routes into the `if (slip > 0)` drive-slip slope
  formula instead, while full wheelspin (`w->slip_ratio == -4,096`) produces `slip == 128` and
  bypasses the `if (slip == 127)` saturation guard.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/session/race_progress.c`, `race_update_car_feedback()`.

## Mass, collisions, aerodynamics, and time dilation

### 810 kg physics curb-weight floor and unreachable 400 kg branch

`race_adjust_low_spec_f5a()` (`src/OVL0_RACE/physics/race_car_performance.c`) compresses curb weights below
900 kg with `600 + (value - 400) * 300 / 500`, preceded by two guards in exact retail order:
`if (value < 750) value = 750;` followed by `if (value <= 400) return 600;`:

```math
v1
m_eff = 600 + frac((max(m_spec, 750) - 400) * 300, 500)
m_min = 600 + frac((750 - 400) * 300, 500) = 810
```

Placing the 750 kg stability clamp ahead of the `<= 400` branch makes `return 600` unreachable and
floors every sub-750 kg vehicle (kei cars, Lotus Elise, Caterham-class weights) at `810` kg in
physics regardless of the lighter weight shown in the garage.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/race_car_performance.c`, `race_adjust_low_spec_f5a()`.

### Massless car-to-car collision impulses weighted by rubber-banding time scale

When two cars collide, `race_resolve_car_collision_impulses()` (`src/OVL0_RACE/physics/car_collision_and_time_scaling.c`)
computes normal impulse speed using each car's Q12 rubber-banding time scale
`time_scale_q12` (`s_a`, `s_b`) rather than vehicle mass or inverse mass, and applies equal and
opposite velocity changes `±impulse` with zero elastic restitution:

```math
v1
v_imp = frac(s_a * v_n_a - s_b * v_n_b, s_a + s_b)
```

Weighting by time scale keeps post-impact separation synchronized under per-car `dt` dilation, but
treats every vehicle on the grid as having identical mass during car-to-car impacts.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_collision_and_time_scaling.c`, `race_resolve_car_collision_impulses()`.

### Slipstream cuts downforce by 75% without checking trailing car heading

`race_update_car_pair_proximity()` (`src/OVL0_RACE/physics/car_proximity_and_wall_collision.c`) builds
slipstream whenever a lead car exceeds 100 km/h (`113800` Q12 m/s) within a 1.0-second wake (capped
at 100 m by the outer proximity cull), summing contributions additively across multiple lead cars
without checking the trailing car's heading — a spinning or backward-facing car still builds full
draft. In `car_update_aerodynamic_forces()` (`src/OVL0_RACE/physics/car_update_control_and_recording.c`), full
slipstream (`slipstream_level == 4096`) scales `aero_scale` down to `race_aero_force_base = 1024`
(25%), reducing both aerodynamic drag *and* front/rear downforce by 75% inside a draft:

```math
v1
k_aero = (1024 + ((3072 * (4096 - slipstream_level)) >> 12)) * ((v_q12 >> 5)^2 >> 12) >> 12
```

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_proximity_and_wall_collision.c`, `race_update_car_pair_proximity()`, `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `car_update_aerodynamic_forces()`.

### Rubber-banding scales individual cars' physics time-steps

Rather than modifying engine torque or tire grip, GT2 implements catch-up by scaling each car's
individual integration step `car->step` and `car->inverse_step` in `car_update_time_step()`
(`src/OVL0_RACE/physics/car_collision_and_time_scaling.c`). By default (overridable per event in `g_race_options[20..28]`),
leaders slow down by up to `409/4096` (~10% slow-motion between 10 m and 50 m ahead) while trailers
accelerate by up to `409/4096` (~10% fast-forward between 50 m and 100 m behind; 2P battle boosts
the trailing human player by up to +15% or +20%). Enabling `g_race_use_adjacent_rank_catchup`
switches from player-relative scaling to an accordion rank chain, while pit-lane polygons
(`car->flags & 0x10`) force trailing scale back to `4096` (1.0×).

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_collision_and_time_scaling.c`, `car_update_time_step()`, `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `race_simulation_step()`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`.

## Drivetrains, wear, pedals, and AI/camera boundary quirks

### Specialty powertrains, asymmetric AYC drag, asphalt-only wear, and 15-step pedals

Four distinct drivetrain and input mechanics shape vehicle performance across all six discs:
- **Prius Hybrid (`mode == 1`), CVT (`mode == 2`), and 1-gear governor:** In `car_wheel_update.c`,
  Prius Hybrid cuts its gasoline engine below 3 km/h, holds 1,000 RPM from 3–10 km/h, ramps
  linearly to `settings->limit` at 130 km/h, and drives separate electric-whine and gas audio
  channels. In `race_car_estimate_top_speed()` (`src/OVL0_RACE/physics/race_car_performance.c`), any
  1-gear vehicle (`gears->count == 1`) skips top-speed integration and receives a hardcoded
  180 km/h (`0x32028`) governor.
- **Asymmetric Mitsubishi AYC (`mode 6`/`7`):** Above 10 km/h, AYC biases left/right axle target
  speeds by ±12.5% while applying `+7/16` torque to one wheel and `-9/16` to the other, dissipating
  `2/16` (12.5%) as net braking drag whenever engaged.
- **Asphalt-only tire wear and dirt 50:50 AWD override:** `drive_update_wear()` skips every
  non-zero surface (`if (wheel->surface) continue;`), so kerbs, grass, and dirt cause zero tire
  wear; cold tires start at negative `wear` (`race_initial_tire_condition`) and warm up to peak
  grip at `wear == 0`. On dirt (`course_entry[4] & 4`), `resolve_drivetrain_settings()` forces
  non-adjustable AWD layouts into a fixed 50:50 center split (`amount = 2048`).
- **15-step analog pedals and bent-suspension damage:** Live analog throttle and brake quantize to
  4-bit nibbles (15 non-zero levels via `s_pedal_input_scale[16]`) to match the replay `InputStream`
  and remap non-zero values via `((val * 7) >> 3) + 512`, yielding an effective non-zero floor of
  `750 / 4,096` (18.31%) at nibble 1 (`raw = 16`, `s_pedal_input_scale[1] = 273`; raw `<= 15` maps
  to `0`). Heavy wall hits under rule class 2 twist the struck wheel by up to `255/4096` of a
  circle (~22.4°) until pitted, while `car_get_mode_rule_class()` exempts AI and autopilot cars.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_wheel_update.c`, `src/OVL0_RACE/physics/race_car_performance.c`, `race_car_estimate_top_speed()`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `drive_update_wear()`, `src/RESIDENT/car/engine_curve.c`, `resolve_drivetrain_settings()`, `src/OVL0_RACE/camera/race_input_control.c`, `src/OVL0_RACE/physics/car_control.c`, `src/OVL0_RACE/physics/car_proximity_and_wall_collision.c`, `car_get_mode_rule_class()`.

### Stale Scratchpad dt in chase-camera smoothing and AI boundary quirks

Three edge-case bugs occur at the boundary between simulation passes, AI waypoints, and timing:
1. **Stale Scratchpad `dt` (`car_update_control_and_recording.c`):** `race_update_car_motion_and_orientation()`
   stages each car's `step` at Scratchpad `0x1F800000` during Loop 1, leaving the *last* car's
   time-dilated `dt` in Scratchpad when Loop 2 runs visual and chase-camera heading smoothing for
   every car on the grid.
2. **AI waypoint bounds and pit lookahead (`car_course_line_pit_and_ai.c`):**
   `race_update_ai_braking_and_throttle_scale()` indexes `entries[car->point_idx]` without clamping
   `point_idx == count`, and `race_ai_compute_lookahead_vector()` ignores `0` returns from line
   interpolation.
3. **Same-tick sector tie-break overwrite (`race_clock_and_sector_timing.c`):** When two cars cross
   the same sector in the same frame and insertion shifts `sector_crossing_times[sector][i]` right,
   the loop does not shift the parallel `sector_crossing_car_indices[sector][i]` array.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `race_update_car_motion_and_orientation()`, `src/OVL0_RACE/ai/car_course_line_pit_and_ai.c`, `race_update_ai_braking_and_throttle_scale()`, `race_ai_compute_lookahead_vector()`, `src/OVL0_RACE/session/race_clock_and_sector_timing.c`.
