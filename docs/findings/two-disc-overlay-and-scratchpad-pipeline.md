---
schema: monograph.findings.v1
slug: two-disc-overlay-and-scratchpad-pipeline
title: Two-disc overlay architecture, 0-byte retail heap, and Scratchpad pipeline
kind: hardware-trap
status: evidenced
basis: [source, build-diff]
builds: [japan-arcade, usa-arcade, japan-sim, europe-arcade, europe-sim, usa-sim]
order: 80
---

# Two-disc overlay architecture, 0-byte retail heap, and Scratchpad pipeline

Gran Turismo 2 ships as a two-disc game in every region—Disc 1 Arcade Mode and Disc 2 Gran Turismo
/ Simulation Mode—yet every disc contains one structurally symmetric executable and all six
runtime overlays (`OVL0_RACE` through `OVL5_MOVIE`) inside `GT2.OVL`. Separating the two discs
requires only four compile-time routing constants and four cross-disc Memory Card bridges. Beneath
that disc split sits a ruthless PlayStation memory architecture: the permanent `RESIDENT` kernel
packs `OVL0_RACE` down to a literal 0-byte clearance on European discs, deliberately collapses the
CRT heap to zero bytes on retail 2 MiB consoles while expanding to 6 MiB on 8 MiB devkits, inflates
gzip overlays through a cooperative `$sp`-pivoting coroutine, and time-slices the 1 KiB Scratchpad
(`0x1F800000..0x1F8003FF`) across eight hand-written COP2/GTE assembly renderers and four physics
passes.

## Six-disc overlay symmetry and 0-byte European clearance

Every Gran Turismo 2 disc boots a single PS-X executable at `0x80010000` (`$sp = 0x801FFF00`,
`gp0 = 0`) that concatenates the disposable `BOOT` prefix (`0x80010000..pc0`) ahead of the
permanent `RESIDENT` kernel (`pc0.._edata`), while `GT2.OVL` stores all six runtime overlays as
`gzip -9` streams linked at `0x80010000`. Across the one-month mastering window from November 28
to December 29, 1999, Polyphony Digital sized every disc's `pc0` entry point to
`0x80010000 + align16(sizeof(OVL0_RACE))`, fitting the largest overlay directly beneath `RESIDENT`
with zero wasted kilobytes.

| Build | Serial | `GT2.OVL` build (UTC) | `OVL0_RACE.bin` raw size | `OVL0_RACE` end | `RESIDENT` `pc0` | Clearance (`pc0 - end`) |
| --- | --- | --- | ---: | --- | --- | ---: |
| `japan/arcade` | `SCPS-10116` | `1999-11-28T18:59:29Z` | `0x4D208` (`315,912 B`) | `0x8005D208` | `0x8005D210` | `8 B` |
| `usa/arcade` | `SCUS-94455` | `1999-12-11T15:20:44Z` | `0x4D5B4` (`316,852 B`) | `0x8005D5B4` | `0x8005D5C0` | `12 B` |
| `japan/sim` | `SCPS-10117` | `1999-12-22T09:33:51Z` | `0x4D4C8` (`316,616 B`) | `0x8005D4C8` | `0x8005D4D0` | `8 B` |
| `europe/arcade` | `SCES-02380` | `1999-12-28T08:26:34Z` | `0x4D640` (`316,992 B`) | `0x8005D640` | `0x8005D640` | **`0 B`** |
| `europe/sim` | `SCES-12380` | `1999-12-28T08:26:47Z` | `0x4D640` (`316,992 B`) | `0x8005D640` | `0x8005D640` | **`0 B`** |
| `usa/sim` | `SCUS-94488` | `1999-12-29T06:32:30Z` | `0x4D5F8` (`316,920 B`) | `0x8005D5F8` | `0x8005D600` | `8 B` |

### European discs leave zero bytes between inflated OVL0_RACE and RESIDENT pc0

