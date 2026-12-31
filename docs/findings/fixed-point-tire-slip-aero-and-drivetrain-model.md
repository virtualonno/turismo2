---
schema: monograph.findings.v1
slug: fixed-point-tire-slip-aero-and-drivetrain-model
title: Fixed-point tire slip, aerodynamics, drivetrain topologies, and ABS/TCS
kind: mechanics
status: evidenced
basis: [source, build-diff]
builds: [japan-arcade, usa-arcade, japan-sim, europe-arcade, europe-sim, usa-sim]
order: 100
---

# Fixed-point tire slip, aerodynamics, drivetrain topologies, and ABS/TCS

Every vehicle in Gran Turismo 2 runs through one integer fixed-point dynamics pipeline inside
`OVL0_RACE` (`30 Hz` NTSC / `25 Hz` PAL) using Q12 (`1.0 = 4096`) forces, angles, and velocities
paired with Q16 (`1.0 = 65536`) timesteps. Reconstructing the full tire, drivetrain, aerodynamic,
and driver-aid chain across all six retail discs uncovers five foundational contracts—including a
major regional physics divergence between Japanese and Western discs: a closed-form longitudinal
slip solver whose low-speed deadband tightens by **8.11×** outside Japan (`GT2_SLIP_THRESHOLD = 568`
on Japan vs `70` on USA and Europe) alongside the `SCPS-10116` turbo boost reciprocal patch; a
coupled friction-ellipse tire model where a shared-X lookup (`race_interpolate_curve_pair()`)
caps lateral force at `[-slip_curve_y, +slip_curve_y]` while ramping slip-angle authority across
`1.0–10.0 km/h` and adding low-speed viscous lateral damping below `5.0 km/h`; seven distinct
`CarDrivetrainType` topologies converting driven-axle speeds through the Q12 `1 / (2*pi)` factor
`652`; a shared aerodynamic pressure scaler (`race_aero_force_base = 1024`) that slashes **both**
drag and front/rear downforce by **75%** at full slipstream; and proportional ABS and TCS
controllers with yaw-deficit brake modulation, lateral-slip front-wheel brake injection, and
drivetrain-filtered throttle cuts.

## Summary of findings

| Subsystem | Core fixed-point equation or branch | Quantitative contract / regional delta | Scope |
| --- | --- | --- | --- |
| Longitudinal tire slip & JP/West deadband | `race_car_compute_longitudinal_slip_ratios()` tests `|speed| <= GT2_SLIP_THRESHOLD`, then scales `|v| < 22760` (`20 km/h`) by `(v * 737) >> 12` | **JP `GT2_SLIP_THRESHOLD = 568` (`0.50 km/h`) vs US/EU `70` (`0.06 km/h`) — 8.11× tighter Western deadband** | JP vs US/EU |
| Turbo boost normalization delta | `race_compute_engine_output()` scales `car->boost_gain - GT2_BOOST_GAIN_BIAS` by `GT2_BOOST_TORQUE_FACTOR` below `torque == 2352` | `japan/arcade` (`4096`, `2352`, `>> 16`) creates a `3.03×` step jump at `torque = 2352`; all 5 later discs fix to (`3072`, `7133`, `>> 17`) | Wave 1 vs 2–3 |
| Paired friction-ellipse & lateral slip | `race_interpolate_curve_pair()` outputs longitudinal `force` + lateral cap `slip_curve_y`; `slip_gain` ramps `1.0–10.0 km/h`; viscous damper `< 5.0 km/h` | Odd-symmetric quadrant fold `[-2048..2048] -> [0..1024]` (`0..90°`); lateral force strictly clamped to `[-slip_curve_y, +slip_curve_y]` | All 6 discs |
| Seven drivetrain topologies (`0..6`) | `race_engine_speed_from_driven_axles()` + `race_update_axle_drive_torques_and_speeds()` dispatch `CAR_DRIVE_RWD`..`CAR_DRIVE_AWD_TORQUE_SPLIT` | Engine speed converts axle speed via `652 / 4096 ≈ 1 / (2*pi)` and `* 60 >> 12` to RPM; ATTESA (`5`) derates center transfer by `|lateral_load|` down to `0.25×` | All 6 discs |
| Aerodynamics & 75% slipstream cut | `race_aero_force_base = (2 << 12) / 8 = 1024` (`0.25` Q12) drives one `aero_scale` for drag and both axles' downforce | Full draft (`slipstream_level = 4096`) cuts drag **and** front/rear downforce to `25%` (`-75%`); decays at `-dt / 64` when out of tow | All 6 discs |
| Proportional ABS & TCS controllers | `car_adjust_wheel_limits()` scales active `brake_input` (floored at `1`) + injects outside-front brake; `car_apply_traction_control()` scales `throttle_demand` | ABS never zeros an active brake input (`!v -> v = 1`); TCS skips front axle on RWD **and** ATTESA (`CAR_DRIVE_AWD_REAR_VARIABLE`) | All 6 discs |

