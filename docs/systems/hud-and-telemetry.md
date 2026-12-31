# Race HUD, gauges, telemetry, and result overlays

All in-race instrumentation, analog replay telemetry, tire-wear indicators, start countdowns,
course minimaps, and animated finish/license banners are rendered by `src/OVL0_RACE/hud/race_hud_countdown_results_and_gauges.c`
and `src/OVL0_RACE/hud/race_hud_race_display_and_sprites.c` alongside `race_draw_minimap()` (`src/OVL0_RACE/render/race_view_setup.c`) and the
post-race result pages (`src/OVL0_RACE/results/race_results_pages.c`,
`race_post_race_retry_and_prize_pages.c`, `arcade_result_page.c`, `race_license_pages.c`).

## Texture upload and per-frame HUD lifecycle

```mermaid
flowchart LR
    INIT["race_hud_init(): inflate GT2_VOL_HUD_PACK -> VRAM (512, 0) + per-car tachometer dials"] --> UPD["race_hud_update(): timers, countdown audio, finish state"]
    UPD --> GATE{"RACE_TYPE_DEMO or SELECT hidden?"}
    GATE -->|"No"| MODE["Replay CROSS / live hud_mode cascade"]
    MODE -->|"2: INPUTS"| INP["Pedal bars + rotated front-wheel steering -> fall through"]
    INP --> FULL["1: FULL — record panel, tach/speed/boost, tire wear/damage, 96x96 minimap"]
    MODE -->|"1: FULL (live default)"| FULL
    FULL --> POS["0: POSITION_ONLY — rank, lap, total/lap clocks"]
    MODE -->|"0: POSITION_ONLY"| POS
    UPD -->|"Finish triggered"| FIN["race_hud_draw_finish_results (128x84 G/S/B or 84x84 Kids Prize) -> s_results pages"]
```

On the first race entry of a view (`!hud[743]`), `race_hud_init()` inflates `GT2_VOL_HUD_PACK`
into `g_car_resource_workspace`, uploads the shared HUD sprite atlas to VRAM `(512, 0)`, and loops
over each entrant calling `race_hud_init_tachometer()` to select and upload that car's RPM-range
tachometer dial face from the pack into VRAM at `(512 + (*dial_u >> 2), *dial_v)`. It then resets
per-car display/comparison/message timers and arms both the start countdown
(`race_hud_init_countdown`) and finish sequence (`race_hud_init_finish_display`).

Every tick, `race_hud_update()` decrements each car's `display_frames`, `comparison_frames`, and
`message_timer`, increments `g_race_hud_time_frames` once `g_race_elapsed_time != 0`, triggers
countdown audio tones (`race_hud_update_countdown_audio`), and steps the finish sequence
(`race_hud_update_finish_display`), returning `0` when the finish animation concludes.

## Single-screen, split-screen, and replay HUD modes

`race_hud_draw_single_view()` and `race_hud_draw_split_view()` suppress all HUD elements during
`RACE_TYPE_DEMO` and when the player toggles `SELECT` (`src/OVL0_RACE/session/race_menu_loop.cpp`). During
replays, pressing `CROSS` cycles `camera->hud_mode` through three fall-through levels:

| `camera->hud_mode` | Elements drawn (fall-through cascade) |
| --- | --- |
| `RACE_HUD_MODE_INPUTS` (`2`) | Live pedal bars (`race_hud_draw_pedal_inputs`) + rotated front-wheel steering telemetry (`race_hud_draw_steering_inputs`) -> falls through to `FULL` |
| `RACE_HUD_MODE_FULL` (`1`, default live race) | Record/license target panel (`race_hud_draw_record_panel`), tachometer dial & needle + gear/speed readout + boost gauge (`race_hud_draw_tachometer_readout`, `race_hud_draw_tachometer_dial`, `race_hud_draw_boost_gauge`), tire wear/damage indicator (`race_hud_draw_tire_status`), and 96×96 minimap (`race_draw_minimap()`, omitted in split-screen) -> falls through to `POSITION_ONLY` |
| `RACE_HUD_MODE_POSITION_ONLY` (`0`) | Race position, lap counter, and total/lap timers (`race_hud_draw_position_and_times`) |

In 2-player split screen (`race_hud_draw_split_view()`), only Player 1 (`!bottom_view`) submits
the shared countdown and finish results, while a 2-pixel gray horizontal divider (`0xc6c6c6`) is
drawn at `y = 119 + GT2_HUD_TOP_OFFSET` (119 NTSC / 127 PAL) separating the upper and lower
320×120 (NTSC) or 320×128 (PAL) HUD regions.

### Regional PAL 256p vs NTSC 240p anchor shifts

