# Engine synthesizer, race effects, and XA music

During a race, up to six vehicles compete for PlayStation's 24 SPU voices alongside shared impact
and surface effects while `MUSIC.DAT` streams continuous stereo CD-XA audio directly into the SPU's
CD mixer. `src/OVL0_RACE/render/race_car_geometry_sound_and_sky.c`, `src/OVL0_RACE/render/race_simulation_and_audio.c`,
`src/RESIDENT/audio/sound_driver.c`, and `src/RESIDENT/audio/bgm_table.c` coordinate SPU bank
allocation, dual-channel `ENGN` RPM synthesis, 3D Doppler pitch shifting, tire/turbo effects, and
regional soundtrack playback.

## Per-race SPU bank loading (`race_setup_car_sound_banks()`)

Because SPU RAM holds only 512 KiB minus `/sound/sys.ins` and reverb memory,
`race_setup_car_sound_banks()` (`src/OVL0_RACE/render/race_car_geometry_sound_and_sky.c`) snapshots
`sound_buffer_state` before loading transient race banks into a 1,024-byte workspace and restores
the watermark afterward:

- **Player vehicle banks:** Loads two `ENGN` slots per human car (1 car in 1P, 2 cars in 2P split
  screen): the base engine bank (`first_car_bank_id + group * 9`) and the car's exhaust/muffler
  upgrade variant (`car_bank_id + sound_variant_index + 1`).
- **AI opponent shared banks:** In 1-player races (`car_count < 2`), the remaining two SPU bank
  slots load two shared opponent engine banks (`GT2_VOL_SOLO_BANK_A` and `GT2_VOL_SOLO_BANK_B`),
  selected per AI car by `car->is_turbo` (`race_start_car_voice()`).
- **Shared race effect bank:** `race_start_sound_bank_once()` loads the shared collision, blow-off
  valve, turbo whine, road noise, and tire-screech sample bank (`race_shared_effect_sound_bank`).

## Six-voice car audio channels and priority groups

`race_init_car_voice()` binds each active car to up to six SPU channels grouped into a contiguous
priority band (`base_priority = voice->priority_group * 6`, where the active viewport's player car
takes `priority_group = 1` and camera-sorted opponents take `voiceIndex + 1`):

| Channel | Priority offset | Player (`voice_mode == 0`) | AI (`voice_mode == 1`) | Function |
| --- | ---: | --- | --- | --- |
| `engine0` | `+0` | Active (on-throttle `ENGN`, muted flag 1) | Disabled | Primary on-throttle engine loop (`engine_sound_update()`) |
| `engine1` | `+1` | Active (off-throttle/exhaust `ENGN`) | Active (`× 3276/4096` = 0.8×) | Off-throttle / opponent engine loop (`engine_sound_update()`) |
| `effect_voice0` | `+2` | Active (`(previous_rpm << 12) / 6144` pitch) | Active | Turbocharger / supercharger spool whine (`boost_level`) |
| `effect_voice2` | `+3` | Active | Active | Surface type 1 (kerb / rumble strip) pitch & gain |
| `effect_voice3` | `+3` | Active (`× 614/4096` pitch) | Active | Surface type 5 (gravel / dirt / off-road) noise |
| `effect_voice1` | `+4` | Active | Active | Surface type 0 (asphalt tire squeal / road scrub) |
| One-shot SFX | `+0` | `boost_delta > 0` -> sample 4; impact -> sample 5 | Impact -> sample 5 | Turbo blow-off valve hiss (`race_play_car_sound_effect()`) & wall/car impacts |

### Dual-voice `ENGN` RPM crossfader (`engine_sound_update()`)

In `src/RESIDENT/audio/sound_driver.c`, `engine_sound_update()` clamps RPM to `>= 200`, selects
the two adjacent RPM-banded ADPCM loops bracketing the current RPM, crossfades between them along a
quarter-wave sine curve (`gt_sin_tbl`), clamps pitch slew to `2×` / `0.5×` and volume slew to
`±4096` per tick to prevent SPU zipper artifacts, and enables hardware reverb (`rev = 1`,
`adsr = 0x3000F`).