## Single-tick simulation order and Q12/Q16 fixed-point equations

All physical speeds in `OVL0_RACE` use Q12 meters per second (`4096 = 1.0 m/s`), giving
`1.0 km/h = 4096 * 1000 / 3600 = 1137.78 ≈ 1138`. Every 30 Hz NTSC (`dt = 2184` Q16 = `33.325 ms`)
or 25 Hz PAL (`dt = 2621` Q16 = `39.993 ms`) tick executes one deterministic multi-pass pipeline
across `race_update_car_control_inputs()` (`src/OVL0_RACE/physics/car_update_control_and_recording.c`)
and `race_update_drivetrains_and_tire_forces()` (`src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`),
staging intermediate per-car vectors inside the 892-byte Scratchpad `DRIVE_SCRATCH` workspace.

```timing
v1
title "Per-tick vehicle physics pass order (race_update_car_control_inputs -> race_update_drivetrains_and_tire_forces)"
caption "Sequential pass order for all active cars on one physics tick; Scratchpad DRIVE_SCRATCH carries wheel trig (cos/sin steer), longitudinal slip ratios, yaw deficit, lateral slip, and axle drive/brake torques across stages."
unit "stage index"
lane "Pre-input & Aero"
lane "Input & Steering"
lane "Slip & Driver Aids"
lane "Force & Drivetrain"
span "Pre-input & Aero" range=0.0..1.4 label="1. dt, aero drag/downforce, engine curve" fill=light
span "Pre-input & Aero" range=1.4..2.8 label="2. Tire wear/grip & wheel slip angles" fill=white
span "Input & Steering" range=2.8..4.4 label="3. Pad/AI inputs, Ackermann + toe, cos/sin" fill=light
span "Slip & Driver Aids" range=4.4..5.8 label="4. Longitudinal slip ratios (GT2_SLIP_THRESHOLD)" fill=solid
span "Slip & Driver Aids" range=5.8..7.2 label="5. Yaw deficit, lateral slip, TCS & ABS" fill=solid
span "Force & Drivetrain" range=7.2..8.6 label="6. Paired curves, friction ellipse, long/lat forces" fill=light
span "Force & Drivetrain" range=8.6..10.0 label="7. Wheel speeds, 7-mode axles, RPM & gear shift" fill=white
edge from="1. dt, aero drag/downforce, engine curve" to="2. Tire wear/grip & wheel slip angles" label="contact load"
edge from="3. Pad/AI inputs, Ackermann + toe, cos/sin" to="4. Longitudinal slip ratios (GT2_SLIP_THRESHOLD)" label="DRIVE_SCRATCH"
edge from="5. Yaw deficit, lateral slip, TCS & ABS" to="6. Paired curves, friction ellipse, long/lat forces" label="clamped pedals"
```

```math
v1
wheel_proj_vel: v_w = ((cos(delta) * v_x) >> 12) - ((sin(delta) * v_z) >> 12)
long_slip_ratio: s_long = clamp(floor(frac((k_s * (v_w - v_wheel)) << 12, v_ref)), -4096, 4096)
low_speed_atten: s_eff = ((((abs(v_ref) * 737) >> 12) * s_long) >> 12)
lat_weight_ramp: w_lat = clamp(((v_planar - 1138) * 1638) >> 12, 0, 4096)
engine_speed_q12: omega_e = (652 * ((gear_ratio * v_driven) >> 12)) >> 12
aero_slipstream: q_eff = ((1024 + ((3072 * (4096 - s_draft)) >> 12)) * q_dyn) >> 12
abs_brake_scale: b_out = max(1, (clamp((b_gain * (4096 - (((s_long - limit_i) * a_i) >> 12))) >> 12, 0, 4096) * b_in) >> 12)
tcs_throttle: t_out = (clamp((((s_min - s_thresh) * ((gain * (4096 - bias)) >> 12)) >> 12) + 4096, 0, 4096) * t_in) >> 12
```

