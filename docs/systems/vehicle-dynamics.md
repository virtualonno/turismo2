# Vehicle dynamics

Gran Turismo 2 steps its six-car vehicle simulation once per active (unpaused) rendered frame in
32-bit and 64-bit integer fixed point, staging per-pass state inside the PlayStation's 1 KiB
Scratchpad RAM (`0x1F800000..0x1F8003FF`). This chapter covers the simulation cadence, fixed-point
units, per-tick execution order, driver inputs, steering geometry, electronic assists
(TCS/ASM/ABS), aerodynamics, slipstream, and curb-weight clamping; detailed engine, turbo,
drivetrain, tire, and five-pass suspension mechanics live in
[engine, drivetrain, and suspension](engine-drivetrain-and-suspension.md).

## Cadence and fixed-point units

Inside `RaceViewLoop::on_update()` (`src/OVL0_RACE/session/race_menu_loop.cpp`), the top-level
physics entry point `race_simulation_step()` (`src/OVL0_RACE/physics/car_update_control_and_recording.c`)
executes once per VSync-paced frame (`disp_wait_vsync(m_frame_interval)` in
`src/RESIDENT/menu/psx_view_loop.cpp`) only while the active-race guard `m_pause_player == 0`
holds; when a player pauses (`m_pause_player != 0`), `on_update()` branches directly into
`race_pause_menu_update()` and suspends physics, cameras, and car audio until resumed.
Session startup calls `race_set_rate(settings->rate)` (`src/OVL0_RACE/render/race_simulation_and_audio.c`),
where `GT2_REFRESH_HZ` (`include/gt2_timing.h`) is 60 Hz on NTSC and 50 Hz on PAL. Every retail
session builder hardcodes `frame_interval = 2`, leaving the `rate == 1` full-refresh path intact
but unused:

| Codepath | `frame_interval` | Simulation rate | Base `dt` (Q16 s) | Base `inverse_step` (Q12 Hz) | Elapsed clock step (1/3 ms units) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Retail NTSC (all modes, incl. 2P) | 2 | 30 Hz | `2184` (`65536 / 30`) | `122,880` (`30 × 4096`) | +100 (33.333 ms) |
| Retail PAL (all modes, incl. 2P) | 2 | 25 Hz | `2621` (`65536 / 25`) | `102,400` (`25 × 4096`) | +120 (40.000 ms) |
| Unused `rate == 1` NTSC | 1 | 60 Hz | `1092` (`65536 / 60`) | `245,760` (`60 × 4096`) | +50 (16.667 ms) |
| Unused `rate == 1` PAL | 1 | 50 Hz | `1310` (`65536 / 50`) | `204,800` (`50 × 4096`) | +60 (20.000 ms) |

Fixed-point helpers in `src/RESIDENT/car/engine_curve.c` (`fixed_mul_q12_trunc()`,
`fixed_mul_q16_trunc()`, `fixed_mul_q8_trunc()`, `fixed_mul_q12_low32_trunc()`,
`fixed_div_shift()`) use inline MIPS `mult`/`mflo`/`mfhi` sequences with sign-symmetric truncation
toward zero:

| Quantity | Format | Scale and conventions |
| --- | --- | --- |
| World coordinates, chassis dimensions, suspension travel | Q12 meters | `4096 = 1.0 m` (`(mm << 12) / 1000`) |
| Track centerline distance and AI lookahead | Q16 meters | `65536 = 1.0 m` (`pos_q12 << 4`) |
| Linear velocity and speed | Q12 m/s | `4096 = 1.0 m/s`; `1138` ≈ `1.0 km/h` |
| Angles (yaw, pitch, roll, steer, slip) | 12-bit binary turns | `4096 = 360° = 2π rad`; `25736 = 2π × 4096` |
| Engine speed (`engine_speed`) | Q12 rev/s | `((rpm << 12) / 60)` |
| Mass and forces | Q2 SI (4×) | `mass = kg << 2`; `g = 40141` (`9.8 × 4096`); `inv_mass = 2^22 / m` |
| Normalized pedals, grip, slip, time scale | Q12 scalar | `4096 = 1.0` |
| Per-car time step (`car->step`) | Q16 seconds | Staged at Scratchpad `0x1F800000` at the head of each pass |