| Widget | NTSC (`240p`) Y | PAL (`256p`) Y |
| --- | ---: | ---: |
| Top row (`position`, `record_panel`) | `16` | `24` (`16 + GT2_HUD_TOP_OFFSET`) |
| Split-time notification popup | `96` | `104` (`96 + 8`) |
| Course minimap (`96 × 96`) | `144` | `160` (`GT2_HUD_MAP_Y`) |
| Tachometer dial (`x = 276`) | `180` | `192` (`180 + GT2_HUD_LOWER_OFFSET`) |
| Boost gauge (`x = 224`) | `204` | `216` (`204 + 12`) |
| Pedal bars (`x = 192`) / Steering (`x = 150`) | `208` / `204` | `220` / `216` |
| Car notice message (`WRONG WAY`, pit prompts) | `182` | `200` (`GT2_HUD_MESSAGE_Y`) |
| Replay car-name heading / entry (`x = 16`) | `210` / `222` | `226` / `238` |

## Instrumentation and telemetry widgets

- **Tachometer, needle geometry, and boost gauge:** `race_hud_draw_gauge_needle_quad` rotates
  fixed-point needle vertices via `race_hud_rotate_point` into GPU flat quads over the uploaded
  dial face; `race_hud_draw_tachometer_readout` formats current gear, redline flash, and speed
  (km/h or mph via `GT2_FORWARD_SPEED_SCALE` / `GT2_SPEED_HUNDREDTHS`). Turbocharged cars render
  the analog vacuum/boost pressure gauge via `race_hud_draw_boost_gauge`.
- **Replay pedal bars (`race_hud_draw_pedal_inputs`):** Scales `throttle_input`, `brake_input`,
  and `handbrake_input` (`0..4096`) into three 6-pixel-wide vertical bars up to 21 pixels tall
  (`level * 21 / 4096`) behind the semi-transparent `pedal_gauge` overlay (`page | 0x20`).
- **Replay steering telemetry (`race_hud_draw_steering_inputs`):** Renders two live rotated wheel
  icons directly from `car->motion.wheels[0].steer_angle` and `wheels[1].steer_angle` (each drawn
  as a dark outlined quad plus green tire quad via `race_hud_rotate_point`), flanked by left/right
  directional arrows highlighted (`0x4080` vs dim `0x303030`) according to `steering_percent`.
- **Tire wear and bent-suspension status (`race_hud_draw_tire_status`):** Active whenever
  `g_race_tire_wear_enabled != 0` or `race_get_mode_rule_class() == 2` (mechanical damage mode).
  For each of the four wheels, `race_value_to_rgb()` converts `wear_indicator` into a cold-to-worn
  RGB color layer (blue -> green -> yellow -> red), while `menu_interpolate_color()` separately
  tints the wheel-damage level icon from `toe_correction` across `0..256`.
- **Course minimap (`race_draw_minimap()`, `src/OVL0_RACE/render/race_view_setup.c`):** Draws the 96×96
  course outline sprite (`tpage = 9`, `clut = 0x7f17`, `v = 144`) when `g_race_block_base[0xb1]` is
  enabled, projecting each active car's world `(x, z)` coordinates via `((coord * 163) >> 12) + 48`
  into 2×2 colored dots (red `0x0000FF` for the player, green `0x00FF00` for opponents) framed by
  4×4 black outlines.
- **Twelve car status notices (`race_hud_draw_car_message`):** Dispatches `car->motion.notice`
  codes `1..12` across `WRONG WAY` and eleven pit-lane instructions (`PIT_ENTRY`, `PIT_BRAKE`,
  `PIT_SPEED`, `PIT_SERVICE`, `PIT_WAIT`, `PIT_COMPLETE`, `PIT_EXIT`, `PIT_CLEAR`, `PIT_BLOCKED`,
  `PIT_EMPTY`, `PIT_RESUME`).

## Finish banners, Kids Prize animation, and post-race result pages

When a race or license test concludes, `race_hud_start_finish_display()` launches the multi-stage
finish timeline parameterized by `include/gt2_timing.h` (`GT2_RESULT_FINISH_WAIT` 146 NTSC / 121
PAL through `GT2_RESULT_END` 568 NTSC / 467 PAL). Holding `CROSS` or `CIRCLE` accelerates banner
animation 3× and post-race credit roll-up 10×. In license tests, `race_hud_draw_finish_results()`
selects a 128×84 banner for Gold/Silver/Bronze (`rank` 4/3/2) or the dedicated 84×84 square banner
(`g_race_finish_square_banner`) for the hidden Kids Prize pass (`rank == 1`). After the on-track
overlay clears, `RaceMenuLoop` enters `s_results` to present full standings, championship points,
Machine Test / Time Trial name entry (`race_results_pages.c`), and VSync-seeded prize-car reveals
(`race_post_race_retry_and_prize_pages.c`).

Proof: `src/OVL0_RACE/hud/race_hud_race_display_and_sprites.c`, `race_hud_init()`, `race_hud_update()`, `race_hud_draw_single_view()`, `race_hud_draw_split_view()`, `race_hud_draw_replay_car_name()`, `src/OVL0_RACE/hud/race_hud_countdown_results_and_gauges.c`, `race_hud_draw_finish_results()`, `src/OVL0_RACE/render/race_view_setup.c`, `race_draw_minimap()`, `include/gt2_hud_layout.h`, `include/gt2_timing.h`, `src/OVL0_RACE/results/race_results_pages.c`, `src/OVL0_RACE/results/race_post_race_retry_and_prize_pages.c`.
