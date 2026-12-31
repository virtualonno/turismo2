# Engine curves, drivetrains, tires, and suspension

Gran Turismo 2 constructs each car's runtime propulsion, differential, tire, and suspension model
from the 31-table car-parts database (`src/RESIDENT/car/packed_table.c`, `engine_curve.c`) before
evaluating it per tick inside `OVL0_RACE` (`car_transmission_and_engine.c`, `car_wheel_update.c`,
`car_drivetrain_tires_and_sim_init.c`, and `car_suspension_and_gears.c`).

## Engine torque curves, rev limiter, and twin-stage turbochargers

- **16-point dyno reconstruction (`src/RESIDENT/car/engine_curve.c`):** `build_engine_curve()` converts
  each vehicle's 16-point torque curve into Q12 rev/s (`(rpm << 12) / 60`) and Q2 N·m, pre-dividing
  out steady-state turbo boost (`eval_turbo_boost_clamped()` / `engine_calc_turbo_boost()`) so live
  spool lag scales down smoothly from the peak dyno envelope. `compute_dyno_curve()` and
  `compute_car_max_power()` derive garage display curves and metric PS ratings.
- **500 RPM hysteresis rev limiter (`src/OVL0_RACE/physics/car_transmission_and_engine.c`):** Linear engine
  braking scales with `engine_speed`; `race_compute_throttle_output()` latches fuel cut at
  `max_rpm` and restores power only once speed falls below `max_rpm - 500`.
- **Twin-stage turbo and blow-off valve (`engine_init_turbo_curve()`,
  `race_compute_engine_output()`):** Models up to two independent turbo stages across three boost
  shapes below `peak_rpm` (mode 0 concave parabola, mode 1 quadratic, mode 2 linear) and a 4×
  gentler parabolic falloff up to `3 * peak_rpm`. Closed-loop target turbine RPM feeds back the
  previous tick's boost gain through per-stage spool lag; a blow-off valve arms above 93.75%
  throttle and fires a one-frame audio pulse (`boost_delta`) when lifting below 87.5%. On
  `japan/arcade` (`SCPS-10116`), `GT2_BOOST_TORQUE_FACTOR = 2352` created a 3.03× step at
  `torque == 2352`, patched to the Q12 reciprocal `7133` on all five later discs.

### Specialty powertrains: Prius Hybrid, CVT, and 1-gear governor

Two non-conventional drivetrains execute in `src/OVL0_RACE/physics/car_wheel_update.c`:
- **Hybrid electric (`race_compute_speed_regulated_drive_torque()`, `mode == 1`, Toyota Prius):**
  Combines electric motor torque minus speed-proportional back-EMF with an internal-combustion
  governor that stays off below 3 km/h, holds 1,000 RPM from 3–10 km/h, ramps linearly to
  `settings->limit` at 130 km/h, and outputs separate electric-whine and gas audio levels.
- **CVT (`race_compute_variable_ratio_engine_output()`, `mode == 2`):** Slews effective gear ratio
  continuously between `ratios[2] / ratios[1]` and `1.0` to hold peak-torque engine speed.
- **1-gear top-speed bypass (`race_car_estimate_top_speed()` in
  `src/OVL0_RACE/physics/race_car_performance.c`):** Any vehicle with `gears->count == 1` skips the
  500-step iterative drag/drive equilibrium solver and assigns a fixed 180 km/h (`0x32028`)
  top-speed estimate.

## Transmission, clutch, seven AWD/2WD topologies, and eight differentials

`race_build_transmission_data()` (`src/OVL0_RACE/physics/car_transmission_and_engine.c`) calls
`calculateGearRatios()` when auto-gearing is active, computes per-gear combined ratios, calculates
tire geometry via `calculate_tire_dimensions_q12()`, and derives axle rotational inertias and
flywheel mass:

```math
v1
ratio_combined = frac((gear_ratio * final_drive) << 12, 1000000)
```

