# Turismo 2

A matching decompilation of **Gran Turismo 2** (GT2, *グランツーリスモ2*, Polyphony Digital / Sony Computer Entertainment, 1999, PlayStation / PS1) in C, C++, and MIPS assembly. One shared source tree targets all six authenticated retail discs — Japan, North America, and Europe, Arcade Mode and Gran Turismo / Simulation Mode — rebuilding all `47` distinct PlayStation executables (`BOOT`, `RESIDENT`, and the six `GT2.OVL` overlays `OVL0_RACE` through `OVL5_MOVIE`) byte for byte, with every linked Sony PsyQ 4.6 / 4.7 Runtime Library module decompiled in `src/lib/`.

![Matching progress](https://github.com/virtualonno/turismo2/blob/pages/assets/progress.png?raw=true)

![Naming progress](https://github.com/virtualonno/turismo2/blob/pages/assets/naming.png?raw=true)

## Builds

The six authenticated retail discs targeted here are the **latest bugfixed retail pressing** available for each disc and region:

| Build | Authenticated Retail Release (Redump Title) | Serial | Pressing / Revision | `GT2.OVL` Build (UTC) |
| --- | --- | --- | --- | --- |
| `japan/arcade` | Gran Turismo 2 (Japan, Asia) (Disc 1) (Arcade) | `SCPS-10116` | Initial (only) pressing | `1999-11-28` |
| `usa/arcade` | Gran Turismo 2 (USA) (Arcade Mode) (Rev 1) | `SCUS-94455` | Rev 1 (v1.1; latest US Arcade) | `1999-12-11` |
| `japan/sim` | Gran Turismo 2 (Japan) (Disc 2) (Gran Turismo) (Rev 1) | `SCPS-10117` | Rev 1 (v1.1; latest JP GT) | `1999-12-22` |
| `europe/arcade` | Gran Turismo 2 (Europe) (En,Fr,De,Es,It) (Disc 1) (Arcade Mode) | `SCES-02380` | Single 5-language PAL pressing | `1999-12-28` |
| `europe/sim` | Gran Turismo 2 (Europe) (En,Fr,De,Es,It) (Disc 2) (Gran Turismo Mode) | `SCES-12380` | Single 5-language PAL pressing | `1999-12-28` |
| `usa/sim` | Gran Turismo 2 (USA) (Simulation Mode) (Rev 2) | `SCUS-94488` | Rev 2 (v1.2; latest US Sim) | `1999-12-29` |

Each MODE2/2352 disc (`GRANTURISMO2`) carries one main PS-X executable (`BOOT` at `0x80010000..pc0` plus permanent `RESIDENT` at `pc0..end`) and one `GT2.OVL` archive packing all six runtime overlays (`OVL0_RACE` through `OVL5_MOVIE`) as `gzip -9` streams. Across six discs that forms `48` logical programs — `47` distinct binaries because Europe's Arcade and Gran Turismo discs share a byte-identical `OVL3_CARPREP.bin`. For a quick disc-identity check before reading further, North America's Simulation Mode Rev 2 main executable `SCUS_944.88` must be `628,736` bytes with SHA-256 `4dd40d01a3e83967e2d4301106890eb314d72027802bee077bbbc246f152e331`, and its `GT2.OVL` must be `289,752` bytes with SHA-256 `f8c6b8d94b5a5744e97b626cef1db247d49a1fc195a7615031f8468b6a86b074`.

| Program | Role | Routines (US Sim / US Arc / JP Sim / JP Arc / EU Sim / EU Arc) | Own Code Size |
| --- | --- | --- | ---: |
| `BOOT` | Hardware init, splashes, `GT2.VOL`/`GT2.OVL` indexing, initial state | `47 / 47 / 47 / 47 / 47 / 47` | `7.3` KiB |
| `RESIDENT` | Permanent kernel, overlay switcher, gzip/CD streaming, GTE car renderers, SPU engine, memory cards, `CRUNTIME.LIB`, PsyQ 4.6/4.7 | `843 / 842 / 843 / 842 / 843 / 843` (+ `173` lib) | `168.3`–`168.6` KiB |
| `OVL0_RACE` | 30/25 Hz vehicle physics, track collision, AI, HUD, replays, track GTE renderers | `728 / 728 / 728 / 727 / 728 / 728` | `293.1`–`294.3` KiB |
| `OVL1_TITLE` | Title screen, attract mode, options, EU 5-language picker, autoload, GT1 import | `301 / 300 / 301 / 296 / 301 / 301` | `66.8`–`67.9` KiB |
| `OVL2_ARCADE` | Arcade 1P/2P/Time Trial menus, preview movies, records, Class S/Rally unlocks | `347 / 347 / 347 / 347 / 347 / 347` | `89.2`–`89.9` KiB |
| `OVL3_CARPREP` | Arcade-to-race car hydration, HSV opponent colors, grid builder (`5` distinct binaries) | `16 / 16 / 16 / 16 / 16` | `11.2` KiB |
| `OVL4_GTMENU` | GT Mode map, dealerships, 100-car garage, 600-day used cars, tuning, 248 events, licenses | `314 / 314 / 311 / 311 / 314 / 314` | `73.4`–`74.4` KiB |
| `OVL5_MOVIE` | `"IS"`-framed 16/24-bit MDEC opening and ending movie streaming player | `55 / 55 / 55 / 55 / 55 / 55` | `5.3`–`5.4` KiB |

Complete SHA-256 digests for all six retail discs, all `47` executables and overlays, and linked Runtime Library baseline archives are recorded in [docs/build-identities.md](docs/build-identities.md) and [config/gt2/builds.tsv](config/gt2/builds.tsv); pinned kit header hashes are recorded in [config/gt2/headers.sha256](config/gt2/headers.sha256).

## State

- **Reproduction.** All `47` distinct executables (`48` logical programs across `6` discs; `15,875` own-code + `1,038` Sony PsyQ library = `16,913` routine instances, `4,294.6` KiB own code + `156.1` KiB Sony PsyQ library code) relink byte for byte (`0` differing bytes) with zero stand-ins from this tree, with zero raw load-address placeholder names (`func_<addr>` / `D_<addr>`) remaining in `src/` or `include/` ([docs/names.md](docs/names.md)).
- **Source composition.** Game logic, the 18-class view-loop hierarchy, and Polyphony's `CRUNTIME.LIB` (`17` C units) are decompiled to C and C++ (`265` non-library `.c` units and `40` `.cpp` units: `22` `BOOT`, `114` `RESIDENT`, `57` `OVL0_RACE`, `51` `OVL1_TITLE`, `32` `OVL2_ARCADE`, `2` `OVL3_CARPREP`, `23` `OVL4_GTMENU`, `4` `OVL5_MOVIE` — exact tree accounting in [docs/program-map.md](docs/program-map.md#source-tree-overview)). Eighteen handwritten MIPS assembly units — the `8` COP2/GTE Scratchpad renderers (`71,480` B), `3` SPU lock-byte voice-driver units (`sound_voice_alloc.s`, `sound_voice_control.s`, `sound_voice_mute.s`), and `7` startup/ABI/hardware primitive units (`crt0.s`, `setjmp.s`, `dma_wait.s`, `gpu_vram_move.s`, `card_events.s`, `cd_get_sector.s`, `matrix_gte.s`), plus the 0-byte `overlay_exports.s` linker bridge — remain in assembly ([docs/assembly.md](docs/assembly.md)). Across all `16,913` routines, zero `register` variable pins remain; compiler-required C constructs are audited in [docs/kept-constructs.md](docs/kept-constructs.md), while file-scope singleton entry thunks, section alignment globals, and Scratchpad memory-barrier guards remain under ongoing source-purification review ([docs/assembly.md](docs/assembly.md)).
- **Source fidelity.** Written directly in period 1999 GNU C/C++ 2.8.1 (with `-frtti -fno-exceptions` for C++ units, plus PsyQ 4.6 GCC 2.95.2 for `CRUNTIME.LIB`) against Sony PsyQ 4.6/4.7 headers; shared headers, struct layouts, and cross-unit declarations under `include/` and `src/` are maintained under active header-unification and build-variation standards so all `47` executables build from one source tree ([docs/building.md](docs/building.md)).
- **Vendor / runtime libraries.** Every linked Sony PsyQ 4.6 and 4.7 Runtime Library module (`23` `.c` + `40` `.s` = `63` code units: `55` PsyQ 4.6 + `8` PsyQ 4.7 across `LIBAPI`, `LIBC`/`LIBC2`, `LIBCARD`, `LIBCD`, `LIBETC`, `LIBGTE`, `LIBPAD`, and `LIBPRESS`) is decompiled in `src/lib/` and linked from source ([docs/building.md](docs/building.md#sony-runtime-library-mix)).
- **Non-source inputs.** Twelve embedded binary assets declared in [config/gt2/assets.tsv](config/gt2/assets.tsv) (`6` compressed title-screen text tables `OVL1_TITLE` `.txd.gz` and `6` compressed splash `BOOT` `.tim.gz` textures) are extracted from the reader's own authenticated retail executables; none are committed ([docs/building.md](docs/building.md#extracted-binary-content)).
- **What matching means here.** A routine or executable matches when the pinned period tools turn this source into the retail bytes. That is a claim about output bytes, not original source text: where the compiler does not uniquely decide a construct, the source is a reconstruction, and descriptive names are chosen here ([docs/names.md](docs/names.md), [docs/kept-constructs.md](docs/kept-constructs.md)).
- **Scope.** Only the `47` executables (`6` main PS-X EXEs + `41` distinct `GT2.OVL` overlay binaries) are rebuilt; external disc assets inside `GT2.VOL` and FMV tracks remain on the retail media and are documented in [docs/formats.md](docs/formats.md).

## Architectural Highlights

Gran Turismo 2 fits a multi-mode racing simulator, an 18-class C++ UI framework, 600+ cars, and a 30/25 Hz fixed-point physics engine into 2 MiB of PlayStation RAM by pairing a permanent `RESIDENT` kernel with six `gzip -9` overlays inflated on demand:

- **One permanent kernel, six overlays via `setjmp`/`longjmp`:** Replacing GT1's BIOS `Exec` chain-loading, `RESIDENT` stays fixed at `pc0..end` while `overlay_switch_to_entry()` inflates any of the six `GT2.OVL` streams straight into `0x80010000`, flushes the instruction cache, clears overlay BSS, and `longjmp`s back to the root dispatcher (`src/RESIDENT/overlay_dispatch.c`, [docs/systems/boot-and-overlays.md](docs/systems/boot-and-overlays.md)).
- **Stackful `$sp`-pivot gzip coroutines and `"IS"` MDEC streaming:** `inflate_stream_step()` runs DEFLATE incrementally on a private `4,016`-byte (~4 KiB) stack (`unsigned int stack[1004]` in `src/RESIDENT/inflate_stream.c`) so 3D spinning car previews stream without dropping frames, while `OVL5_MOVIE` pipelines `"IS"`-framed MDEC decoding across double- or triple-buffered VRAM strips ([docs/systems/streaming-and-compression.md](docs/systems/streaming-and-compression.md), [docs/systems/movie-playback.md](docs/systems/movie-playback.md)).
- **GNU C++ 2.8.1 view loops, computed-`goto` FSM, and 8 GTE Scratchpad renderers:** `psxViewLoopDoubleBuffer` anchors `18` C++ classes, `RaceMenuLoop` uses GNU C's `&&label` / `goto *ptr` extension to drive the entire race-to-replay lifecycle, and eight handwritten MIPS/COP2 assembly renderers execute 6-level affine subdivision and Sutherland-Hodgman clipping directly out of 1 KiB Scratchpad RAM ([docs/systems/view-loops-and-rendering.md](docs/systems/view-loops-and-rendering.md)).
- **Lock-byte 24-voice SPU driver and `SEQG`/`ENGN` audio:** `RESIDENT` drives PlayStation SPU DMA4 directly without `LIBSPU` voice calls, pairing three assembly voice-driver units with a 16-track `SEQG` sequencer and dual-voice `ENGN` RPM/load engine synthesizer ([docs/systems/sound-and-sequencer.md](docs/systems/sound-and-sequencer.md)).
- **30/25 Hz fixed-point physics, GTE collision, and verified preservation findings:** `OVL0_RACE` repurposes GTE `NCLIP` and `MVMVA` for road-surface and swept-wall collision, simulates twin-stage turbo lag, Prius hybrid power-split, CVT, AYC, and `dt` rubber-banding, and preserves source-proven mysteries ranging from the hidden `"GET KIDS PRIZE!"` arcade reward and the `98.20%` denominator bug to the surviving GT1 roll-damper bug and 810 kg physics weight floor ([docs/systems/vehicle-dynamics.md](docs/systems/vehicle-dynamics.md), [docs/systems/track-collision-and-ai.md](docs/systems/track-collision-and-ai.md), [docs/findings.md](docs/findings.md)).

## The build

No original program files, vendor SDK archives, or third-party compilers are in this repository. The reconstruction combines **GNU C / C++ 2.8.1 (`cc1psx` / `cc1plus` with `-frtti -fno-exceptions`)** for game C/C++ units, **PsyQ 4.6 GCC 2.95.2 (`CC1PSX.EXE 2.95.2 19991024`)** for `RESIDENT/CRUNTIME.LIB` (`src/RESIDENT/CRUNTIME.LST`), **GNU `as` 2.9.1** for MIPS assembly, **PsyQ 4.6 / 4.7 SDK toolchains** for `src/lib/`, and **MIPS ECOFF GNU `ld` 2.9.1**. Build inputs, per-unit compiler recipes, link command files, and expected digests live under `config/gt2/` and are explained in [docs/building.md](docs/building.md) and [docs/build-identities.md](docs/build-identities.md).

### Verifying with `build.sh`

With the pinned period tools, optional `WIN32_RUNNER` on non-Windows hosts, and your own authenticated retail executables and `GT2.OVL` containers:

```sh
sh build.sh --help
```

`sh build.sh --help` lists every kit variable, runner, and program selector (`[PROGRAM...]`). A complete run ends with `Verified 47 executable(s) cleanly.` (or `Verified <N> executable(s) cleanly.` when verifying a subset); any input or output whose SHA-256 differs stops the script with an error.

`.github/workflows/verify.yml` runs on pushes to `main`/`master` and manual dispatch (skipping on forks) to stage and upload the committed `objdiff` match reports under `config/gt2/reports/` exported from verified local builds; it does not compile or relink in CI. The kits and retail executables are not in this repository; a fork without them builds nothing.

## Layout

| Path | Holds |
| --- | --- |
| `src/BOOT/` | Bootloader, ISO-9660 reader, splash logo sequence, initial state defaults (`20` `.c`, `2` `.cpp`). |
| `src/RESIDENT/` | Permanent kernel, `CRUNTIME.LIB` (`17` `.c` + `CRUNTIME.LST`), GTE car renderers, 24-voice SPU engine, view loops, memory card driver (`104` `.c`, `10` `.cpp`, `15` `.s`). |
| `src/OVL0_RACE/` | Race loops, vehicle physics, track geometry, AI, HUD, replays, track/object GTE renderers (`47` `.c`, `10` `.cpp`, `3` `.h`, `4` `.s`). |
| `src/OVL1_TITLE/` | Title screen, attract mode, options, EU language selector, memory card autoload, race setup builders (`38` `.c`, `13` `.cpp`, `2` `.h`). |
| `src/OVL2_ARCADE/` | Arcade Mode menus, 1P/2P dispatch, preview movies, records, Goodies (`30` `.c`, `2` `.cpp`, `1` `.h`). |
| `src/OVL3_CARPREP/` | Arcade-to-race car hydration and HSV opponent grid builder (`2` `.c`). |
| `src/OVL4_GTMENU/` | GT Mode map, dealerships, 100-car garage, tuning, licenses, Event Synthesizer (`21` `.c`, `2` `.cpp`, `3` `.h`). |
| `src/OVL5_MOVIE/` | `"IS"`-framed MDEC opening and ending movie player (`3` `.c`, `1` `.cpp`). |
| `src/lib/` | Decompiled Sony PsyQ 4.6 and 4.7 Runtime Library modules (`23` `.c`, `40` `.s`, `8` `.lst`, `2` `.h`). |
| `include/` | Shared program headers, orthogonal build-capability macros (`gt2_config.h`, `gt2_units.h`, `gt2_timing.h`), and hardware headers (`251` `.h`, `1` `.inc`). |
| `config/gt2/` | Linker command files (`*.LNK`), build/tool/library/asset tables, header hashes, and committed match reports under `reports/`. |
| `build.sh` | Standalone POSIX verification driver generated from `config/gt2/` tables. |
| `docs/` | The reader documents and ten subsystem guides indexed below. |
| `assets/` | Reduced regional box-art thumbnails; live progress and naming images live on the `pages` branch. |

Where the six retail builds differ, `include/gt2_config.h` translates the build-line region, video, and disc defines once into orthogonal `0`/`1` capability macros — locale (`GT2_LOCALE_JP`, `GT2_LOCALE_US`, `GT2_LOCALE_EU`, `GT2_LOCALE_WEST`), video (`GT2_VIDEO_NTSC`, `GT2_VIDEO_PAL`), disc role (`GT2_DISC_ARCADE`, `GT2_DISC_GT_MODE`), and per-feature revision predicates (such as `GT2_PAD_TRACKS_CONNECTION`, `GT2_SPU_DMA_FLUSH_BLOCK`, `GT2_BOUNDED_RANKING_SLOTS`, `GT2_MUTE_GHOST_CAR`, and `GT2_HAS_RACE_TIME_SCALE`) — alongside display-unit and timing manifest headers (`include/gt2_units.h`, `include/gt2_timing.h`, `include/gt2_volume_ids.h`, `include/gt2_hud_layout.h`, `include/gt2_race_config.h`) so game units under `src/` test capability predicates directly ([docs/history.md](docs/history.md)).

## Documents

- [docs/building.md](docs/building.md): toolchain, GCC 2.8.1 vs. 2.95.2 recipes, Sony PsyQ 4.6/4.7 library mix, non-source inputs, and verification.
- [docs/build-identities.md](docs/build-identities.md): complete SHA-256 registry for all six retail discs, all `47` executables and overlays, and SDK library baselines.
- [docs/program-map.md](docs/program-map.md): `RESIDENT` + `GT2.OVL` memory map, C++ class hierarchy, source tree accounting, and subsystem index.
- [docs/formats.md](docs/formats.md): `GT2.VOL`, `GT2.OVL`, `gtzip`, `GT2F` fonts, `CDO`/`CAR`/`CRS`, `SEQG`/`ENGN`, `"IS"` movies, and `*GAME`/`*REPLAY` containers.
- [docs/names.md](docs/names.md): proven original names (C++ RTTI, debug strings, SDK symbols, GT1 carryover) and descriptive naming conventions.
- [docs/history.md](docs/history.md): chronological build history and verified gameplay, timing, economy, and bugfix differences across all six discs.
- [docs/kept-constructs.md](docs/kept-constructs.md): C/C++ constructs retained because the period compilers' bytes require them.
- [docs/assembly.md](docs/assembly.md): complete inventory and provenance of every assembly unit and hardware-operation header.
- [docs/findings.md](docs/findings.md): measured binary, toolchain, rendering, audio, physics, career, and hidden-feature findings.
- [docs/systems/](docs/systems/): ten subsystem guides covering every major engine and game system, indexed in [docs/program-map.md](docs/program-map.md#subsystem-guides-docssystems).

## Licence

Original software: **Gran Turismo 2** © 1999 Sony Computer Entertainment, developed by Polyphony Digital. No retail disc images, executables, overlays, Sony SDK archives, or compiler binaries are in this repository; the covers in `assets/` are reduced box-art thumbnails.

The material authored here — reconstructed source text, names, comments, documentation, and build configuration — is licensed under both the Viral Public License ([LICENSE-VPL](LICENSE-VPL)) and the Source Seppuku License ([LICENSE-SSL](LICENSE-SSL)). That grant covers only what is authored here; the original software and Sony's PlayStation SDK remain their respective owners'.