## Longitudinal slip ratios, the 8.11× JP vs Western deadband, and turbo deltas

`race_car_compute_longitudinal_slip_ratios()` (`src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`)
projects each wheel's ground velocity `(velocity_x, velocity_z)` along the steered tire heading
`(cos(steer), sin(steer))` precomputed into `DRIVE_SCRATCH`:
`velocity = fixed_mul_q12_trunc(slip->z, wheel->velocity_x) - fixed_mul_q12_trunc(slip->x, wheel->velocity_z)`.
It then compares `velocity` against the wheel's circumferential speed `speed = wheel->speed`
across three regimes governed by the compile-time threshold `GT2_SLIP_THRESHOLD`
(`include/gt2_race_config.h`):

1. **Near-zero wheel-speed deadband (`(unsigned int)(speed + T) <= 2 * T`):** When the wheel is
   effectively stationary or locked (`|speed| <= T`), any nonzero ground velocity saturates
   `slip->ratio = 4096`, assigns `slip->direction = -1` (forward slide) or `+1` (reverse slide),
   and marks `slip->reference = -1` (braking reference = `velocity`). Equal speeds yield `0`.
2. **Traction regime (`speed > 0 && velocity <= speed`, or `speed < 0 && velocity >= speed`):**
   Divides `((long long)fixed_mul_q12_trunc(wheel->speed_factor, velocity - speed) << 12)` by
   `speed` and marks `slip->reference = +1` (traction reference = `speed`).
3. **Braking regime (ground speed exceeds wheel speed):** Applies the identical deadband guard to
   `velocity` (`(unsigned int)(velocity + T) <= 2 * T -> ratio = 0`), else divides by `velocity`
   and marks `slip->reference = -1`.

After clamping `slip->ratio` to `[-4096, +4096]`, the solver attenuates low-speed numerical
stiffness whenever the active reference speed `|v_ref| < 22,760` (`20.0 km/h`) by multiplying
`slip->ratio` by `(v_ref * 737) >> 12` (since `22,760 * 737 / 4096 = 4,095.2 ≈ 4096`, producing
a continuous linear ramp from `0` at rest to `1.0` at `20.0 km/h`).

### Japan's `GT2_SLIP_THRESHOLD = 568` is 8.11× wider than USA/Europe's `70`

In `include/gt2_race_config.h`, both Japanese discs (`japan/arcade` `SCPS-10116`, `japan/sim`
`SCPS-10117`) compile `GT2_SLIP_THRESHOLD = 568` (`0.499 km/h`, `0.139 m/s`), whereas all four
Western discs (`usa/arcade`, `usa/sim`, `europe/arcade`, `europe/sim`) tighten it by **8.11×** to
`GT2_SLIP_THRESHOLD = 70` (`0.062 km/h`, `0.017 m/s`). Between `0.06 km/h` and `0.50 km/h`—right
at standing-start launch, hairpin lockup release, and license stop-line crawl—Japanese builds snap
`slip->ratio` directly to the deadband saturation branch (`4096` before low-speed attenuation)
while US and European builds continue evaluating the continuous quotient `(v_w - v_wheel) / v_ref`.

*Constructed worked trace:* evaluating `race_car_compute_longitudinal_slip_ratios()` during a
low-speed launch (`speed_factor = 4096`, ground speed `velocity = 100` Q12 = `0.088 km/h`,
spinning wheel `speed` ramping from `50` to `1,000` Q12):

| Wheel `speed` (Q12) | Wheel speed (`km/h`) | Japan (`T = 568`) branch & `ratio` | US/EU (`T = 70`) branch & `ratio` | Divergence |
| ---: | ---: | --- | --- | --- |
| `50` | `0.044 km/h` | Deadband (`|50| <= 568`), `ref = -1`, atten `v=100` -> `ratio = 17` | Deadband (`|50| <= 70`), `ref = -1`, atten `v=100` -> `ratio = 17` | Identical |
| `200` | `0.176 km/h` | **Deadband** (`|200| <= 568`), `dir = +1`, `ref = -1` (brake sign!), `ratio = 17` | **Traction** (`200 > 70`), `raw = -2048`, atten `v=200` -> `ratio = -17`, `ref = +1` | Opposite force channel (brake vs drive) |
| `500` | `0.439 km/h` | **Deadband** (`|500| <= 568`), `ref = -1`, `ratio = 17` | **Traction** (`500 > 70`), `raw = -3276`, atten `v=500` -> `ratio = -71`, `ref = +1` | `4.18×` slip magnitude + opposite channel |
| `569` | `0.500 km/h` | Exits deadband -> Traction, `raw = -3376`, atten -> `ratio = -84` | Traction, `raw = -3376`, atten -> `ratio = -84` | Re-converges above `568` |

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `race_car_compute_longitudinal_slip_ratios()`, `race_update_longitudinal_slip_ratios()`, `include/gt2_race_config.h`, `GT2_SLIP_THRESHOLD`.

