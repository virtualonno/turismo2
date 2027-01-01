# Turismo 2

A matching decompilation and disassembly of **Gran Turismo 2** (*グランツーリスモ2*,
Polyphony Digital / Sony Computer Entertainment, 1999) for the PlayStation (PS1 / PSX).
One C, C++, and MIPS assembly source tree reproduces all 47 distinct executable images across
six retail discs — Japan, North America, and Europe Arcade Mode and Simulation / Gran Turismo Mode —
covering `BOOT`, the permanent `RESIDENT` kernel, all six `GT2.OVL` runtime overlays
(`OVL0_RACE` through `OVL5_MOVIE`), and all 63 linked Sony PlayStation Programmer Tool Runtime
Library 4.6 and 4.7 modules.

Read the [technical monograph](https://virtualonno.github.io/turismo2/) or browse the
[program map](docs/program-map.md) for the memory map, overlay lifecycle, and full subsystem index.

![Matching progress](https://github.com/virtualonno/turismo2/blob/pages/assets/progress.png?raw=true)

![Naming progress](https://github.com/virtualonno/turismo2/blob/pages/assets/naming.png?raw=true)

## Builds

The six targeted discs are the latest bugfixed retail pressings for each region and disc role,
spanning one month of mastering from November 28 to December 29, 1999 (`GRANTURISMO2` ISO-9660
volume ID). Each main PS-X executable packs the one-shot `BOOT` image at `0x80010000..pc0` ahead
of the permanent `RESIDENT` kernel at `pc0.._edata`, while `GT2.OVL` carries all six runtime
overlays as `gzip -9` streams. Europe shares a byte-identical `OVL3_CARPREP` image across Disc 1
and Disc 2, reducing 48 logical disc programs to 47 distinct binaries.

| Build | Serial and revision | Main EXE (`BOOT` + `RESIDENT`) | Overlay slot (`0x80010000..pc0`) | `RESIDENT` (`pc0..end`) | Overlays |
| --- | --- | ---: | --- | --- | ---: |
| `japan/arcade` | `SCPS-10116`, initial pressing | 630,784 B | `0x80010000..0x8005d210` | `0x8005d210..0x800a9800` | 6 |
| `japan/sim` | `SCPS-10117`, Rev 1 (v1.1) | 628,736 B | `0x80010000..0x8005d4d0` | `0x8005d4d0..0x800a9000` | 6 |
| `usa/arcade` | `SCUS-94455`, Rev 1 (v1.1) | 628,736 B | `0x80010000..0x8005d5c0` | `0x8005d5c0..0x800a9000` | 6 |
| `usa/sim` | `SCUS-94488`, Rev 2 (v1.2) | 628,736 B | `0x80010000..0x8005d600` | `0x8005d600..0x800a9000` | 6 |
| `europe/arcade` | `SCES-02380`, 5-language PAL | 628,736 B | `0x80010000..0x8005d640` | `0x8005d640..0x800a9000` | 6 |
| `europe/sim` | `SCES-12380`, 5-language PAL | 628,736 B | `0x80010000..0x8005d640` | `0x8005d640..0x800a9000` | 6 |

| Program | Role | Routines (per disc) | Own code size | Distinct binaries |
| --- | --- | ---: | ---: | ---: |
| `BOOT` | Hardware init, splash logos, ISO-9660 and `GT2.VOL`/`GT2.OVL` indexing | 47 | 7.3 KiB | 6 |
| `RESIDENT` | Permanent kernel, overlay loader, GTE car renderers, 24-voice SPU, cards, runtime | 842–843 (+ 173 lib) | 168.3–168.6 KiB | 6 |
| `OVL0_RACE` | 30/25 Hz vehicle physics, GTE track/object renderers, collision, AI, HUD, replays | 727–728 | 293.1–294.3 KiB | 6 |
| `OVL1_TITLE` | Title shell, 15 s attract demos, options, EU 5-language picker, autoload, GT1 import | 296–301 | 66.8–67.9 KiB | 6 |
| `OVL2_ARCADE` | Arcade 1P/2P Battle/Time Trial menus, preview FMV, records, Class S/Rally unlocks | 347 | 89.2–89.9 KiB | 6 |
| `OVL3_CARPREP` | Arcade-to-race 800 KiB car-parts hydration, HSV paint re-roll, and grid builder | 16 | 11.2 KiB | 5 |
| `OVL4_GTMENU` | GT Mode world map, 100-car garage, 600-day used cars, tuning, 248 events, licenses | 311–314 | 73.4–74.4 KiB | 6 |
| `OVL5_MOVIE` | `"IS"`-framed 24-bit MDEC opening and ending movie player | 55 | 5.3–5.4 KiB | 6 |

Complete executable, overlay, disc, and toolchain SHA-256 digests live in
[docs/build-identities.md](docs/build-identities.md) and [config/gt2/builds.tsv](config/gt2/builds.tsv).

## Resident kernel and dynamic overlay architecture

Gran Turismo 2 replaces Gran Turismo 1's five self-replacing BIOS `Exec` binaries with one
permanent `RESIDENT` kernel anchored at `pc0` above a shared `0x80010000` overlay slot sized to
a 16-byte-aligned `OVL0_RACE` image (~309.5 KiB on `usa/sim`). At startup, `BOOT` brings up hardware,
renders the regional splash logos, scans ISO-9660 directly without Sony `CdSearchFile`, indexes
`GT2.VOL` and `GT2.OVL`, and hands control to `overlay_dispatch_entry()`, which captures a root
`setjmp` context. Every mode transition calls `overlay_switch_to_entry()` to silence the 24 SPU
voices, inflate the target `gzip -9` overlay into `0x80010000` (staging `GT2.OVL` temporarily in
`_edata.._fbss` on retail 2 MiB consoles or reading from upper RAM on 8 MiB devkits), flush the
4 KiB instruction cache, clear `_edata.._fbss` (~1.18 MiB), and `longjmp` back to the root frame.

## Verification and source composition

Matching individual compiled routines proves byte identity under the pinned 1999 toolchain, not
recovery of Polyphony Digital's original source text or full gameplay equivalence beyond the
verified runtime scenarios.

- **Whole-image reproduction (`47/47` distinct executables across all 6 retail discs).** All 6 main
  PS-X executables (`BOOT` + `RESIDENT`) and all 35 distinct `GT2.OVL` overlay binaries (36 disc
  slots) relink byte-exact from source with their recorded retail SHA-256 digests. All 63 linked
  Sony PlayStation Programmer Tool Runtime Library 4.6 and 4.7 modules (173 routines, 26,640 B)
  are reconstructed under `src/lib/` and linked from source.
- **Relocation shiftability (`47/47`).** All 47 executables and overlays link cleanly under uniform
  origin shifts (`+0x100` and `+0x1000` byte deltas across GNU `ld` `LNK` origins, raw overlay load
  addresses, BSS/SBSS ranges, and main-RAM base symbols), proving main-RAM references resolve via
  linker relocations rather than pinned `0x80xxxxxx` literals (while moving adjacent objects
  together preserves relative adjacency) and keeping PlayStation hardware registers, Scratchpad
  (`0x1F800000`), MMIO (`0x1F801000`), and BIOS addresses at their fixed absolute addresses; see
  [runtime verification](docs/runtime-verification.md) and
  [compiler archaeology](docs/findings/compiler-archaeology-and-abi.md).
- **Lockstep runtime parity (`9` scenarios, `12,070` frames).** Rebuilt executables and `GT2.OVL`
  images run in deterministic lockstep against retail across all 6 disc boot-to-title traces
  (`720` frames each on USA, Japan, and Europe Arcade and Simulation discs), a `1,600`-frame
  Gran Turismo Mode progression trace (`gtmenu_us_sim`), a `2,400`-frame Arcade Mode 3D race
  trace (`race_us_arcade`, verifying `GT2.VOL`, `GT2.OVL`, `STREAM.DAT`, `MUSIC.DAT`,
  `>= 200,000` GP0 polygons, and live overlay slot transitions), and a `3,750`-frame reactive 3D
  Arcade driving script (`gt2_arcade_race_3d`, asserting overlay load, green-flag launch, nonzero
  steering responses under right/left analog ramps, braking, and active racing lower bounds on
  speed, RPM, gear, lap, GP0 primitives, and non-black output); see
  [docs/runtime-verification.md](docs/runtime-verification.md).
- **Media scope.** All 47 retail executable images rebuild from source; external disc archives
  (`GT2.VOL`, `MUSIC.DAT`, `STREAM.DAT`), 12 extracted retail splash/text payloads, courses, car
  models, and FMV streams remain on the original retail discs.

| Source measure | Count / scope |
| --- | --- |
| Compiled C/C++ source units | `331` (`308` game C/C++ units across 8 programs + `23` Sony Runtime Library C units) |
| Retained game `.s` units | `18` across four provenance classes in [docs/assembly.md](docs/assembly.md) |
| Linker export bridge | `1` zero-instruction unit, `src/RESIDENT/overlay_exports.s` (81 `xref` exports) |
| Standard-library/runtime `.s` units | `40` Sony Runtime Library modules under `src/lib/` |
| Data-only assembly units / synthetic `src/data/` splits | `0` / `0` |
| Total source units | `390` |
| Hardware intrinsic headers | `include/gte_inline.h` (COP2/GTE), `include/psx_intrinsics.h` (MIPS/OT/stack), `include/psx_thunks.h` (47 fallthrough entries), `include/psx_hw.h` (pure MMIO) |

## The build

No retail disc images, original executables, Sony SDK archives, or compiler binaries are committed.
The retail discs witness a Unix MIPS build pipeline (`GT2.OVL` RFC 1952 `gzip -9` streams stamped
`OS = 3` Unix—reproducing all 36/36 overlays and 6/6 `GT2.OVL` containers bit-for-bit under 1993
Unix GNU `gzip 1.2.4`—GNU `as` and 4-byte-aligned GNU `ld` `2.9.1` ECOFF + `eco2exe` rather than SN
Systems `PSYLINK`, and Sony PlayStation Programmer Tool Runtime Library 4.6/4.7 archives built
with Sony's Unix MIPS `gcc 2.7.2` / `2.8.1` / `egcs`/`2.95.x` toolchain). To reproduce all 47
executables byte-for-byte via upstream GCC backend codegen equivalence, this repository pins SN
Systems' Win32 PsyQ 4.4 GNU C/C++ `2.8.1 SN32 BUILD 4.0.0010` (`CC1PSX.EXE` / `CC1PLPSX.EXE`,
`-O2 -G0` with `-frtti -fno-exceptions -fvtable-thunks` for C++), Win32 PsyQ 4.6 GNU C
`2.95.2 19991024 BUILD 4.0.0030` for the 17 `CRUNTIME.LIB` units, source-buildable GNU `as` and
4-byte-aligned GNU `ld` `2.9.1`, `ASMPSX`, and Sony Runtime Library 4.6/4.7 recipes. Exact recipes
and inputs live in [docs/building.md](docs/building.md).

```sh
sh build.sh --help
```

A complete verification run compiles the zero-dependency ISO C99 helper (`config/gt2/build_tool.c`),
discovers host-built GNU `as` and GNU `ld` `2.9.1` portably (buildable from upstream
`binutils-2.9.1` via `config/gt2/tools/build-gnu-ld-ecoff.sh` and `config/gt2/tools/patches/`),
verifies all 47 executables (`Verified 47 executable(s) cleanly.`), and packs and SHA-256-verifies
all 6 retail `GT2.OVL` containers via pure C99 GNU `gzip 1.2.4` deflate against
`config/gt2/containers.tsv` (`Verified 6 packed container(s) cleanly.`). In GitHub Actions,
`.github/workflows/verify.yml` stages and uploads exported
`objdiff` match reports from verified local builds without compiling proprietary inputs in CI.

## Layout

| Path | Holds |
| --- | --- |
| `src/` | `BOOT`, `RESIDENT` (12 domain subdirs), `OVL0_RACE` (9), `OVL1_TITLE` (5), `OVL2_ARCADE` (4), `OVL3_CARPREP`..`OVL5_MOVIE`, and reconstructed Sony Runtime Library modules (`src/lib/`, 9 subdirs) |
| `include/` | 330 files (`329` `.h` headers + `kernel.inc` across `17` domain subdirectories and `27` root files): shared structs, capability manifests (`gt2_config.h`, `gt2_units.h`, `gt2_timing.h`), GTE/MIPS headers |
| `config/gt2/` | Build matrix (`builds.tsv`), container table (`containers.tsv`), `.LNK` scripts, symbol tables, tool/library manifests, ISO C99 `build_tool.c`, `tools/build-gnu-ld-ecoff.sh` + patches, and match reports |
| `build.sh` | Standalone POSIX rebuild and SHA-256 verification driver |
| `docs/` | Technical monograph, 20 subsystem chapters, 10 investigation dossiers, and forensic appendices |
| `assets/` | Redrawn PC-98 style regional cover artwork |

## Documents

### Architecture, history, and verification

| Document | Subject |
| --- | --- |
| [Program map](docs/program-map.md) | Six-build 2 MiB RAM map, `RESIDENT`/`GT2.OVL` inflation flow, 18-class C++ tree, and subsystem index |
| [Preservation findings](docs/findings.md) | Master findings catalog and index of all ten deep investigation dossiers |
| [Build history and regional differences](docs/history.md) | Nov–Dec 1999 mastering lineage, capability macros, NTSC/PAL timing tables, and regional deltas |
| [Binary formats and disc containers](docs/formats.md) | `GT2.OVL`, `GT2.VOL`, 30-bit car codes, `gzip`/`gtzip`, `"IS"` MDEC, `INST`/`SEQG`/`ENGN`, and saves |
| [Runtime verification and shiftability](docs/runtime-verification.md) | 9-scenario / 12,070-frame lockstep runtime suite and 47/47 PS1 relocation shift-checking |

### Investigation dossiers (`docs/findings/`)

| Dossier | Kind | Focus |
| --- | --- | --- |
| [Compiler archaeology and ABI contracts](docs/findings/compiler-archaeology-and-abi.md) | `toolchain` | GCC 2.8.1 vs 2.95.2 `CRUNTIME.LIB`, GNU `as` 2.9.1 `divu`, C++ vtable ABI, PS1 shiftability, GTE idioms, and `heap_free()`/`memset()` quirks |
| [Regional and disc revision deltas](docs/findings/regional-and-disc-revisions.md) | `regional-delta` | Six-disc Nov–Dec 1999 fixes, turbo Q12 reciprocal, Garage overflow & repair, 98.20%/100.91% completion math, and PAL 50 Hz adaptations |
| [Vehicle physics and simulation anomalies](docs/findings/physics-and-simulation-anomalies.md) | `mechanics` | Repeated FL cornering-drag reads, braking `time_step_q16` accel bug, GT1 roll-damper mismatch, feedback slip-sign bug, 810 kg floor, massless impacts, and AYC drag |
| [Hidden mechanics and cut content](docs/findings/hidden-mechanics-and-cut-content.md) | `unused-content` | `"GET KIDS PRIZE!"` grade 1, 5-Normal Reverse unlocks, cut `A3S`–`A3C` tier, dormant 60 fps path, `RaceDevelopment`, and prize RNG |
| [Completion accounting, prize draws, and career economy](docs/findings/completion-accounting-and-prize-draws.md) | `mechanics` | 248-event completion inventory, career stat-block quit & credit-carry defects, Fermat-prime (`65537`) VSync RNG mirroring, prize-car forfeiture, and 600-day used-car cycle |
| [Garage encoding, hybrid car hydration, and integer dyno pipelines](docs/findings/garage-encoding-and-hybrid-mechanics.md) | `mechanics` | 164 B `GarageEntry` / 132 B `CarRecord` layouts, unchecked hybrid indexing & 32-bit spec VM, `bonus == 255` sentinel, `override 25 -> 26` cliff, and integer dyno trace |
| [AI braking inversion, timestep catch-up, tire wear, and endurance pit stops](docs/findings/ai-catchup-tire-wear-and-endurance-pits.md) | `mechanics` | Worn-tire AI braking inversion (`-43.75%`), `dt` catch-up & pit-lane asymmetry, `G = 175` wear kink, Preset 1/2 wear & RGB telemetry, and endurance pit FSM |
| [Two-disc overlay architecture, 0-byte retail heap, and Scratchpad pipeline](docs/findings/two-disc-overlay-and-scratchpad-pipeline.md) | `hardware-trap` | 0-byte European `OVL0_RACE` clearance, 4 disc-routing constants & Memory Card bridges, 0-byte retail heap trick, `$sp`-pivot gzip coroutine, and 1 KiB Scratchpad pipeline |
| [Event Synthesizer, license grading, and Machine Tests](docs/findings/event-synthesizer-license-grading-and-machine-tests.md) | `mechanics` | Quadratic power-to-weight matchmaking & `racing_flag = 0` filter, `"new_paramaS"` 1/39 Apricot Hill fallback, `G400`/`G1000`/`GMAX` modes, 5-tier Kid/mercy-pass FSM, 2-byte target-time decoding, and PAL 50% wider stop-speed limit |
| [Fixed-point tire slip, aerodynamics, drivetrain topologies, and ABS/TCS](docs/findings/fixed-point-tire-slip-aero-and-drivetrain-model.md) | `mechanics` | Closed-form Q12/Q16 longitudinal & lateral tire slip, JP `568` vs US/EU `70` (`8.11×`) slip deadband & turbo deltas, 7 drivetrain topologies, 75% slipstream drag/downforce cut, and proportional ABS + TCS |

### Subsystem chapters (`docs/systems/`)

All 20 subsystem chapters are indexed by layer in the [program map](docs/program-map.md#subsystem-guides-docssystems):

- **Platform, memory, storage, and I/O:** [boot and overlays](docs/systems/boot-and-overlays.md),
  [streaming and compression](docs/systems/streaming-and-compression.md),
  [memory and runtime allocators](docs/systems/memory-and-runtime-allocators.md),
  [controllers and force feedback](docs/systems/controllers-and-force-feedback.md),
  [saves and memory card](docs/systems/saves-and-memory-card.md),
  [edition and localization](docs/systems/edition-and-localization.md).
- **Rendering, cameras, and HUD:** [view loops and GTE renderers](docs/systems/view-loops-and-rendering.md),
  [track, sky, and car rendering](docs/systems/track-sky-and-car-rendering.md),
  [HUD and telemetry](docs/systems/hud-and-telemetry.md),
  [replays, ghosts, and cameras](docs/systems/replays-ghosts-and-cameras.md).
- **Simulation, physics, AI, and rules:** [vehicle dynamics](docs/systems/vehicle-dynamics.md),
  [engine, drivetrain, and suspension](docs/systems/engine-drivetrain-and-suspension.md),
  [track collision and AI](docs/systems/track-collision-and-ai.md),
  [AI lines and pit strategy](docs/systems/ai-lines-and-pit-strategy.md),
  [race rules and session lifecycle](docs/systems/race-rules-and-session-lifecycle.md).
- **Audio and streaming media:** [sound driver and sequencer](docs/systems/sound-and-sequencer.md),
  [engine synth and race audio](docs/systems/engine-synth-and-race-audio.md),
  [movie playback](docs/systems/movie-playback.md).
- **Menus, progression, and Arcade:** [career and menus](docs/systems/career-and-menus.md),
  [Arcade and car preparation](docs/systems/arcade-and-carprep.md).

### Verification and forensic appendices

| Document | Subject |
| --- | --- |
| [Building and toolchain](docs/building.md) | Period compilers, 4-byte-aligned GNU `ld` 2.9.1, classless C++ witnesses, and `build.sh` |
| [Build identities](docs/build-identities.md) | SHA-256 digests and sizes for all 6 discs, 47 executables, `GT2.OVL` tables, and Sony Runtime Libraries |
| [Assembly provenance](docs/assembly.md) | Evidence classification for all 18 retained game `.s` units, `overlay_exports.s`, and 40 SDK `.s` units |
| [Kept compiler constructs](docs/kept-constructs.md) | Audited catalog of source constructs required by GCC 2.8.1 code generation |
| [Naming conventions and provenance](docs/names.md) | Evidence hierarchy separating RTTI, Sony SDK, GCC runtime, embedded strings, and descriptive names |

## Licence

Original software: **Gran Turismo 2** © 1999 Sony Computer Entertainment, developed by Polyphony
Digital. No original files, disc images, executables, overlays, Sony SDK archives, or compiler
binaries are in this repository. The cover images in `assets/` are redrawn PC-98 style pixel art,
not scans or downsampled photographs of retail box art.

The material authored here, including reconstructed source text, names, comments, documentation,
and build configuration, is licensed under the Viral Public License ([LICENSE-VPL](LICENSE-VPL))
and the Source Seppuku License ([LICENSE-SSL](LICENSE-SSL)). Those licences cover authored material
only; the original software and Sony SDK remain the property of their respective owners.
