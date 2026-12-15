# Vehicle dynamics (`OVL0_RACE` and `RESIDENT`)

Gran Turismo 2 steps its six-car vehicle simulation once per rendered frame in 32-bit and 64-bit integer fixed point, using the PlayStation's 1 KiB Scratchpad RAM (`0x1F800000..0x1F8003FF`) as a per-pass physics workspace.

## Cadence and fixed-point units

`RaceViewLoop::on_update()` (`src/OVL0_RACE/race_menu_loop.cpp`) calls the top-level physics entry point `race_simulation_step()` (`src/OVL0_RACE/car_update_time_step.c`) once per VSync-paced frame (`disp_wait_vsync(m_frame_interval)` in `src/RESIDENT/psx_view_loop.cpp`). Session startup calls `race_set_rate(settings->rate)` (`src/OVL0_RACE/race_hooks.c`), where `GT2_REFRESH_HZ` (`include/gt2_timing.h`) is 60 Hz on NTSC and 50 Hz on PAL. Every retail session builder hardcodes `frame_interval = 2`, leaving the `rate == 1` full-refresh path intact but unused:

| Codepath | `frame_interval` | Simulation rate | Base `dt` (Q16 s) | Elapsed clock step (1/3 ms units) |
| --- | ---: | ---: | ---: | --- |
| Retail NTSC (all modes, incl. 2P) | 2 | 30 Hz | `2184` (`65536 / 30`) | +100 (33.333 ms) |
| Retail PAL (all modes, incl. 2P) | 2 | 25 Hz | `2621` (`65536 / 25`) | +120 (40.000 ms) |
| Unused `rate == 1` NTSC | 1 | 60 Hz | `1092` (`65536 / 60`) | +50 (16.667 ms) |
| Unused `rate == 1` PAL | 1 | 50 Hz | `1310` (`65536 / 50`) | +60 (20.000 ms) |

Fixed-point helpers in `src/RESIDENT/engine_curve.c` (`fixed_mul_q{8,12,16}_trunc`, `fixed_mul_q{8,12,16}_floor64`, `fixed_div_shift`) use inline MIPS `mult`/`mflo`/`mfhi` sequences with sign-symmetric truncation toward zero:

| Quantity | Format | Scale and conventions |
| --- | --- | --- |
| World coordinates, chassis dimensions, suspension travel | Q12 meters | `4096 = 1.0 m` (`(mm << 12) / 1000`) |
| Track centerline distance & AI lookahead | Q16 meters | `65536 = 1.0 m` (`pos_q12 << 4`) |
| Linear velocity & speed | Q12 m/s | `4096 = 1.0 m/s`; `1138` ≈ 1.0 km/h |
| Angles (yaw, pitch, roll, steer, slip) | 12-bit binary turns | `4096 = 360° = 2π rad`; `25736 = 2π * 4096` |
| Engine speed (`engine_speed`) | Q12 rev/s | `((rpm << 12) / 60)` |
| Mass and forces | Q2 SI (4×) | `mass = kg << 2`; `g = 40141` (`9.8 * 4096`); `inv_mass = 2^22 / m` |
| Normalized pedals, grip, slip, time scale | Q12 scalar | `4096 = 1.0` |
| Per-car time step (`car->step`) | Q16 seconds | Staged at `0x1F800000` at the head of each pass |

## Per-tick pipeline

```mermaid
flowchart TD
    Tick["race_simulation_step()"] --> Inputs["1. race_update_car_control_inputs()"]
    Inputs --> Dt["Per-car dt dilation, aero/slipstream, engine torque, tire wear & slip"]
    Dt --> Driver["Human pad/replay or AI driver -> Ackermann + toe + damage steering"]
    Driver --> Assists["Longitudinal slip ratios -> TCS + ASM/ABS brake modulation"]
    Assists --> Drive["race_update_drivetrains_and_tire_forces(): combined slip, wheels/diffs, body vel/yaw"]
    Drive --> Coll["2. race_update_car_collisions() (wall sweep, car-car impulses, overlap)"]
    Coll --> Surf["3. Wheel surface queries (GTE NCLIP heights & procedural ripples)"]
    Surf --> Susp["4. race_update_car_motion_and_orientation() -> update_car_suspensions() (5 passes)"]
    Susp --> Feedback["Rumble, skid/smoke, dust, audio -> ground pose -> wheel spin"]
    Feedback --> Prog["5. Progress, sector gaps, elapsed clock, license stop-zone, standings, catchup dt"]
```

## Driver inputs, steering, and electronic assists

### Pedal quantization and ramp rates

In `race_record_or_play_input_control()` (`src/OVL0_RACE/race_input_control.c`), analog throttle and brake inputs (0..255 from DualShock or NeGcon) are right-shifted by 4 into 0..15 nibbles and expanded through `s_pedal_input_scale[16]` (`0, 273, 546, ..., 4096`) during live play as well as replay playback, keeping live physics bit-identical to replays. `car_process_control_input()` (`src/OVL0_RACE/car_control.c`) remaps any non-zero analog pedal to `((val * 7) >> 3) + 512`, imposing a 12.5% (512/4096) minimum floor. For digital buttons, `race_initialize_simulation_parameters()` (`src/OVL0_RACE/car_drivetrain_tires_and_sim_init.c`) sets throttle and brake ramps to 1365/tick at 30 Hz NTSC (1638/tick at 25 Hz PAL, 0.10 s full throw), while handbrake snaps immediately (4096/tick).