### `japan/arcade` turbo boost step discontinuity vs all five later discs

Separately, `race_compute_engine_output()` (`src/OVL0_RACE/physics/car_transmission_and_engine.c`)
computes turbo gauge/audio intensity `car->boost_level` from `val = car->boost_gain - GT2_BOOST_GAIN_BIAS`
and `torque = race_compute_throttle_output(car, eff_throttle)`. Below `torque == 2352`, it scales
`val` by `(torque * GT2_BOOST_TORQUE_FACTOR) >> 12` before squaring (`(level * level) >> GT2_BOOST_SQUARE_SHIFT`).
On `japan/arcade` (`SCPS-10116`), `GT2_BOOST_TORQUE_FACTOR = 2352` instead of the Q12 reciprocal
`4096^2 / 2352 = 7133`, causing a `3.03×` jump between `torque = 2351` (`level = val * 1350 >> 12`)
and `torque = 2352` (`level = val`), paired with `GT2_BOOST_GAIN_BIAS = 4096` and
`GT2_BOOST_SQUARE_SHIFT = 16`. Every subsequent disc (`usa/arcade`, `japan/sim`, `europe/arcade`,
`europe/sim`, `usa/sim`) fixes all three constants to `GT2_BOOST_GAIN_BIAS = 3072`,
`GT2_BOOST_TORQUE_FACTOR = 7133`, and `GT2_BOOST_SQUARE_SHIFT = 17`—restoring continuity at
`torque = 2351` (`2351 * 7133 >> 12 = 4094` vs `4096` at `2352`).

Basis: source, build-diff
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_transmission_and_engine.c`, `race_compute_engine_output()`, `race_compute_throttle_output()`, `include/gt2_race_config.h`, `GT2_BOOST_GAIN_BIAS`, `GT2_BOOST_TORQUE_FACTOR`, `GT2_BOOST_SQUARE_SHIFT`.

## Paired friction-ellipse curves and lateral slip-angle dynamics

Gran Turismo 2 enforces longitudinal-lateral tire traction coupling without square roots at force
evaluation time by storing two curves on a shared slip-ratio X axis inside each axle's
`struct RaceCarTireCurves` (`include/car/race_car_data.h`). Every tick,
`race_evaluate_tire_slip_curves()` calls `race_interpolate_curve_pair(&axle->slip_grip_x_curve, &axle->slip_grip_y_curve, ratio, &scratch_car->wheels[j].force, &car->wheels[j].slip_curve_y)`
(`src/OVL0_RACE/physics/car_update_control_and_recording.c`). The first curve yields the normalized
longitudinal force (`slip->force`), scaled by `wheel->grip` into `wheel->drive_force` or
`wheel->brake_force`; the second curve yields `wheel->slip_curve_y`, the **maximum remaining
lateral force budget** at the current longitudinal slip ratio.

```mermaid
flowchart LR
%% caption: Closed-loop tire friction-ellipse, lateral slip-angle ramp, and ABS/TCS modulation across one physics tick.
    SR["Longitudinal slip_ratio (Q12)"] --> PAIR["race_interpolate_curve_pair(): shared X lookup"]
    PAIR --> LONG["slip->force * wheel->grip -> drive_force / brake_force"]
    PAIR --> CAP["wheel->slip_curve_y: remaining lateral budget"]
    VEL["Wheel (vx, vz)"] --> GAIN["race_update_wheel_slip_angles_and_weights(): ramp 1..10 km/h + atan2"]
    GAIN --> FOLD["race_evaluate_lateral_force_curve(): fold [-2048..2048] -> [0..1024]"]
    FOLD --> CLAMP["Clamp lateral force to [-slip_curve_y, +slip_curve_y]"]
    CAP --> CLAMP
    CLAMP --> VISC["Low-speed viscous damper (|v_wheel| < 5 km/h & |delta| < 1 km/h)"]
    SR --> AIDS["car_apply_traction_control() & car_adjust_wheel_limits() (ABS)"]
    AIDS --> LONG
