# Controllers, analog calibration, and force feedback

Gran Turismo 2 links eight Sony PlayStation Programmer Tool Runtime Library 4.7 `LIBPAD` modules (`src/lib/libpad/`: `pddirini.c`,
`pdmaiini.c`, `pdent2.c`, `pdent4.c`, `pdcmd1.c`, `pdcmd2.c`, `pdresres.c`, `pddirres.c`) behind a
layered resident controller stack (`src/RESIDENT/pad/`) that polls both controller ports on VSync,
normalizes digital, DualShock, Dual Analog, NeGcon, and Namco JogCon hardware protocols, and drives
both dual-motor rumble and directional steering-wheel force feedback.

## Dual-port VSync polling and source stack

At boot, `PadInitDirect()` binds Sony's raw DMA read buffers directly inside `g_pad_ports_state`.
`pad_ports_start_body()` installs the `pad_ports_vsync_callback` fallthrough entry
(`pad_ports_vsync_body()`) on `g_display_vsync_state.list` at
priority `0x10000` and invokes `PadStartCom()`. Every VSync, `pad_ports_vsync_body()` refreshes
actuator state and polls Port 1 (`id = 1`, `pad_id = 0x10`) followed by Port 0 (`id = 0`,
`pad_id = 0x00`):

1. **Actuator discovery (`pad_port_refresh_actuator_count`):** Inspects `PadGetState(port << 4)`:
   - `PadStateDiscon` / `PadStateFindPad`: resets `previous_count = -1`, `current_count = 0`.
   - `PadStateFindCTP1`: sets `current_count = 1` (original 1997 single-motor Dual Analog).
   - `PadStateStable`: queries `PadInfoAct(pad_id, -1, 0)` for the exact actuator count.
   - Any change between `previous_count` and `current_count` sets `e->align_pending = 1` so the
     next rumble update sends `PadSetActAlign()`.
2. **Scoped source stack (`pad_port_push_source()` / `pad_port_pop_source()`):** Menus, race loops,
   and `OVL5_MOVIE` push their own `PadMappingSource` onto `g_pad_ports_state.source[port]` and
   restore the previous owner on pop under `irq_critical_lock(0)` after zeroing `vibration[0..3]`
   and flushing one final `map->update` callback so rumble never sticks across screen transitions.
3. **Disconnect tracking (`GT2_PAD_TRACKS_CONNECTION`):** On `japan/arcade` (`SCPS-10116`),
   `PadMappingSource` stores a 16-bit `short type`. All five later discs split those two bytes into
   `unsigned char type, connected` (`connected = (type != 0)`), allowing `RaceViewLoop` to
   auto-pause immediately when a controller is unplugged mid-race.

## Hardware protocol decoding (`pad_source_poll()`)

`pad_source_poll()` inspects `raw[0]` (transfer status; nonzero forces `type = 0`), extracts the
high nibble `type = raw[1] >> 4`, inverts the active-low 16-bit button word `(data[0] | data[1] << 8) ^ 0xFFFF`,
and unpacks analog axes by Sony device type:

| Device type (`raw[1] >> 4`) | Hardware | Decoded axes | Handler in `pad_type_handlers[8]` |
| ---: | --- | --- | --- |
| `1` (`0x1x`) | PlayStation Mouse | Signed deltas `x = s[2]`, `y = s[3]` | Unbound (`0, 0`) |
| `2` (`0x2x`) | Namco NeGcon | 4 unsigned bytes: twist `data[2]`, I `data[3]`, II `data[4]`, L `data[5]` | `pad_update_analog_levels()` |
| `3` / `4` (`0x3x` / `0x4x`) | Digital pad (SCPH-1010 / 1080) | Digital buttons only | `pad_update_digital_buttons()` + `pad_update_vibration_levels()` (type 4) |
| `5` (`0x5x`) | Analog Joystick (SCPH-1110 / green LED Dual Analog) | 4 unsigned bytes `data[2..5]` (right X/Y, left X/Y) | `pad_update_buttons_and_axes()` + `pad_update_vibration_levels()` |
| `6` (`0x6x`) | Namco GunCon / 16-bit signed pair | Two 16-bit signed axes from `data[2..5]` | Unbound (`0, 0`) |
| `7` (`0x7x`) | DualShock / Dual Analog red LED | 4 unsigned bytes `data[2..5]` (right X/Y, left X/Y) | `pad_update_buttons_and_axes()` + `pad_update_vibration_levels()` |
| `14` (`0xEx`) | Namco JogCon wheel | 16-bit signed dial angle `data[2] | data[3] << 8`, byte `data[4]` | Mapped in race pad table (`pad_update_buttons_and_single_axis()` + `pad_update_directional_force()`) |

## Deadzone shaping, calibration, and race control binding