## Per-tick simulation pipeline

```mermaid
flowchart TD
    Tick["race_simulation_step()"] --> Inputs["1. race_update_car_control_inputs()"]
    Inputs --> Dt["Per-car dt dilation, aero/slipstream, engine torque, tire wear & slip"]
    Dt --> Driver["Human pad/replay or AI driver -> Ackermann + toe + damage steering"]
    Driver --> Assists["Longitudinal slip ratios -> TCS + ASM/ABS brake modulation"]
    Assists --> Drive["race_update_drivetrains_and_tire_forces(): combined slip, wheels/diffs, body vel/yaw"]
    Drive --> Coll["2. race_update_car_collisions(): GTE MVMVA wall sweep, car-car impulses, overlap pushout"]
    Coll --> Surf["3. Wheel surface queries: GTE NCLIP heights & sinusoidal surface ripples"]
    Surf --> Susp["4. race_update_car_motion_and_orientation() -> update_car_suspensions() (5 passes)"]
    Susp --> Feedback["race_update_car_feedback(): rumble, skid/smoke, dust, audio -> ground pose -> wheel spin"]
    Feedback --> Prog["5. Progress, sector gaps, elapsed clock, license stop-zone, standings, catchup dt"]
```

## Driver inputs, steering, and electronic assists

### Pedal quantization, scaling, and ramp rates

In `race_record_or_play_input_control()` (`src/OVL0_RACE/camera/race_input_control.c`), analog
throttle and brake inputs (`0..255` from DualShock or NeGcon) right-shift by 4 into 4-bit replay
nibbles (`0..15`) and expand through `s_pedal_input_scale[16]` (`0, 273, 546, ..., 4096`) during
both live play and replay playback, guaranteeing bit-identical pedal streams. In
`car_process_control_input()` (`src/OVL0_RACE/physics/car_control.c`), when launch control is
inactive (`input->launch == 0`) and before low-speed assist runs, any non-zero analog pedal passes
through an affine compression map with intercept `512` (`12.5%` of `4,096`):

```math
v1
nibble = raw >> 4
scaled = s_pedal_input_scale(nibble)
pedal_out = ((scaled * 7) >> 3) + 512
```

Because the smallest non-zero entry in `s_pedal_input_scale[16]` is `273` (at nibble `1`), the
`12.5%` (`512/4096`) intercept is never reached directly; the smallest reachable non-zero analog
throttle or brake value is `750 / 4,096` (**18.31%**).

**Constructed trace (analog throttle, `input->launch == 0`, before low-speed assists):**

| Raw `pad->throttle` | Replay nibble (`raw >> 4`) | `s_pedal_input_scale[nibble]` | `car->throttle_input` | Fraction of `4,096` |
| ---: | ---: | ---: | ---: | ---: |
| `15` | `0` | `0` | `0` (skips remap) | `0.00%` |
| `16` | `1` | `273` | `((273 * 7) >> 3) + 512 = 750` | `18.31%` |
| `255` | `15` | `4,096` | `((4096 * 7) >> 3) + 512 = 4,096` | `100.00%` |

For digital buttons, `race_initialize_simulation_parameters()`
(`src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`) sets throttle and brake ramp rates to
`1,365`/tick at 30 Hz NTSC (`1,638`/tick at 25 Hz PAL, 0.10 s full throw), while handbrake snaps
immediately (`4,096`/tick).

### Speed-sensitive steering, countersteer unlock, and Ackermann geometry

`car_process_control_input()` reads a speed-sensitive steering ceiling from `config->steer_curve`.
Above 30.0 km/h (`0x855B`), whenever front slip angle exceeds `min(max_steer, config->max_steer)`,
the countersteer side unlocks dynamically up to `min(|slip_angle|, config->steer_rate_limit)` while
the turn-in side remains clamped; the countersteer ratio also feeds TCS to soften throttle cuts
mid-drift.