```

Lateral slip angles are computed earlier in the tick by `race_update_wheel_slip_angles_and_weights()`:
- **Speed-ramp weight (`wheel->slip_gain`):** If either `|vx| > 11,380` or `|vy| > 11,380`
  (`10.0 km/h`), `slip_gain = 4096`. Otherwise, it computes planar wheel speed via
  `ComputeSquareRoot(((vy * vy) >> 12) + ((vx * vx) >> 12), 6)`: speeds `<= 1,138` (`1.0 km/h`)
  zero both `slip_gain` and `slip_angle`; speeds between `1,138` and `11,380` ramp linearly via
  `((speed - 1138) * 1638) >> 12` (`1638 / 4096 = 0.3999 ≈ 4096 / (11380 - 1138)`).
- **Quadrant-folded lateral curve (`race_evaluate_lateral_force_curve()`):** Given signed 12-bit
  slip angle delta in `[-2048, +2048]` (`±180°`, flipping `+2048` when `wheel->speed <= 0`), the
  evaluator folds angles symmetrically into `[0, 1024]` (`0..90°`) with odd sign preservation
  (`f(-a) = -f(a)`, `f(2048 - a) = f(a)`), multiplies by `wheel->slip_gain`, clamps strictly to
  `[-wheel->slip_curve_y, +wheel->slip_curve_y]`, records `wheel->lateral_slip = abs(force)`, and
  multiplies by `wheel->grip` to obtain `wheel->lateral_force`.
- **Low-speed lateral viscous damping:** Inside `race_update_drivetrains_and_tire_forces()`, whenever
  `|wheel->speed| < 5,690` (`5.0 km/h`) and `|longitudinal_velocity - wheel->speed| < 1,138`
  (`1.0 km/h`), the solver projects lateral ground velocity `v = cos(steer) * vz + sin(steer) * vx`,
  scales it by `14,742 / 4096 = 3.599` (clamped at `±8192` above `|v| > 2275`, `2.0 km/h`), weights
  by `(5690 - |wheel->speed|) * 2948 >> 12` (linearly fading from `4095` at rest to `0` at `5.0 km/h`),
  and adds the stabilizing damping term directly onto `wheel->lateral_force`.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `race_evaluate_tire_slip_curves()`, `race_update_wheel_slip_angles_and_weights()`, `race_evaluate_lateral_force_curve()`, `race_update_drivetrains_and_tire_forces()`, `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `race_interpolate_curve()`, `race_interpolate_curve_pair()`, `include/car/race_car_data.h`.

## Seven drivetrain topologies, `1 / (2*pi)` RPM coupling, and ATTESA derating

Gran Turismo 2 models seven distinct drivetrains via `enum CarDrivetrainType` (`0..6` in
`include/car/race_car_data.h`). Every topology governs four separate systems: driven-axle speed
coupling into engine RPM (`race_engine_speed_from_driven_axles()` in
`src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`), axle torque distribution and
center-differential locking (`race_update_axle_drive_torques_and_speeds()` in
`src/OVL0_RACE/physics/car_wheel_update.c`), AI/TCS grip-group lookup (`race_car_get_grip_group()`
in `src/OVL0_RACE/physics/car_spec_and_init.c`), and automatic-transmission / TCS driven-wheel
scanning (`determine_next_gear()` in `src/OVL0_RACE/physics/car_suspension_and_gears.c` and
`car_apply_traction_control()` in `src/OVL0_RACE/physics/car_update_control_and_recording.c`).