### Speed-sensitive steering, countersteer unlock, and Ackermann geometry

`car_process_control_input()` looks up a speed-sensitive steering ceiling from `config->steer_curve`. Above 30.0 km/h (`0x855B`), whenever front slip angle exceeds `min(max_steer, config->max_steer)`, the countersteer side unlocks dynamically up to `min(|slip_angle|, config->steer_rate_limit)` while the turn-in side remains clamped; the countersteer ratio also feeds TCS to soften throttle cuts mid-drift.

Digital steering integrates a second-order spring-damper (`race_steer_error_gain = 409600`, `race_steer_velocity_damping = 20480`, centering gain `204800`); analog steering applies either the 9-point `race_analog_steer_curve` or quadratic shaping `(steer * steer) >> 12`, slewed at ~130°/s. Front wheels receive inside/outside Ackermann scales (`atan2(L, L ∓ t_f/2) << 3`) plus static front and rear toe. When mechanical damage is enabled (`car_get_mode_rule_class() == 2`), each wheel's `impact_damage` offsets its steer angle (`FL -`, `FR +`, `RL +`, `RR -`), pulling damaged cars off line.

### TCS, ASM, and ABS (`src/OVL0_RACE/car_update_time_step.c`)

Understeer and oversteer diagnostics compare actual yaw rate against kinematic Ackermann yaw rate for understeer deficit, and chassis slip angle opposing yaw rate for oversteer severity. Traction Control (`car_apply_traction_control()`) scans grounded driven wheels for peak negative longitudinal slip (wheelspin) against a threshold tightened by lateral G above 0.25× peak cornering grip, scaling throttle demand proportionally. ASM and ABS (`car_adjust_wheel_limits()`) tighten inside-wheel ABS slip thresholds under understeer, inject single-front-wheel stabilizing brake pressure (`FR` for positive yaw, `FL` for negative yaw) when oversteer exceeds threshold, and modulate per-wheel brake pressure down to a floor of 1 so active braking never clears.

## Engine torque, twin-stage turbo, hybrid, and CVT

`build_engine_curve()` and `eval_engine_curve_clamped()` (`src/RESIDENT/engine_curve.c`) convert each car's 16-point dyno table into Q12 rev/s and Q2 N·m, pre-dividing out steady-state boost (`eval_turbo_boost_clamped / engine_calc_turbo_boost`) so runtime spool lag scales down from the dyno curve. Linear engine braking scales with `engine_speed`, and `race_compute_throttle_output()` (`src/OVL0_RACE/car_transmission_and_engine.c`) applies a 500 RPM hysteresis rev limiter that cuts fuel at `max_rpm` and restores below `max_rpm - 500`.

`engine_init_turbo_curve()` and `race_compute_engine_output()` model up to two independent turbo stages (mode 0 concave parabola, mode 1 quadratic, mode 2 linear below `peak_rpm`, and 4× gentler parabolic falloff up to `3 * peak_rpm`). Closed-loop target turbine RPM feeds back the previous tick's boost gain and integrates per-stage spool lag; a blow-off valve arms above 93.75% throttle and fires a one-frame audio pulse on lift below 87.5%.

Two specialty powertrains live in `src/OVL0_RACE/car_wheel_update.c`: hybrid electric (`race_compute_speed_regulated_drive_torque()`, `mode == 1`, used by the Toyota Prius) combines electric motor torque minus speed-proportional back-EMF with an ICE governor that wakes above 3 km/h, holds 1,000 RPM up to 10 km/h, and ramps linearly to `settings->limit` at 130 km/h; CVT (`race_compute_variable_ratio_engine_output()`, `mode == 2`) slews effective ratio between `ratios[2] / ratios[1]` and 1.0 to hold peak-torque RPM.

## Transmission, clutch, and differentials

Automatic shifting (`determine_next_gear()` in `src/OVL0_RACE/car_suspension_and_gears.c`) requires a locked clutch (`active == 1`), all driven wheels grounded, and slip below peak-slip limits so the gearbox does not shift mid-air or mid-wheelspin; above 75% throttle, `downshift_rpm` drops by 500 RPM. The clutch state machine (`car->active`) runs four states: 0 disengaged (free rev), 1 locked (adds flywheel inertia to driven axles), 2 launch slip (locks with a 0.2 s shift lockout once synchronized), and 3 gear-change rev match.