- **DualShock stick deadzone (`src/RESIDENT/pad/pad_axes.c`):** `pad_update_buttons_and_axes()`
  passes all four stick bytes through `pad_apply_axis_deadzone()`: values in `[91, 164]` snap to
  center `128`, while `[0, 90]` and `[165, 255]` stretch linearly across `[0, 127]` and `[128, 255]`
  (`value * 128 / 91`).
- **NeGcon centered-axis and pedal calibration (`src/RESIDENT/pad/analog_levels.c`,
  `pad_calibrate_centered_axis.c`):** `pad_level_calibrations[2]` defaults the twist axis to
  `{ lower = 0x40, dead_start = 0x78, dead_end = 0x88, upper = 0xC0 }` and the three analog buttons
  (I, II, L) to `{ low = 0x10, high = 0xF0 }` (recalibratable in `OVL1_TITLE` Options via `START` +
  `R1`). `pad_update_analog_levels()` also converts analog channels 1..3 crossing threshold `0x80`
  into synthetic menu button presses via `pad_map_level_thresholds()`.
- **JogCon range clamping (`src/RESIDENT/pad/pad_vibration.c`):**
  `pad_update_buttons_and_single_axis()` sign-extends the 16-bit wheel count, clamps to
  `pad_axis_ranges[id * 2]` (default `[-384, +384]`), and scales into `[0, 255]`.
- **Per-controller 11-action race remapping (`src/OVL0_RACE/render/race_simulation_and_audio.c`):**
  `race_pad_update()` selects one of four 11-entry rows from the player's key-binding record
  (`row 0` digital, `row 1` DualShock/Analog types 5 & 7, `row 2` NeGcon type 2, `row 3` JogCon
  type 14). Entries `< 128` bind digital button bits; entries `>= 128` bind analog axes (`code & 31`),
  supporting full-range (`128..159`), inverted half-axis (`160..191`), upper half-axis (`192..223`),
  and bidirectional split-stick (`224..255`) mappings.

## Vibration actuators and Namco JogCon force feedback

```mermaid
flowchart LR
    SIM["race_update_car_feedback(): drive/brake slip + damper_vib + surface_vib + hit_vib"] --> SRC["PadVibSource: force, level0 (small), level1 (large)"]
    SRC -->|"DualShock / Dual Analog"| VIB["pad_update_vibration_levels(): shift >> 4, clamp 0..255"]
    VIB -->|"act_count == 2"| DUAL["e->act = { a, b }; align { 0, 1, ff, ff, ff, ff }"]
    VIB -->|"act_count == 1 (1997 Dual Analog)"| SINGLE["a = (a == 0) ? (b >= 97) : a; e->act = { 64, a }"]
    SRC -->|"Namco JogCon (type 14)"| JOG["pad_update_directional_force(): dir = 0x10 CW / 0x20 CCW, mag 0..15 -> e->act[0] = mag | dir; align { 0, ff, ff, ff, ff, ff }"]
```

- **DualShock & Dual Analog (`pad_update_vibration_levels()`):** Scales `level0` (small motor) and
  `level1` (large motor) by `>> 4`, takes absolute values clamped to `255`, and calls
  `PadSetAct(port, e->act, 2)`. When `e->act_count == 1` (1997 single-motor Dual Analog), an active
  small motor or a large motor value `>= 97` sets byte 1 while byte 0 is fixed to `64`. Once
  `PadGetState(port) == 6` (`PadStateStable`) with `align_pending != 0`, it sends
  `pad_dual_actuator_alignment = { 0, 1, 255, 255, 255, 255 }`.
- **Namco JogCon (`pad_update_directional_force()`):** When `PadGetState(port) == 6`, converts
  signed `src->force` into direction bit `0x10` (positive) or `0x20` (negative) combined with a
  4-bit torque magnitude `((|force| + 255) >> 8) - 1` clamped to `0..15` (`0` clears both direction
  and torque), issues `PadSetAct(port, e->act, 1)`, and aligns with
  `pad_single_actuator_alignment = { 0, 255, 255, 255, 255, 255 }`.
- **Watchdog auto-decay (`pad_source_poll()`):** Every VSync decrements `source->vibration[3]`;
  when it reaches `-1`, all four vibration words clear automatically so a stalled main loop cannot
  leave motors vibrating indefinitely.

Proof: `src/RESIDENT/pad/pad_port.c`, `src/RESIDENT/pad/pad_vibration.c`, `src/RESIDENT/pad/pad_axes.c`, `src/RESIDENT/pad/pad_calibrate_centered_axis.c`, `src/RESIDENT/pad/analog_levels.c`, `src/RESIDENT/pad/bit_mapping.c`, `src/OVL0_RACE/render/race_simulation_and_audio.c`, `race_pad_update()`, `src/OVL0_RACE/session/race_progress.c`, `race_update_car_feedback()`.