| Code | `CarDrivetrainType` | Engine-speed axle source (`v_driven`) | Axle torque split `(front, rear)` | Grip group (`tires[0..3]`) | TCS scanned axles |
| ---: | --- | --- | --- | ---: | --- |
| `0` | `CAR_DRIVE_RWD` | `axle[1]` | `(0, drive)` | `0` | Rear only |
| `1` | `CAR_DRIVE_FWD` | `axle[0]` | `(drive, 0)` | `1` | Front only |
| `2` | `CAR_DRIVE_AWD_FRONT_PRIMARY` | `axle[0]` | `(drive - t, t)`, `t = split * (axle[0] - axle[1]) >> 12` | `1` | Front & rear |
| `3` | `CAR_DRIVE_AWD_CENTER_DIFF` | `(axle[0] + axle[1]) / 2` | `(drive / 2, drive / 2)` + viscous slip damping `split * (axle[0] - axle[1])` | `2` | Front & rear |
| `4` | `CAR_DRIVE_AWD_VARIABLE` | `axle[1]` | Lockable center (`axle[0] == axle[1]`) or `(split * drive, drive - front)` | `2` | Front & rear |
| `5` | `CAR_DRIVE_AWD_REAR_VARIABLE` | `axle[1]` | ATTESA: `limit = (scale(lat) * split * |axle[1] - axle[0]|) * drive >> 13` | `3` | **Rear only** |
| `6` | `CAR_DRIVE_AWD_TORQUE_SPLIT` | `axle[1] + split * (axle[0] - axle[1]) >> 12` | `(split * drive, drive - front)` (lockable under `differential_slip_limit`) | `2` | Front & rear |

### Exact `652` Q12 (`1 / (2*pi)`) conversion and ATTESA lateral-load derating

Once `race_engine_speed_from_driven_axles()` selects or blends `v_driven` (negating in reverse
`gear == 0` and clamping negative values to `0`), it computes:

`engine_speed = fixed_mul_q12_floor64(652, fixed_mul_q12_floor64(gear_ratios[gear], v_driven))`.

Here `652 / 4096 = 0.15918` encodes `1 / (2*pi) = 0.159155` (`4096 / (2*pi) = 651.90`),
converting angular velocity in Q12 rad/s into Q12 revolutions per second (`rev/s`); downstream,
`race_update_engine_rpm_clamped()` and `race_update_engine_rpm_unclamped()` multiply `engine_speed`
by `60` (`>> 12`) to produce integer RPM. Clutch transitions run a four-state machine in
`drive_engine_update()` (`CAR_DRIVE_STATE_DISENGAGED`, `ENGAGED`, `ENGAGING`, `SHIFTING`), syncing
`engine_speed` onto `target_speed` with a `race_simulation_fps / 5` (`6` ticks NTSC / `5` ticks PAL)
shift lock timer.