`resolve_drivetrain_settings()` (`src/RESIDENT/engine_curve.c`) supports seven drivetrain topologies: 0 FR/MR/RR, 1 FF, 2 FF-biased viscous AWD, 3 50/50 open + viscous center AWD, 4 VCD variable center diff, 5 electronic ATTESA E-TS AWD (`race_compute_axle_torque_transfer_limit_q12()`, steering- and slip-modulated), and 6 fixed-split AWD. On rally and dirt courses (`course_entry[4] & 4`), AWD modes 0, 1, and 3 are forced to a fixed 50/50 split (`mode = 6`, `amount = 2048`), leaving only tunable VCD (2) free to hold custom splits.

The four-pass wheel and differential solver (`race_update_car_wheels()` in `src/OVL0_RACE/car_wheel_update_dispatch.c` and `car_wheel_update.c`) executes in order:

1. Road reaction and caliper torques (`race_compute_wheel_reaction_torques()`).
2. Active Yaw Control (AYC) for diff modes `'y'` (6) and `'t'` (7) (`race_apply_steering_biased_lsd_torque()`): above 10 km/h, biases target axle speed ±12.5% in the steer direction with an asymmetric +7/16 / -9/16 torque transfer, dissipating 2/16 (12.5%) as net slowing drag.
3. Center differential / axle torque split and trapezoidal angular integration.
4. Left/right differential solver across the 8 codes `"frnmhvyt"`: free (`f`), spool (`r`), open (`n`), mechanical/helical torque-sensing LSD (`m`/`h`), quadratic viscous LSD (`v`), and AYC/active (`y`/`t`).

## Tires, wear, combined slip, aero, and suspension

### Slip kinematics and wear

`race_car_compute_longitudinal_slip_ratios()` projects ground velocity onto wheel heading, treats wheels below `slip_threshold` (568 ≈ 0.5 km/h in `GT2_LOCALE_JP`, tightened ~8× to 70 ≈ 0.06 km/h in Western builds) as locked, clamps to `[-4096, +4096]`, and fades linearly below 20 km/h.

Tire wear (`drive_update_wear()`, `race_update_tire_wear_and_grip()`) accumulates only on asphalt (`surface == 0`) outside the pit lane and is disabled on dirt/rally courses. Tires follow a 3-segment curve: cold warm-up (`wear < 0`, reduced grip warming to 100% at 0), linear normal wear (`0..breakpoint`), and steep cliff wear (`breakpoint..max`). Wear scales vertical load before the 4-point nonlinear `load_curve` lookup; roll relative to the road plane combines with static camber through the 4-point `angle_curve` (0°..20°), then scales by surface grip.

### Combined slip, rolling resistance, and aerodynamics

Instead of a Euclidean friction circle, `race_evaluate_tire_slip_curves()` uses a one-way ceiling clamp: it returns longitudinal grip and a lateral grip ceiling (`wheel->limit`). Longitudinal force is never reduced by lateral slip angle; lateral force is looked up from the 8-point 0°..90° curve and clamped to `[-wheel->limit, +wheel->limit]`, with a viscous stabilizer damping low-speed lateral drift below 5 km/h.

Rolling resistance sums `wheel->load * race_surface_resistance_scale_q12[surface]` scaled by `g_race_resistance_curve`. In `car_update_aerodynamic_forces()`, static drag includes 10% of total downforce as induced drag, and full slipstream (`level == 4096`) scales `aero_scale` by `race_aero_force_base = 1024` (0.25), cutting 75% of both drag and front/rear downforce. For curb weight, `race_adjust_low_spec_f5a()` (`src/OVL0_RACE/race_car_performance.c`) clamps weights below 750 kg up to 750 and remaps 750..899 kg into 810..899 kg, giving every sub-750 kg car an 810 kg physics floor.

### Five-pass suspension (`update_car_suspensions()` in `src/OVL0_RACE/car_suspension_and_gears.c`)

1. Compression lengths and bottoming mask: computes road-to-body vertical cosine `inv_scale` and per-wheel `susp_len[k]`, flagging `car->ground_mask` when `susp_len < min_comp`.
2. Springs, progressive bump stops, and square-root dampers (`update_wheel_suspension_force()`): linear spring (10..255 mapping to 1.6..8.5 kgf/mm), quadratic bump stop below `bump_start`, and digressive `sqrt()` bump/rebound dampers fitted by `race_fit_damper_curve()` over 2-tick averaged compression velocity.
3. Quadratic anti-roll bars, downforce, and CG weight transfer: ARBs apply `±arb_k * ((comp_L - comp_R)² >> 12)` (quadratic in left-right travel difference), combined with front/rear downforce and longitudinal/lateral CG transfer into per-corner Scratchpad forces.
4. Pitch, roll, and heave integration: integrates springs first, then dampers with zero-crossing stability clamps so stiff dampers never invert angular velocity. Retains Gran Turismo 1's roll-damper mismatch where roll damping uses `cfg->pitch_lever_inv_inertia_f/r` instead of `cfg->roll_lever_inv_inertia_f/r` ([findings.md](../findings.md#verified-bugs-and-quirks-preserved-in-the-retail-code)).
5. Geometric bottoming clamp: resolves remaining `ground_mask` penetrations directly into `car->roll`, `car->pitch`, `car->pos_z`, and downward vertical velocity.
