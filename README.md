# Turismo 2

A matching decompilation and disassembly of **Gran Turismo 2** (*グランツーリスモ2*, Polyphony Digital / Sony Computer Entertainment, 1999, PlayStation / PS1) in C, C++, and MIPS assembly. One source tree covers six regional and mode-specific retail discs, 47 distinct executable images, and the linked Sony PsyQ runtime modules.

Read the [technical monograph](https://virtualonno.github.io/turismo2/) or browse the [documentation](docs/program-map.md).

![Matching progress](https://github.com/virtualonno/turismo2/blob/pages/assets/progress.png?raw=true)

![Naming progress](https://github.com/virtualonno/turismo2/blob/pages/assets/naming.png?raw=true)

## Source composition and verification

| Measure | Result |
| --- | --- |
| Compiled C/C++ source units | `328` |
| Retained game `.s` units | `18`; four provenance classes and their binary witnesses are in [Assembly](docs/assembly.md) |
| Standard-library/runtime `.s` units | `40`; listed separately in [Assembly](docs/assembly.md) |
| Linker export assembly | `1` zero-instruction unit, `src/RESIDENT/overlay_exports.s` |
| Data-only assembly units | `0`; synthetic `src/data/` splits: `0` |
| Total source units | `387` |
| Hardware intrinsic headers | `include/gte_inline.h`, `include/psx_intrinsics.h`, `include/psx_hw.h`; raw inline assembly is confined to these headers and two narrow source-level link declarations |

All 47 distinct executable images relink byte exactly from source. The rebuilt USA Simulation executable and `GT2.OVL` match retail for `720/720` frames of the declared boot and title trace. Section-origin relocation shifting has not been separately certified by the current PS1 target line, so no such result is claimed here.

## Builds

The six targeted discs are the Japanese, North American, and European Arcade Mode and Gran Turismo / Simulation Mode releases. Each main executable contains `BOOT` followed by permanent `RESIDENT`; `GT2.OVL` stores the six runtime overlays as gzip streams. Europe shares one byte-identical `OVL3_CARPREP` image between its two discs, producing 47 distinct binaries from 48 logical disc programs.

| Build | Serial and revision | Main executable | `BOOT` / `RESIDENT` | Overlay programs |
| --- | --- | ---: | --- | --- |
| `japan/arcade` | `SCPS-10116`, initial pressing | 630,784 B | `0x80010000..0x8005d210` / `0x8005d210..0x800a9800` | 6 |
| `japan/sim` | `SCPS-10117`, Rev 1 | 628,736 B | `0x80010000..0x8005d4d0` / `0x8005d4d0..0x800a9000` | 6 |
| `usa/arcade` | `SCUS-94455`, Rev 1 | 628,736 B | `0x80010000..0x8005d5c0` / `0x8005d5c0..0x800a9000` | 6 |
| `usa/sim` | `SCUS-94488`, Rev 2 | 628,736 B | `0x80010000..0x8005d600` / `0x8005d600..0x800a9000` | 6 |
| `europe/arcade` | `SCES-02380`, five-language PAL pressing | 628,736 B | `0x80010000..0x8005d640` / `0x8005d640..0x800a9000` | 6 |
| `europe/sim` | `SCES-12380`, five-language PAL pressing | 628,736 B | `0x80010000..0x8005d640` / `0x8005d640..0x800a9000` | 6 |

The complete executable, overlay, disc, and library digests are in [docs/build-identities.md](docs/build-identities.md) and [config/gt2/builds.tsv](config/gt2/builds.tsv).

| Program | Role | Routines | Size |
| --- | --- | ---: | ---: |
| `BOOT` | Initial hardware and archive loader | 47 | 7.3 KiB |
| `RESIDENT` | Permanent kernel, overlay loader, graphics, sound, cards, and runtime | 842–843 (+ 173 library routines) | 168.3–168.6 KiB |
| `OVL0_RACE` | Race simulation, collision, AI, HUD, and rendering | 727–728 | 293.1–294.3 KiB |
| `OVL1_TITLE` | Title, attract, options, language selection, and save loading | 296–301 | 66.8–67.9 KiB |
| `OVL2_ARCADE` | Arcade menus, records, car previews, and unlocks | 347 | 89.2–89.9 KiB |
| `OVL3_CARPREP` | Race-car hydration and grid preparation | 16 | 11.2 KiB |
| `OVL4_GTMENU` | GT Mode map, garage, dealerships, tuning, and events | 311–314 | 73.4–74.4 KiB |
| `OVL5_MOVIE` | Opening and ending movie playback | 55 | 5.3–5.4 KiB |

## State

- The 47 executable images build from authored source and period tool recipes; external disc assets and movies remain on retail media.
- Game C and C++ units are reconstructed alongside 18 evidenced or unresolved game assembly units and 40 Sony PsyQ library assembly units. [Assembly](docs/assembly.md) distinguishes hardware boundaries, ABI stubs, proven scheduling witnesses, and unresolved provenance.
- Sony PsyQ 4.6 and 4.7 runtime modules are reconstructed under `src/lib/` and linked from source.
- Matching proves output bytes under the pinned tools, not recovery of the original source text. Descriptive names and unresolved provenance are recorded in [Names](docs/names.md) and [Assembly](docs/assembly.md).

## Architecture

`BOOT` indexes `GT2.VOL` and `GT2.OVL`, then the resident kernel inflates one overlay into `0x80010000` while keeping `RESIDENT` fixed above `pc0`. The program map and chain-load boundaries are documented in [docs/program-map.md](docs/program-map.md).

`OVL1_TITLE` and `OVL4_GTMENU` build their menus from shared record layouts, event tables, car data, and memory-card state. Their source organization is described in the [menu chapters](docs/program-map.md#subsystem-guides-docssystems).

## The build

No retail images, original executables, Sony SDK archives, or third-party compiler binaries are committed. The period build uses GNU C and C++ 2.8.1, GNU assembler 2.9.1, GNU linker 2.9.1, and Sony PsyQ 4.6/4.7 recipes. Exact inputs and commands are in [docs/building.md](docs/building.md), with identities in [docs/build-identities.md](docs/build-identities.md).

### Verifying with `build.sh`

```sh
sh build.sh --help
```

A complete verification run ends with `Verified 47 executable(s) cleanly.` The required retail inputs and period tools are outside this repository. In GitHub Actions, [`.github/workflows/verify.yml`](.github/workflows/verify.yml) stages and uploads the committed `objdiff` match reports exported from verified local builds without compiling proprietary inputs in CI.

## Layout

| Path | Holds |
| --- | --- |
| `src/` | Boot, resident, overlays, and reconstructed runtime source |
| `include/` | Shared records, platform interfaces, and GTE intrinsics |
| `config/gt2/` | Build matrix, link scripts, hashes, symbols, and reports |
| `build.sh` | Rebuild and verification driver |
| `docs/` | Technical monograph and forensic appendices |
| `assets/` | Redrawn regional cover artwork |

Regional, video, disc, unit, and layout differences are selected by the guards declared in `include/gt2_config.h` and the manifest headers under `include/`.

## Documents

- [Build and verification](docs/building.md)
- [Build identities](docs/build-identities.md)
- [Program map](docs/program-map.md)
- [File formats](docs/formats.md)
- [Names and evidence](docs/names.md)
- [Build history](docs/history.md)
- [Kept constructs](docs/kept-constructs.md)
- [Assembly](docs/assembly.md)
- [Preservation findings](docs/findings.md)
- [Subsystem guides](docs/systems/)

## Licence

Original software: **Gran Turismo 2** © 1999 Sony Computer Entertainment, developed by Polyphony Digital. No original files, disc images, executables, overlays, Sony SDK archives, or compiler binaries are in this repository. The cover images in `assets/` are redrawn PC-98 style pixel art, not scans or downsampled photographs of retail box art.

The material authored here, including reconstructed source text, names, comments, documentation, and build configuration, is licensed under the Viral Public License ([LICENSE-VPL](LICENSE-VPL)) and the Source Seppuku License ([LICENSE-SSL](LICENSE-SSL)). Those licences cover authored material only; the original software and Sony SDK remain the property of their respective owners.