For `CAR_DRIVE_AWD_REAR_VARIABLE` (ATTESA E-TS), `race_compute_axle_torque_transfer_limit_q12()`
(`src/OVL0_RACE/physics/car_wheel_update.c`) actively **derates front-axle transfer under cornering**:
when `|car->lateral_load| <= 1024`, transfer gain `scale = 4096` (`1.00`); between `1025` and
`4095`, `scale = 1024 + (4096 - |lateral_load|)`; above `4095`, `scale` bottoms out at `1024`
(`0.25`). The front transfer cap is then `((scale * torque_split * |axle[1] - axle[0]|) >> 24) * drive / 2`
(halved relative to the full `drive` torque so maximum front share approaches `50%`). In addition,
`car_apply_traction_control()` places `CAR_DRIVE_AWD_REAR_VARIABLE` in the same `axle == 0 -> continue`
branch as `CAR_DRIVE_RWD`, monitoring only the rear tires for traction-control intervention.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/car/race_car_data.h`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `race_engine_speed_from_driven_axles()`, `race_update_engine_rpm_clamped()`, `race_update_engine_rpm_unclamped()`, `drive_engine_update()`, `src/OVL0_RACE/physics/car_wheel_update.c`, `race_compute_axle_torque_transfer_limit_q12()`, `race_update_axle_drive_torques_and_speeds()`, `race_apply_steering_biased_lsd_torque()`, `src/OVL0_RACE/physics/car_spec_and_init.c`, `race_car_get_grip_group()`, `src/OVL0_RACE/physics/car_suspension_and_gears.c`, `determine_next_gear()`.

## Aerodynamics and the 75% slipstream drag and downforce cut

`car_update_aerodynamic_forces()` (`src/OVL0_RACE/physics/car_update_control_and_recording.c`)
computes one shared dynamic-pressure scalar `aero_scale` for each car every tick:
1. Takes `speed_s = |longitudinal_velocity| >> 5` and squares it: `q_dyn = (speed_s * speed_s) >> 12`.
2. Integrates `car->slipstream_level` (`0..4096`): while drafting (`slipstream_rate != 0`), adds
   `(slipstream_rate * dt) >> 16` up to `4096`; outside a draft (`slipstream_rate == 0`), decays
   linearly by `dt / 64` per tick (`34` Q12 units per NTSC tick = `120.5` ticks / `4.02 s` from
   full draft to zero; `40` units per PAL tick = `102.4` ticks / `4.10 s`).
3. Evaluates `aero_scale = (base + (((4096 - base) * (4096 - slipstream_level)) >> 12)) * q_dyn >> 12`
   using `base = race_aero_force_base`.
4. Multiplies **both** `aero_drag_area` (with sign opposing velocity) **and** `aero_downforce_area[0..1]`
   (front and rear axles) by that single `aero_scale >> 12`.

During initialization, `race_load_feedback_parameters()`
(`src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`) derives `race_aero_force_base` from
the first two bytes of `g_race_feedback_table` (`aero_area_tenths = 8`, `aero_force_numerator = 2`):
`race_aero_force_base = (2 << 12) / 8 = 1024` (`0.25` in Q12). At full slipstream
(`slipstream_level = 4096`), `aero_scale` collapses to `1024 / 4096 = 25%` of clean-air pressure—
simultaneously removing **75% of aerodynamic drag** and **75% of front and rear aerodynamic
downforce** in high-speed drafting trains.

*Constructed worked trace:* aerodynamic scaling at `300 km/h` (`83.33 m/s = 341,333` Q12,
`speed_s = 10,666`, `q_dyn = 27,774`) across `slipstream_level` from clean air to full tow:

| `slipstream_level` (Q12) | Draft fraction | Effective multiplier `(1024 + 3072*(1-s)) / 4096` | `aero_scale` | Drag retained | Front & rear downforce retained |
| ---: | ---: | ---: | ---: | ---: | ---: |
| `0` | `0%` (clean air) | `4096 / 4096` (`1.0000`) | `27,774` | `100.0%` | `100.0%` |
| `1,024` | `25%` | `3328 / 4096` (`0.8125`) | `22,566` | `81.25%` | `81.25%` |
| `2,048` | `50%` | `2560 / 4096` (`0.6250`) | `17,358` | `62.50%` | `62.50%` |
| `3,072` | `75%` | `1792 / 4096` (`0.4375`) | `12,151` | `43.75%` | `43.75%` |
| `4,096` | `100%` (full tow) | `1024 / 4096` (`0.2500`) | `6,943` | **`25.00%`** (`-75%`) | **`25.00%`** (`-75%`) |

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `car_update_aerodynamic_forces()`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `race_load_feedback_parameters()`, `g_race_feedback_table`, `race_aero_force_base`.

## Proportional ABS, yaw-stabilizing brake injection, and TCS

Immediately after longitudinal slip computation, `race_update_car_control_inputs()`
(`src/OVL0_RACE/physics/car_update_control_and_recording.c`) computes two vehicle-level stability
metrics in `DRIVE_SCRATCH->cars[n]`:
- **`yaw_deficit` (`0..4096`):** Compares actual `yaw_velocity` against the Ackermann kinematic
  target `(v_long * sin(steer)) / (wheelbase * 25736 >> 12) << 7` (`25,736 / 4096 = 6.2832 = 2*pi`!).
  When understeering (`|yaw_velocity| < limit`), `yaw_deficit = 4096 - (|yaw_velocity| << 12) / limit`.
- **`lateral_slip` (`0..4096`):** When body drift angle `atan2(-v_lat, v_long)` opposes `yaw_velocity`
  (oversteer / slide), scales `angle * v_long` (`fixed_mul_q12_floor64_shift(..., 2)`), clamped to `4096`.

AI drivers (and players under AI override) pull their ABS/TCS tuning directly from the 5×16-byte
`g_race_feedback_table.tires[5]` table decoded by `race_initialize_simulation_parameters()` into
`g_race_tire_slip_params[0..3]` (using row `4` on `COURSE_FLAG_DIRT` tracks):

```bytefield
v1
bytes 16 endian=little title="g_race_feedback_table.tires[row] (16 B per grip group: RWD, FWD, AWD, ATTESA, Dirt)"
caption "Decoded by race_initialize_simulation_parameters() into struct RaceSlipParam; bytes +0x09..+0x0D supply AI ABS brake-injection and TCS gain/threshold parameters."
field name="rate / base / v_off" offset=0x00 size=3 type="u8[3]" value="inv_rate, scale, v_off" fill=white
field name="low/mid/hi_gain" offset=0x03 size=3 type="u8[3]" value="slip gains (%)" fill=light
field name="inv_spd / min/max" offset=0x06 size=3 type="u8[3]" value="speed & slip bounds" fill=white
field name="limit_rate" offset=0x09 size=1 type="u8" value="20 -> 0.20 (ABS yaw)" fill=solid
field name="limit_thresh" offset=0x0A size=1 type="u8" value="10 (30 dirt) -> 0.10" fill=solid
field name="tcs_scale" offset=0x0B size=1 type="u8" value="20 -> 2.0 Q12" fill=solid
field name="tcs_thresh" offset=0x0C size=1 type="u8" value="75 (50 dirt) -> 0.75" fill=solid
field name="tcs_gain" offset=0x0D size=1 type="u8" value="40 -> 4.0 Q12" fill=solid
field name="front_wt / pad" offset=0x0E size=2 type="u8[2]" value="100/70/50%, pad" fill=light
```

### ABS floors active brake input at `1` and injects outside-front braking on lateral slide

`car_adjust_wheel_limits(car, rate, threshold)` runs for both players (using car-spec ASM/ABS
settings) and AI (using `RaceSlipParam.limit_rate` and `limit_threshold`) in three steps:
1. **Yaw-deficit outside-wheel tightening:** Starts from `limits[0..1] = tire[0].peak_slip_pos` and
   `limits[2..3] = tire[1].peak_slip_pos`. With `race_wheel_limit_percent[0] = 100`, any nonzero
   `yaw_deficit` multiplies the outside pair of wheels (`1, 3` if `yaw_velocity > 0`, else `0, 2`)
   by `max(0, 4096 - yaw_deficit * 100 / 100) >> 12`, lowering their allowable brake slip to resist
   outside-tire lockup while turning.
2. **Lateral-slip front-wheel yaw stabilization:** If `rate != 0` and `lateral_slip > threshold`,
   the controller injects `delta = (rate * (lateral_slip - threshold)) >> 9` directly onto the
   outside front wheel's `brake_input` (`wheels[1]` if `yaw_velocity > 0`, else `wheels[0]`,
   clamped to `4096`)—implementing active stability braking even when the driver is off the brake pedal.
3. **Proportional brake modulation with non-zero floor:** For every wheel with `brake_input != 0`,
   it computes `v = b * (4096 - ((slip_ratio - limits[i]) * a >> 12)) >> 12` (clamped to `[0, 4096]`),
   multiplies `v = (v * brake_input) >> 12`, and enforces `if (!v) v = 1;`. An active brake request
   is therefore modulated proportionally down to `1 / 4096` (`0.024%`) but is never extinguished to
   zero while the pedal or yaw-stability injection remains active.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `car_adjust_wheel_limits()`, `race_update_car_control_inputs()`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `g_race_feedback_table`, `race_wheel_limit_percent`, `race_initialize_simulation_parameters()`.

### TCS combines lateral-load threshold falloff with player countersteer bias

`car_apply_traction_control(car, gain, slip_scale, grip_bias)` gates on `drive_active == CAR_DRIVE_STATE_ENGAGED`,
`engine_power > 0`, and `throttle_demand != 0`. It scans loaded (`contact_load != 0`) driven wheels
(skipping the front axle on `RWD` and `AWD_REAR_VARIABLE`, and skipping the rear axle on `FWD`) to
find the most negative longitudinal slip `min_slip` and its axle's `peak_slip_neg`. Before invoking
TCS, `race_update_car_control_inputs()` compresses that threshold under cornering load using
`compute_threshold_falloff_q12(car->lateral_load, scale, threshold)` (for players, fixed threshold
`1024` = `0.25g`; for AI, `0.75` asphalt / `0.50` dirt) and computes `grip_bias = (countersteer * traction_bias) >> 12`
in forward gears (`gear != 0`, zero in reverse). The resulting throttle multiplier—`fixed_mul_q12_low32_trunc(min_slip - threshold * slip_scale >> 12, gain * (4096 - grip_bias) >> 12) + 4096`,
clamped to `[0, 4096]`—smoothly bleeds throttle demand as wheelspin exceeds the cornering-adjusted peak while easing off
intervention when a human driver deliberately countersteers.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `car_apply_traction_control()`, `compute_threshold_falloff_q12()`, `race_update_car_control_inputs()`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `g_race_feedback_table`, `race_initialize_simulation_parameters()`.