Digital steering integrates a second-order spring-damper (`race_steer_error_gain = 409600`,
`race_steer_velocity_damping = 20480`, centering gain `204800`); analog steering applies either
the 9-point `race_analog_steer_curve` or quadratic shaping `(steer * steer) >> 12`, slewed at
~130°/s. Front wheels receive inside/outside Ackermann scales (`atan2(L, L ∓ t_f/2) << 3`) plus
static front and rear toe. Under mechanical damage (`car_get_mode_rule_class() == 2`), each wheel's
`impact_damage` offsets its steering angle (`FL -`, `FR +`, `RL +`, `RR -`), pulling bent
suspensions off line until repaired in the pits.

### TCS, ASM, and ABS

Understeer and oversteer diagnostics compare live yaw rate against kinematic Ackermann yaw rate
for understeer deficit, and chassis slip angle opposing yaw rate for oversteer severity:

- **Traction Control (`car_apply_traction_control()`):** Scans grounded driven wheels for peak
  negative longitudinal slip (wheelspin) against a threshold tightened when lateral G exceeds 0.25×
  peak cornering grip, reducing throttle proportionally.
- **ASM and ABS (`car_adjust_wheel_limits()`):** Tightens inside-wheel ABS slip thresholds under
  understeer, injects single-front-wheel stabilizing brake pressure (`FR` for positive yaw, `FL`
  for negative yaw) when oversteer exceeds threshold, and modulates per-wheel brake pressure down
  to a floor of `1` so active braking never clears.

## Aerodynamics, slipstream, and the 810 kg physics mass floor

- **Rolling resistance and induced aerodynamic drag:** Rolling resistance sums
  `wheel->load * race_surface_resistance_scale_q12[surface]` scaled by `g_race_resistance_curve`.
  In `car_update_aerodynamic_forces()` (`src/OVL0_RACE/physics/car_update_control_and_recording.c`), total static drag
  adds 10% of front and rear downforce as induced drag.
- **Slipstream downforce cut (`car_proximity_and_wall_collision.c`, `car_update_control_and_recording.c`):**
  `race_update_car_pair_proximity()` builds slipstream whenever a lead car exceeds 100 km/h
  (`113,800` Q12 m/s) within a 1.0 s wake (capped at 100 m) without checking the trailing car's
  heading. At full draft (`slipstream_level == 4,096`), `car_update_aerodynamic_forces()` multiplies
  both drag and front/rear downforce by `race_aero_force_base = 1,024` (0.25×), cutting cornering
  downforce by 75%:

```math
v1
q_dyn = (abs(v_lon) >> 5)^2 >> 12
k_aero = (1024 + (((4096 - 1024) * (4096 - slipstream_level)) >> 12)) * q_dyn >> 12
F_drag = (aero_drag_area * k_aero) >> 12
F_down_axle = (aero_downforce_area * k_aero) >> 12
```

- **810 kg curb-weight physics floor (`src/OVL0_RACE/physics/race_car_performance.c`):**
  `race_adjust_low_spec_f5a()` clamps curb weights below 750 kg up to 750 before remapping
  `750..899` kg into `810..899` kg, leaving its `<= 400` kg branch unreachable and giving every
  sub-750 kg car an 810 kg physics mass floor:

```math
v1
m_phys = 600 + frac((max(m_spec, 750) - 400) * 300, 500)
```

- **Known integration quirks:** Repeated Front-Left cornering-drag reads (`wheels[0].lateral_force`),
  braking zero-crossing `time_step_q16` acceleration under-scaling, stale Scratchpad `dt` in
  chase-camera smoothing, and lost negative slip magnitude in tire feedback are audited in
  [physics-and-simulation-anomalies.md](../findings/physics-and-simulation-anomalies.md).

Proof: `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `src/OVL0_RACE/physics/car_collision_and_time_scaling.c`, `src/OVL0_RACE/physics/car_control.c`, `src/OVL0_RACE/camera/race_input_control.c`, `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `src/OVL0_RACE/physics/car_proximity_and_wall_collision.c`, `src/OVL0_RACE/physics/race_car_performance.c`, `src/OVL0_RACE/render/race_simulation_and_audio.c`, `src/RESIDENT/car/engine_curve.c`, `include/gt2_timing.h`.