## 3D distance attenuation, stereo panning, and Doppler shift

`race_render_car_lod_for_view()` and `race_update_car_voice_params()`
(`src/OVL0_RACE/render/race_simulation_and_audio.c`) compute spatial audio relative to the active camera:

```mermaid
flowchart LR
    DIST["Octagonal 3D camera distance: max + mid/2 + min/4"] --> ATT["Overlapped MIPS_DIV_START: attenuation = (0x80000 or 0x18000) / ((dist >> 16) + 1), cap 16384"]
    ATT --> PAN["GTE dot products: pan_right_q12 = dot(dir, right), pan_q12 = dot(dir, up) -> voice_pan_volume()"]
    PAN --> DOP["Doppler ratio = ((ref + b) << 12) / (ref + a) when camera speed range < ref/2"]
    DOP --> MIX["Interior vs chase/replay mix (bumper/chase locks player gain=4096, pan=0, level=16384)"]
    MIX --> OUT["race_update_car_voice() -> engine_sound_update() + 4x sound_effect_voice_update()"]
```

- **Distance attenuation:** Uses numerator `0x80000` for player/replay cars or `0x18000` for
  non-replay AI opponents, dividing by `(cameraDistance >> 16) + 1`, capping at `16384`, and
  silencing distant AI cars whose attenuation falls below `1024`.
- **3D Doppler equation:** Whenever camera speed `range < doppler_reference_speed >> 1`, computes
  radial car velocity `a` and radial camera velocity `b` along `carDirection` via
  `gte_svector_dot_q12()` and sets pitch multiplier `ratio = ((long long)(ref + b) << 12) / (ref + a)`.
- **Player driving-view override:** During live driving (`!replay` and `!voiceView->inside`), the
  player's own car locks Doppler `gain = 4096`, center pan `0`, and full level `16384`, selecting
  distinct `(throttle, brake, clutch)` mix ratios for bumper (`12288, 6144, 12288`) versus chase
  (`8601, 11059, 8601`) cameras.
- **Ghost-car muting (`GT2_MUTE_GHOST_CAR`):** On the four late-December discs, ghost cars silence
  their engine and tire feedback inside `src/OVL0_RACE/session/race_progress.c`.

## Regional `MUSIC.DAT` CD-XA race soundtracks

`g_music_data_table[21]` (`src/RESIDENT/audio/bgm_table.c`) defines 21 interleaved CD-XA tracks per
region inside `MUSIC.DAT`: 6 region-specific race music tracks (`0..5`) followed by 15 Masahiro
Andoh / Isamu Ohira menu and race cues (`ohira_01`..`ohira_18`, tracks `6..20`):

| Track slots | Japan (`GT2_LOCALE_JP`, 2× XA `0xc0`, vol 192) | North America (`GT2_LOCALE_US`, 1× XA `0x40`, vol 240) | Europe (`GT2_LOCALE_EU`, 1× XA `0x40`, vol 240) |
| --- | --- | --- | --- |
| `0..5` (race BGM) | `M01J`, `M03J`, `M04J`, `M05J`, `M07J`, `M08J` | Apollo 440, Garbage, Rob Zombie, Soul Coughing, Stone Temple Pilots, The Crystal Method | Alex Gifford (`"Alex Grifford"`), Ash, Everything But The Girl, Fatboy Slim, Mansun, Stereophonics (`"The Theif"`) |
| `6..20` (menu & shared) | `ohira_01`..`ohira_18` (2× sector spans) | `ohira_01`..`ohira_18` (1× sector spans) | `ohira_01`..`ohira_18` (1× sector spans) |

Proof: `src/OVL0_RACE/render/race_car_geometry_sound_and_sky.c`, `src/OVL0_RACE/render/race_simulation_and_audio.c`, `src/OVL0_RACE/session/race_progress.c`, `src/RESIDENT/audio/sound_driver.c`, `src/RESIDENT/audio/bgm_table.c`, `include/gt2_timing.h`.