- **Automatic shifting and 4-state clutch (`src/OVL0_RACE/physics/car_suspension_and_gears.c`):**
  `determine_next_gear()` requires a locked clutch (`active == 1`), all driven wheels grounded, and
  longitudinal slip within peak limits so the gearbox never shifts mid-air or mid-wheelspin; above
  75% throttle, `downshift_rpm` drops by 500 RPM. `car->active` tracks four clutch states: `0`
  disengaged (free rev), `1` locked (couples flywheel inertia to driven axles), `2` launch slip
  (locks with a 0.2 s shift lockout once synchronized), and `3` gear-change rev match.
- **Seven drivetrain topologies (`resolve_drivetrain_settings()`, `src/RESIDENT/car/engine_curve.c`):**
  `0` RWD (FR/MR/RR), `1` FWD, `2` FWD-biased viscous AWD, `3` 50/50 open + viscous center AWD,
  `4` VCD variable center diff, `5` electronic ATTESA E-TS AWD
  (`race_compute_axle_torque_transfer_limit_q12()`, steering- and slip-modulated), and `6`
  fixed-split AWD. On dirt/rally courses (`course_entry[4] & 4`), AWD modes `0`, `1`, and `3` are
  overridden to a fixed 50:50 split (`mode = 6`, `amount = 2048`), leaving only tunable VCD free.

### Four-pass wheel and differential solver

```mermaid
flowchart LR
    P1["Pass 1: race_compute_wheel_reaction_torques (road reaction & brake caliper torque)"] --> P2["Pass 2: race_apply_steering_biased_lsd_torque (AYC modes 'y'/'t': ±12.5% speed bias, +7/16 vs -9/16)"]
    P2 --> P3["Pass 3: Center diff / axle torque split & trapezoidal wheel angular integration"]
    P3 --> P4["Pass 4: Left/right axle diff solver across 8 codes 'frnmhvyt'"]
```

In Pass 2 (`race_apply_steering_biased_lsd_torque()`), Active Yaw Control (`modes 6` and `7`, above
`11,380` Q12 m/s ≈ 10 km/h) transfers asymmetric torques across the axle, dissipating `2/16`
(12.5%) of the transfer magnitude as net braking drag:

```math
v1
T_ayc = (yaw_deficit * preload_j) >> 12
Delta_T_gain = frac(7 * T_ayc, 16)
Delta_T_loss = - frac(9 * T_ayc, 16)
Delta_T_net = Delta_T_gain + Delta_T_loss = - frac(2 * T_ayc, 16)
```

| Diff index / code (`race_differential_type_codes`) | Differential type | Parameterization in `race_build_transmission_data()` |
| --- | --- | --- |
| `0` (`'f'`) | Free / unpowered axle | `preload = accel = decel = 0` |
| `1` (`'r'`) | Locked spool | `preload = accel = decel = 0` (rigid axle lock) |
| `2` (`'n'`) | Standard open differential | `preload = accel = decel = 0` |
| `3` (`'m'`) / `4` (`'h'`) | Mechanical 1/1.5/2-way & helical LSD | `preload = spec * 160564 / 4096`; Q12 `accel`/`decel` fractions |
| `5` (`'v'`) | Quadratic viscous LSD | `preload = spec^2` (Q12); speed-difference torque coupling |
| `6` (`'y'`) / `7` (`'t'`) | Mitsubishi Active Yaw Control (AYC) | Above 10 km/h, biases target axle speed ±12.5% with `+7/16` / `-9/16` split (12.5% net drag) |

## Tire slip, wear curves, and one-way combined slip

- **Longitudinal slip deadzone (`race_car_compute_longitudinal_slip_ratios()`):** Projects ground
  velocity onto wheel heading, treats wheel speeds below `GT2_SLIP_THRESHOLD` (`568` ≈ 0.50 km/h in
  Japan; `70` ≈ 0.06 km/h in USA and Europe) as locked, clamps to `[-4096, +4096]`, and fades
  linearly below 20 km/h.