Because both European 5-language PAL pressings (`europe/arcade` and `europe/sim`) grew
`OVL0_RACE.bin` to `316,992` bytes (`0x4D640`), an exact multiple of 16 bytes, inflating overlay
slot `0` at `0x80010000` writes its final byte to `0x8005D63F`—immediately abutting the first
instruction of `crt0_resident_entry()` at `pc0 = 0x8005D640` with zero bytes of margin. Any single
extra instruction added to `OVL0_RACE` on Europe would have forced relocating `RESIDENT` upward and
re-linking every overlay against a new resident symbol table. Across all six discs, Arcade discs
still bundle a complete `OVL4_GTMENU` and Simulation discs still bundle `OVL2_ARCADE` and
`OVL3_CARPREP` inside `GT2.OVL` (with `europe/arcade` and `europe/sim` sharing a byte-identical
`OVL3_CARPREP.bin`), meaning disc identity is controlled by four macros rather than separate
codebases.

Basis: source, build-diff, retail-media
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `docs/build-identities.md`, `src/RESIDENT/boot/overlay_dispatch.c`, `src/RESIDENT/crt0.s`.

## Disc-role routing constants and cross-disc Memory Card bridges

Four preprocessor macros in `include/gt2_race_config.h` govern whether a build behaves as Disc 1
(Arcade Mode) or Disc 2 (Gran Turismo / Simulation Mode):

| Macro (`include/gt2_race_config.h`) | Arcade Disc (`GT2_DISC_ARCADE`) | Simulation Disc (`GT2_DISC_GT_MODE`) | Behavioral role |
| --- | ---: | ---: | --- |
| `GT2_TITLE_START_MODE` | `1` | `4` | Mode selector dispatched from Title screen confirm |
| `GT2_TITLE_START_FLAG` | `1` | `3` | Transition flag passed into title controller |
| `GT2_TITLE_START_OVERLAY` | `2` (`OVL2_ARCADE`) | `4` (`OVL4_GTMENU`) | Target overlay slot loaded from Title menu |
| `GT2_RACE_DEFAULT_RETURN` | `5` (`OVL5_MOVIE`) | `1` (`OVL1_TITLE`) | Initial boot overlay target after `BOOT` splash |

Because Arcade Mode and Gran Turismo Mode run from separate physical discs, progression crosses
between them exclusively through four shared fields inside the unified `*GAME` Memory Card save:

```mermaid
flowchart LR
%% caption: Compile-time disc routing and the four Memory Card bridges linking Gran Turismo Mode (Disc 2) to Arcade Mode (Disc 1).
    SIM["Disc 2 (GT Mode): GT2_TITLE_START_OVERLAY = 4, RETURN = 1"] --> SAVE["Unified *GAME Save (32,416 B / 4 blocks, Arcade serial prefix, IEEE CRC-32)"]
    SAVE --> B1["Bridge 1: Shared filename (BISCPS-10116 / BASCUS-94455 / BESCES-02380 GAME)"]
    SAVE --> B2["Bridge 2: License tables (+0x1618) -> arcade_is_course_group_available() tracks"]
    SAVE --> B3["Bridge 3: Home Garage (+15476, 16,424 B) & Guest Garage RAM (+31900, 16,424 B)"]
    SAVE --> B4["Bridge 4: g_race_block_base[533] = 1 (GTW win) -> Goodies GT Ending Movie"]
    B1 --> ARC["Disc 1 (Arcade Mode): GT2_TITLE_START_OVERLAY = 2, RETURN = 5"]
    B2 --> ARC
    B3 --> ARC
    B4 --> ARC
```

### Four Memory Card bridges unify Arcade and Simulation progression under Arcade disc serials

1. **Shared Arcade-serial filenames and IEEE CRC-32 container:** Both discs in each region read and
   write the identical 4-block (`32,416` B) `*GAME` save named after the Arcade disc's product
   serial—`BISCPS-10116GAME` (Japan), `BASCUS-94455GAME` (North America), and `BESCES-02380GAME`
   (Europe)—verified by `card_validate_read_block()` (`src/RESIDENT/save/resident_replay_dir_and_media.c`)
   against a 4-byte reflected IEEE 802.3 CRC-32 (`0xEDB88320`, `compute_data_checksum()` in
   `src/RESIDENT/runtime/checksum.c`) covering the 512-byte PlayStation `"SC"` header plus the
   31,900-byte raw snapshot of `g_race_block_base`.
2. **GT Mode licenses unlock Arcade tracks:** The `6 * 10 * 164 B` license records persisted at
   file offset `+0x1618` are queried directly by `arcade_is_course_group_available()`
   (`src/OVL2_ARCADE/car/arcade_entries_and_courses_us_arcade.c`) to gate Arcade road and rally
   course groups (`B` through `S`).
