# Replays, ghosts, and camera paths

Gran Turismo 2 replays are deterministic input-log simulations rather than keyframed position
recordings. During playback, `OVL0_RACE` re-runs the full fixed-point vehicle physics loop from a
delta-RLE bit-packed `InputStream` (`src/OVL0_RACE/camera/input_stream.c`, `race_input_control.c`),
while `src/OVL0_RACE/camera/camera_path.c` and `camera_presets.c` drive live chase/bumper views, nine
interactive replay cameras, and per-course `CameraEventList` trackside splines.

## Deterministic `InputStream` delta-RLE recording

Live play and replay playback share the identical quantization path in
`race_record_or_play_input_control()` (`src/OVL0_RACE/camera/race_input_control.c`): analog throttle and
brake inputs (`0..255`) right-shift by 4 into 4-bit nibbles (`0..15`) and expand through
`s_pedal_input_scale[16]` (`0, 273, 546, ..., 4096`) *before* feeding physics, guaranteeing that
live runs and saved replays see bit-identical pedal curves.

Each tick's 4-field driver packet `{ pad_flags, buttons, steer, throttle | (brake << 4) }` feeds
`input_stream_record()` (`src/OVL0_RACE/camera/input_stream.c`), which collapses identical consecutive
frames into variable-length runs (`input_stream_put_run()`):

| Header bit(s) | Meaning | Payload bytes following header |
| --- | --- | --- |
| Bits `0..2` | `repeat & 7` | Low 3 bits of identical-frame run length |
| Bit `3` (`0x08`) | `pad_flags` changed | 1 byte if set |
| Bit `4` (`0x10`) | `buttons` changed | 1 byte if set |
| Bit `5` (`0x20`) | `steer` changed | 1 byte if set |
| Bit `6` (`0x40`) | `throttle \| (brake << 4)` changed | 1 byte if set |
| Bit `7` (`0x80`) | Extended repeat count | 1–4 byte big-endian prefix varint for `repeat >> 3` (`goto one/two/three` tail labels) |

Recording continues for 5 seconds after crossing the finish line (1 second in license tests). When
saved to a `*REPLAY` Memory Card container (`pack_race_replay()` for full 6-car replays,
`pack_single_car_replay()` for best-lap ghosts), no additional gzip or LZSS pass is applied: all
space savings come from `InputStream` run-length encoding.

## Slot-1 ghosts, flying-lap interpolation, and Time Trial lap skipping

- **Full-physics ghost execution:** In Time Trial and License replays, slot 1 runs the complete
  vehicle dynamics pipeline from the saved `InputStream`, including suspension and wheel spin
  (while muting ghost audio on late-December discs under `GT2_MUTE_GHOST_CAR`).
- **Start-crossing pose interpolation (`race_interpolate_recorded_car_pose()`,
  `src/OVL0_RACE/physics/car_update_control_and_recording.c`):** Because flying-lap ghosts start at a sub-frame phase
  offset relative to the player's start/finish crossing, `race_interpolate_recorded_car_pose()`
  blends consecutive motion snapshots by the crossing fraction — wrapping yaw and track distance
  cleanly across the `0`/`length` seam — so ghosts do not stutter by up to 33 ms (NTSC) or 40 ms
  (PAL).
- **Ghost LOD translucency (`race_render_car_lod_for_view()`):** Depending on `g_race_type_selection`,
  ghost cars switch to `materialVariant = 3, lodOverride = 3` unconditionally or once camera
  distance drops below `0x30000` / `0x50000` so the player can see through a nearby ghost.
- **4-lap jump controls (`src/OVL0_RACE/camera/race_input_control.c`):** During Time Trial replays,
  pressing `L1` or `R1` jumps backward or forward across up to 4 recorded laps.

## Driving cameras and the 13 car-mounted presets