- **Cold warm-up and asphalt-only wear (`drive_update_wear()`,
  `race_update_tire_wear_and_grip()`):** Wear accumulates only on asphalt (`surface == 0`) outside
  the pit lane and is completely skipped on kerbs, grass, and dirt. Grip follows a 3-segment curve:
  cold warm-up (`wear < 0` from `race_initial_tire_condition` up to peak grip at `0`), linear wear
  (`0..breakpoint`), and steep cliff falloff (`breakpoint..max`). Wear scales vertical load ahead
  of the 4-point nonlinear `load_curve`, combines chassis roll with static camber through the
  4-point `angle_curve` (`0°..20°`), and multiplies by surface grip.
- **One-way combined slip ceiling (`race_evaluate_tire_slip_curves()`):** Rather than an isotropic
  friction circle, longitudinal traction is evaluated independently and returns a lateral grip
  ceiling (`wheel->limit`); lateral force from the 8-point `0°..90°` curve clamps to
  `[-wheel->limit, +wheel->limit]`, damped below 5 km/h by a low-speed lateral viscous stabilizer.

## Five-pass suspension solver (`update_car_suspensions()`)

`update_car_suspensions()` (`src/OVL0_RACE/physics/car_suspension_and_gears.c`) integrates pitch, roll,
heave, and per-wheel vertical loads in five sequential passes:

1. **Compression lengths and bottoming mask:** Computes road-to-body vertical cosine `inv_scale`
   and per-wheel `susp_len[k]`, setting `car->ground_mask` bits wherever `susp_len < min_comp`.
2. **Springs, progressive bump stops, and square-root dampers (`update_wheel_suspension_force`):**
   Linear springs (`10..255` -> `1.6..8.5 kgf/mm`), quadratic bump stops below `travel_threshold_q12`,
   and digressive `sqrt()` bump/rebound dampers fitted by `race_fit_damper_curve()` over 2-tick
   averaged compression velocity `v_avg`:

```math
v1
F_spring = - fixed_mul_q12(c_clamp, k_spring) + fixed_mul_q12((d_bump^2) >> 12, k_bump)
F_bound = b_1 + fixed_mul_q12(b_2, sqrt(-v_avg - b_0))
F_rebound = - r_1 - fixed_mul_q12(r_2, sqrt(v_avg - r_0))
```

3. **Quadratic anti-roll bars, downforce, and CG transfer:** ARBs apply a signed quadratic force
   from left-minus-right suspension travel `diff = comp_L - comp_R`, combined with front/rear
   aerodynamic downforce and longitudinal/lateral CG weight transfer into per-corner Scratchpad
   forces:

```math
v1
F_arb = sgn(diff) * fixed_mul_q12(k_arb, (diff^2) >> 12)
```

4. **Pitch, roll, and heave integration:** Integrates spring torques first, then damper torques
   with zero-crossing stability clamps so stiff dampers cannot invert angular velocity. Retains
   Gran Turismo 1's roll-damper bug where roll damping multiplies by `front_pitch_gain` and
   `rear_pitch_gain` instead of `front_roll_gain` and `rear_roll_gain`, cutting roll damping by
   40–70% ([physics-and-simulation-anomalies.md](../findings/physics-and-simulation-anomalies.md)):

```math
v1
Delta_omega_roll_spring = ((F_s0 - F_s1) * gain_roll_f + (F_s2 - F_s3) * gain_roll_r) * dt
Delta_omega_roll_damper = ((F_d0 - F_d1) * gain_pitch_f + (F_d2 - F_d3) * gain_pitch_r) * dt
```
5. **Geometric bottoming clamp:** Resolves any remaining `ground_mask` penetrations directly into
   `car->roll`, `car->pitch`, `car->pos_z`, and downward vertical velocity.

Proof: `src/RESIDENT/car/engine_curve.c`, `src/OVL0_RACE/physics/car_transmission_and_engine.c`, `src/OVL0_RACE/physics/car_wheel_update.c`, `src/OVL0_RACE/physics/car_wheel_update_dispatch.c`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `src/OVL0_RACE/physics/car_suspension_and_gears.c`, `src/OVL0_RACE/physics/race_car_performance.c`.