3. **Dual 16,424-byte Home and Guest Garages:** Player 1's 100-car Home Garage (`slots[0]`,
   `16,424 B`) persists at `g_race_block_base + 15476` (`+0x3C74`, file offset `+0x3E74`). Inside
   Arcade Mode, the Load Guest Garage screen (`src/OVL2_ARCADE/records/arcade_record_menu.c`,
   `arcade_record_handlers.c`) reads a second Memory Card's `*GAME` file, verifies its CRC-32, and
   copies its 16,424-byte garage into the RAM-only slot `slots[1]` at `g_race_block_base + 31900`
   (`+0x7C9C`) immediately past the persisted save boundary, allowing 2-player garage battles
   without altering Player 1's save.
4. **GT World League championship unlocks the Arcade Goodies ending:** Winning the GT World League
   championship (`result->record_eligible` in `gt_init_post_race_prize_page()`,
   `src/OVL0_RACE/results/race_post_race_retry_and_prize_pages.c`) writes `g_race_block_base[533] = 1`
   (`+0x215`), which `OVL2_ARCADE`'s Bonus Items / Goodies menu
   (`src/OVL2_ARCADE/records/arcade_record_and_text_menus.c`) inspects to unlock the GT Mode Ending
   Movie entry.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/gt2_race_config.h`, `src/RESIDENT/save/resident_replay_dir_and_media.c`, `card_pack_game_save()`, `card_validate_read_block()`, `src/RESIDENT/runtime/checksum.c`, `compute_data_checksum()`, `src/OVL2_ARCADE/car/arcade_entries_and_courses_us_arcade.c`, `arcade_is_course_group_available()`, `src/OVL2_ARCADE/records/arcade_record_menu.c`, `src/OVL2_ARCADE/records/arcade_record_handlers.c`, `src/OVL2_ARCADE/records/arcade_record_and_text_menus.c`, `src/OVL0_RACE/results/race_post_race_retry_and_prize_pages.c`, `gt_init_post_race_prize_page()`.

## Main RAM layout, 0-byte retail heap, and coroutine overlay inflation

Gran Turismo 2 partitions the PlayStation's 2 MiB main RAM (`0x80000000..0x801FFFFF`) statically
at link time so that dynamic heap allocation is eliminated on retail consoles while still turning
8 MiB PlayStation development units into zero-seek RAM-cached overlay machines automatically.

```memory-map
v1
title "2 MiB retail PlayStation RAM and 8 MiB devkit layout (usa/sim SCUS_944.88)"
caption "Half-open [lo, hi) main RAM partitions showing _edata.._fbss retail GT2.OVL staging, persistent RESIDENT BSS, 0-byte retail CRT heap, and 8 MiB devkit expansion."
region 0x80000000..0x80010000 label="PlayStation BIOS" note="64 KiB kernel vectors, IRQ, CD/CARD BIOS" fill=hatch
region 0x80010000..0x8005D600 label="Overlay slot (BOOT / OVL0..OVL5)" note="309.5 KiB (0x4D600 B); sized to align16(OVL0_RACE)" fill=solid
region 0x8005D600..0x800A8D5C label="RESIDENT kernel" note="301.8 KiB (.text/.rdata/.data to _edata)" fill=light
region 0x800A8D5C..0x801C93B0 label="Overlay BSS + retail GT2.OVL staging" note="1,181,268 B (_edata.._fbss); wiped each switch" fill=white
region 0x801C93B0..0x801F0D60 label="RESIDENT persistent BSS" note="162,224 B (_fbss.._end); zeroed once in crt0" fill=light
region 0x801F0D60..0x801FFF00 label="CRT heap (0 B retail) & 64 KiB stack" note="60.4 KiB below $sp = 0x801FFF00" fill=white
region 0x80200000..0x80800000 label="Devkit 8 MiB extended RAM" note="6 MiB heap; caches full ~290 KiB GT2.OVL" fill=hatch
overlay at=0x80010000 size=0x4D5F8 label="OVL0_RACE (316,920 B)"
overlay at=0x80010000 size=0x23DE4 label="BOOT (146,916 B)"
marker at=0x8005D600 label="pc0 = 0x8005D600"
marker at=0x800A8D5C label="_edata = 0x800A8D5C"
marker at=0x801C93B0 label="_fbss = 0x801C93B0"
marker at=0x801F0D60 label="_end = 0x801F0D60"
marker at=0x801FFF00 label="$sp = 0x801FFF00"
```

### The 0-byte retail heap trick forces CD staging into _edata while caching GT2.OVL on 8 MiB devkits

During startup, `crt_init_heap()` (`src/RESIDENT/memory/hp_init.c`) rounds `_end` up to a 16-byte
boundary (`heap_start = ((int)(_end + 15) & -16) | 0x80000000`) and subtracts a 64 KiB safety
guard (`g_heap_safety_margin_bytes = 65536`) from the boot stack pointer (`g_crt_saved_sp = 0x801FFF00`),
obtaining `heap_end = 0x801EFF00`. Only when `heap_start < heap_end` does `size` become positive;
otherwise `initBlockHeap()` receives `size = 0`.

On five of the six retail 2 MiB builds (`usa/sim`, `usa/arcade`, `japan/sim`, `europe/arcade`, and
`europe/sim`), `_end` exceeds `0x801EFF00` (reaching `0x801F0D60` on `usa/sim`), making the CRT
heap literally **0 bytes** on retail consoles. Even on `japan/arcade` (`SCPS-10116`), where a
smaller volume table leaves `3,680` bytes below `0x801EFF00`, `boot_load_gt2_overlay()`
(`src/BOOT/boot_overlay_loader.c`) requests the full `285–290 KiB` size of `GT2.OVL` from
`heap_alloc_best_fit()`. Every retail 2 MiB console therefore receives `NULL`, keeps only the
48-byte overlay directory in `g_overlay_archive_table`, and streams `GT2.OVL` from CD into
`_edata` on each overlay transition. On an 8 MiB development unit (`$sp` near `0x807FFF00`), the
identical `crt_init_heap()` calculation yields ~6 MiB of heap, `heap_alloc_best_fit()` succeeds
without any devkit `#ifdef`, and `GT2.OVL` stays resident in upper RAM for instant memory-to-memory
overlay switching.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/memory/hp_init.c`, `crt_init_heap()`, `g_heap_safety_margin_bytes`, `src/BOOT/boot_overlay_loader.c`, `boot_load_gt2_overlay()`, `src/RESIDENT/boot/overlay_dispatch.c`.

### Overlay switches unwind through setjmp/longjmp and inflate via a $sp-pivoting gzip coroutine

```timing
v1
title "Retail 2 MiB overlay switch sequence (overlay_switch_to_entry -> longjmp root dispatch)"
caption "Each mode switch preserves RESIDENT BSS while silencing 24 SPU voices, staging GT2.OVL in _edata, inflating into 0x80010000 via the $sp-pivot coroutine, flushing I-cache, wiping _edata.._fbss, and unwinding to overlay_dispatch_entry()."
unit "logical phase order"
lane "RESIDENT Dispatcher"
lane "SPU & CD Stream"
lane "Gzip Coroutine ($sp)"
lane "Overlay Slot (0x80010000)"
span "RESIDENT Dispatcher" range=0.0..1.0 label="Save s_overlay_entry_args[4]" fill=light
span "SPU & CD Stream" range=1.0..2.2 label="Silence 24 SPU voices (KOFF)" fill=white
span "SPU & CD Stream" range=2.2..4.4 label="Read ~290 KiB GT2.OVL -> _edata" fill=solid
span "Gzip Coroutine ($sp)" range=4.4..7.2 label="PSX_START_INFLATE -> inflateGzipStream()" fill=light
span "Overlay Slot (0x80010000)" range=4.4..7.2 label="Write raw OVL image (up to 317 KiB)" fill=solid
span "RESIDENT Dispatcher" range=7.2..8.2 label="FlushCache() (4 KiB I-cache)" fill=white
span "RESIDENT Dispatcher" range=8.2..9.4 label="overlay_clear_edata_to_fbss() (1.18 MiB)" fill=light
event "RESIDENT Dispatcher" at=9.6 label="longjmp(s_overlay_dispatch_context, entry)"
edge from="Save s_overlay_entry_args[4]" to="Silence 24 SPU voices (KOFF)" label="overlay_load_by_index"
edge from="Read ~290 KiB GT2.OVL -> _edata" to="PSX_START_INFLATE -> inflateGzipStream()" label="_edata + off"
edge from="Write raw OVL image (up to 317 KiB)" to="FlushCache() (4 KiB I-cache)" label="EOF longjmp(2)"
```

Because an overlay cannot safely overwrite its own stack frame while replacing `0x80010000..pc0`,
`overlay_dispatch_entry()` (`src/RESIDENT/boot/overlay_dispatch.c`) captures a permanent root frame
in `s_overlay_dispatch_context` via `setjmp()`. Calling `overlay_switch_to_entry(mode, entry, ...)`
stashes up to four variadic arguments in `s_overlay_entry_args[4]` (`RESIDENT` BSS), silences all
24 SPU voices (`spu_wait_for_voice_silence()` and `call_voice_stop_all()`), stages `GT2.OVL` into
`_edata` on retail consoles, inflates the chosen slot into `0x80010000`, invalidates the R3000A's
4 KiB instruction cache via `FlushCache()`, wipes all `1,181,268` bytes of `_edata.._fbss`
(`usa/sim`) via `overlay_clear_edata_to_fbss()` (erasing the staged `GT2.OVL` copy and zeroing the
incoming overlay's BSS), and invokes `longjmp(s_overlay_dispatch_context, entry)` to resume cleanly
at `overlay_dispatch_entry()` and jump to the new overlay's entry point.

Streamed gzip inflation (`src/RESIDENT/cd/inflate_stream.c`) avoids blocking menu animations by
running `inflateGzipStream()` on a dedicated 16 KiB `InflateWorkspace` containing `InflateState`,
a 1,536-entry Huffman `pool`, and a 4,016-byte private `stack[1004]`. `inflate_stream_start()`
saves the caller context in `g_inflate_caller_jmpbuf` and invokes `PSX_START_INFLATE(&workspace->stack[1003])`
(`include/psx_intrinsics.h`), an inline-assembly trampoline that saves `$sp` in `$3` and pivots
`$sp` onto `&workspace->stack[1003]` inside the `jal inflate_stream_worker` branch delay slot.
Whenever input drains or an output slice fills, `inflate_suspend()` and `inflate_suspend_on_flush()`
call `setjmp(g_inflate_worker_jmpbuf)` and `longjmp(g_inflate_caller_jmpbuf, 1)`, yielding control
on the caller's stack until the next frame resumes the coroutine; completion exits with
`longjmp(g_inflate_caller_jmpbuf, 2)`.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `src/RESIDENT/memory/hp_init.c`, `crt_init_heap()`, `g_heap_safety_margin_bytes`, `src/BOOT/boot_overlay_loader.c`, `boot_load_gt2_overlay()`, `src/RESIDENT/boot/overlay_dispatch.c`, `overlay_dispatch_entry()`, `overlay_switch_to_entry()`, `src/RESIDENT/boot/overlay_bss_clear.c`, `overlay_clear_edata_to_fbss()`, `src/RESIDENT/cd/inflate_stream.c`, `inflate_stream_start()`, `inflate_stream_worker()`, `include/psx_intrinsics.h`.

## The 1 KiB Scratchpad pipeline across eight GTE renderers and four physics passes

The PlayStation R3000A's 1 KiB Scratchpad RAM (`0x1F800000..0x1F8003FF`) serves single-cycle
zero-wait-state data accesses without evicting the instruction cache. Gran Turismo 2 never divides
Scratchpad into fixed subsystem partitions; instead, each rendering, physics, and menu pass takes
exclusive temporary ownership of `0x1F800000` (`include/psx_scratchpad.h`).

```memory-map
v1
title "1 KiB Scratchpad render workspace and dual-use 0xE8 subdivision / ClipBuffer arena"
caption "Half-open [lo, hi) Scratchpad map (0x1F800000..0x1F800400) shared by all eight COP2/GTE assembly renderers; +0x0E8 doubles as the 6-level affine midpoint subdivision stack (576 B car / 672 B track) and the 512 B ClipPoint[14] polygon clipper."
region 0x1F800000..0x1F800054 label="Camera transform, eye, and frustum planes" note="84 B: MATRIX transform, eye[3], horizontal/vertical planes" fill=light
region 0x1F800054..0x1F800064 label="Projection and viewport bounds" note="16 B: center_x/y, focal, width (+0x5E), height (+0x60), near_z (+0x62)" fill=white
region 0x1F800064..0x1F800078 label="OT, primitive cursor, and vertex cache" note="20 B: SP_OT, SP_PRIM_OUT, SP_PRIM_LIMIT, SP_VERT_CACHE, env ptr" fill=solid
region 0x1F800078..0x1F800098 label="Scaled GTE transform (scaled_t, scaled_m)" note="32 B: loaded into GTE TRX..TRZ (+0x78) and RT11..RT33 (+0x84)" fill=light
region 0x1F800098..0x1F80009C label="Depth shifts (tshift/mshift or object/sector)" note="4 B: +0x98/+0x9A shift halfwords" fill=white
region 0x1F80009C..0x1F8000E8 label="Clip staging (SP_CLIP_* / AABB corners)" note="76 B: bucket, code, tex, 64 B clip input" fill=white
region 0x1F8000E8..0x1F800388 label="Subdivision stack (576/672 B) / ClipPoint[14]" note="672 B track (7x96 B) / 576 B car (6x96 B) / 512 B ClipBuffer" fill=solid
region 0x1F800388..0x1F800400 label="Area thresholds, mip, and pass temporaries" note="120 B: MAX_AREA, TRI/QUAD_AREA, MIP, saved ptrs, billboard yaw" fill=light
overlay at=0x1F8000E8 size=0x200 label="ClipPoint[14] + ptrs (512 B)"
overlay at=0x1F8000E8 size=0x240 label="Car subdiv stack (576 B)"
marker at=0x1F800068 label="SP_PRIM_OUT (+0x68)"
marker at=0x1F8000E8 label="SP_SUBDIV_STACK (+0xE8)"
marker at=0x1F800388 label="SP_SUBDIV_FIRST (+0x388)"
```

Eight hand-written MIPS/COP2 assembly renderers—71,480 bytes of `.text` across `RESIDENT`
(`model_render_gte.s`, `model_part_render_gte.s`, `quad_strips.s`, `vehicle_clip_render_gte.s`) and
`OVL0_RACE` (`race_render_unclipped_object_part.s`, `race_render_clipped_object_part.s`,
`race_render_unclipped_sector_part.s`, `race_render_clipped_sector_part.s`)—share the render layout
above, while five non-rendering passes overlay distinct workspaces at `0x1F800000`:

| Active pass | Struct / macro | Scratchpad footprint | Primary contents |
| --- | --- | ---: | --- |
| Car / shadow GTE renderers (4 `.s` units) | `struct Frustum` / `struct ClipBuffer` | `1,024 B` (`+0x000..+0x3FF`) | Camera/frustum, `scaled_t`/`scaled_m`, `576 B` 6-level subdivision stack (`+0x0E8..+0x327`) or `512 B` `ClipPoint[14]` |
| Track sector / object renderers (4 `.s` units) | `struct CourseRenderScratch` | `1,012 B` (`+0x000..+0x3F3`) | View/light, `672 B` 7-frame subdivision stack (`+0x0E8..+0x387`), `near_limit`/`far_limit`, mip & billboard yaw |
| Drivetrain & tire physics pass | `struct DriveScratch` (`DRIVE_SCRATCH`) | `892 B` (`+0x000..+0x37B`) | Q16 `dt`, `cars[6]` (`144 B` each: 4 `DriveSlip`, torque, speed, `inverse_mass`), `flags[6][4]` |
| Wall & car contact pass | `struct ContactScratch` (`CONTACT_SCRATCH`) | `276 B` (`+0x000..+0x113`) | Q16 `dt`, four `WallProbe` records (`WALL_PROBES`), `delta[6][4]` contact impulses |
| Five-pass suspension pass | `struct SpadSusp` (`SUSP_SCRATCH`) | `316 B` (`+0x000..+0x13B`) | Q16 `dt`, `car[6]` (`inv_scale`, `susp_len[4]`, `spring_f[4]`, `damper_f[4]`) |
| Wheel surface queries | `struct WheelSurfaceScratch` (`SURFACE_SCRATCH`) | `580 B` (`+0x000..+0x243`) | `queries[6][4]` surface type/detail/flags, `track_node`, `pos[3]`, ground height |
| GT Mode dyno & entry build | `gtmenu_init_car_entry()` | `448+ B` (`+0x000..+0x1C0+`) | Temporary `EntrySpec` at `+0x000`, temporary `dyno[]` output curve at `+0x1C0` |

### Scratchpad +0xE8 shares subdivision and clipping while split-screen tightens area thresholds 4x

Four rendering techniques packed into the Scratchpad workspace keep PlayStation affine texture
warping and ordering-table sorting visually intact at 30 Hz:

1. **Dual-use `+0x0E8` subdivision stack and `ClipPoint[14]` clipper arena:** In the car model
   renderers (`model_render_gte.s`, `model_part_render_gte.s`), offset `0x1F8000E8..0x1F800327`
   (`576` B = 6 × 96-byte frames) holds the 6-level affine midpoint subdivision stack; in track
   sector and object renderers (`race_render_*_part.s`), the stack spans `0x1F8000E8..0x1F800387`
   (`672` B = 7 × 96-byte frames: root plus 6 split levels, with `SP_SUBDIV_LAST_FRAME` at
   `232 + 6 * 96 = 808`). When a polygon straddles the view frustum, the same `+0x0E8` memory
   doubles as `ClipBuffer.points[14]` (`include/render/clip_buffer.h`, `include/render/clip_point.h`:
   14 × 36-byte `ClipPoint` nodes = `504` B plus `head`/`free` pointers = `512` B) for
   Sutherland–Hodgman clipping via `ClipAndSubmitGouraudPolygon()`.
2. **4× tighter subdivision area thresholds in 2P and rearview passes:** Inside
   `race_course_render.c`, full-screen 1-player views (`use_alternate_geometry == 0`) set
   `COURSE_MEMBER(near_limit) = 1152` and `COURSE_MEMBER(far_limit) = 2048` square screen pixels
   (matching the `1152` area threshold in `race_render_clipped_object_part.s` and
   `race_render_unclipped_object_part.s`). Whenever `use_alternate_geometry != 0`—2-player split
   screen or the 1-player rear-view mirror—both thresholds tighten by an exact factor of `4x` to
   `near_limit = 288` and `far_limit = 512`, scaling subdivision sensitivity to the smaller
   quarter-area viewports and enforcing a `0x63FFFF` sector cull distance.
3. **T-junction seam fillers:** Whenever midpoint subdivision splits a textured road or trackside
   quad along an edge shared with an unsplit neighbor, integer screen rounding can open a 1-pixel
   diagonal crack. Every textured subdivision pass (`race_render_*_part.s`) runs a dedicated seam
   loop (`.Lsubdiv_seam_loop_*`) that tests each split edge with GTE `NCLIP` and emits thin
   stitching triangles (`color - 0x08000000`) across nonzero gaps to seal T-junctions.
4. **Four-layer road OT bias (`+0/+16/+32/+48`) and negative light bias:** Track sectors encode two
   layer bits per face that bias ordering-table insertion by `+0`, `+16`, `+32`, or `+48` buckets
   so painted road markings, curbs, skid overlays, and tarmac sort deterministically without
   Z-fighting on a Z-buffer-less PlayStation GPU, while trackside lamp glow quads in
   `race_course_render.c` bias `COURSE_MEMBER(view.ordering_table) - 32` (`-8` OT slots) so light
   halos draw cleanly in front of their poles.

Basis: source
Builds: japan-arcade; usa-arcade; japan-sim; europe-arcade; europe-sim; usa-sim
Proof: `include/psx_scratchpad.h`, `include/render/clip_buffer.h`, `include/render/clip_point.h`, `src/RESIDENT/render/model_render_gte.s`, `src/RESIDENT/render/model_part_render_gte.s`, `src/RESIDENT/render/quad_strips.s`, `src/RESIDENT/render/vehicle_clip_render_gte.s`, `src/RESIDENT/render/resident_font_and_math.c`, `ClipAndSubmitGouraudPolygon()`, `src/OVL0_RACE/render/race_course_render.c`, `src/OVL0_RACE/render/race_render_unclipped_object_part.s`, `src/OVL0_RACE/render/race_render_clipped_object_part.s`, `src/OVL0_RACE/render/race_render_unclipped_sector_part.s`, `src/OVL0_RACE/render/race_render_clipped_sector_part.s`, `src/OVL4_GTMENU/gtmenu_entries.c`, `gtmenu_init_car_entry()`.