`camera_init_viewport()` (`src/OVL0_RACE/camera/camera_path.c`) initializes each `CameraView` (`320 × 240`
NTSC / `320 × 256` PAL, halved vertically for 2P split screen in `camera_set_viewport_projection()`).
During driving (`camera_update_driving_view()`), holding `0x200` flips to the rear view
(`view->flip = 1`), pressing `0x100` cycles `view->option` across bumper (`0`), near chase (`1`),
and far chase (`2`), and `g_race_start_countdown_frames` plays the timed grid fly-by sequence.

Chase camera offsets (`src/OVL0_RACE/camera/camera_presets.c`) adjust for full-screen vs split-screen
aspect ratios:

| Chase view | Full-screen `(Y, Z)` Q12 | Split-screen `(Y, Z)` Q12 | Projection distances `g_camera_projection_distances[4]` |
| --- | --- | --- | --- |
| Near chase (`0`) | `(117964, 353894)` | `(82575, 424673)` | `277` (standard), `216`, `190` |
| Far chase (`1`) | `(117964, 445644)` | `(106168, 557056)` | Scaled by `GT2_CAMERA_HALF_HEIGHT` (`132` NTSC / `121` PAL) |

`g_camera_car_presets[13]` defines 13 rigid car-mounted offsets and Euler angles: Preset `0`
(bumper, `y = 52428`), Presets `1..6` (front/rear three-quarter fender and wheel angles), Preset
`7` (rear-facing bumper, `yaw = 2048`), Presets `8..11` (left/right low side mounts at
`x = ±98304, y = 26214` facing forward or backward), and Preset `12` (`z = 983040, pitch = 1024`,
a high world-axis-locked top-down overhead camera reachable via `cam_mode == 3` in replays).

## Replay camera modes, spline paths, and GTE `LZCR` normalization

```mermaid
flowchart TD
    CTRL["camera_update_replay_controls (SQUARE cycles 9 modes; UP/DOWN switch target car)"] --> MODE{"cam_mode (0..8)"}
    MODE -->|"8 (Trackside event)"| EV["Match (lap % mod, track_pos) against CameraEventList"]
    MODE -->|"0..7 (Car-mounted / Chase / Overhead)"| CAR["Select chase view or g_camera_car_presets[0..12] (mode 3 -> Preset 12 overhead)"]
    EV --> EVTYPE{"CameraEvent type (0..3)"}
    EVTYPE -->|"0: Tracking path"| TRK["Evaluate piecewise-linear or Q24 cubic spline + FOV lerp"]
    EVTYPE -->|"1: Fixed world"| FIX["Fixed world camera position & orientation"]
    EVTYPE -->|"2: Car preset"| PRE["Bind car-mounted preset from event record"]
    EVTYPE -->|"3: Auto-zoom path"| ZOOM["Track car along spline; projection = camera_distance * 13824 / denom"]
    TRK & ZOOM --> DIR["camera_set_rotation_from_direction: COP2 LZCS/LZCR normalize -> fixed_sqrt -> camera matrix"]
```

In `camera_update_viewport()`, after computing the target pose, the camera derives frame velocity
`delta = pos - prev`, normalizes the direction vector with `normalize_scaled_vector()`, extracts
Euler angles via `matrix_to_rot()`, and caches forward (`axis_z`) and right (`axis_x`) unit vectors
consumed by 3D audio panning and Doppler calculations. Inside `camera_set_rotation_from_direction()`,
32-bit direction vectors are shifted into 15-bit precision using PlayStation GTE's hardware
leading-zero counter (`LZCS`/`LZCR`) ahead of `fixed_sqrt` so distant telephoto trackside cameras
never lose angular precision or overflow 32-bit squares.

Proof: `src/OVL0_RACE/camera/input_stream.c`, `src/OVL0_RACE/camera/race_input_control.c`, `src/OVL0_RACE/camera/camera_path.c`, `src/OVL0_RACE/camera/camera_presets.c`, `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `race_interpolate_recorded_car_pose()`, `src/OVL0_RACE/render/race_simulation_and_audio.c`, `race_render_car_lod_for_view()`.
