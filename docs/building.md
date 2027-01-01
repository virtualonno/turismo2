# Building and toolchain

Gran Turismo 2's six retail discs (47 distinct executables across `BOOT`, `RESIDENT`, and
`OVL0_RACE` through `OVL5_MOVIE`) are rebuilt from one shared C, C++, and MIPS assembly source
tree. No retail disc images, executables, Sony SDK archives, or third-party compilers are committed
to this repository; the build tables under `config/gt2/` and `build.sh` specify every pinned input
and expected SHA-256 digest.

## Historical retail environment versus pinned reconstruction toolchain

The retail disc binaries point to a Unix MIPS build pipeline rather than SN Systems' Win32 PsyQ
linker: `GT2.OVL` stores RFC 1952 `gzip -9` streams stamped with `OS = 3` (Unix), all 47
executables link with GNU `as` 2.9.1 + 4-byte-aligned GNU `ld` 2.9.1 ECOFF + `eco2exe` (never SN
Systems `PSYLINK`), and Sony's PlayStation Programmer Tool Runtime Library 4.6/4.7 archives
(`LIB*.LIB`) were built with Sony's Unix MIPS toolchain (`gcc 2.7.2` / `gcc 2.8.1` / `egcs`/`gcc
2.95.x`).

This repository pins Win32 PsyQ 4.4 (`CC1PSX.EXE` / `CC1PLPSX.EXE`, `2.8.1 SN32 BUILD 4.0.0010`)
and PsyQ 4.6 (`CC1PSX.EXE`, `2.95.2 19991024 BUILD 4.0.0030`) as its **reconstruction compilers**
because their upstream GCC 2.8.1 and GCC 2.95.2 backends produce byte-identical codegen to the
retail objects. Byte-exact reproduction with those Win32 binaries establishes upstream GCC backend
equivalence, not that Polyphony Digital compiled Gran Turismo 2 with Win32 PsyQ.

## Build pipeline overview

| Stage | Pinned reconstruction tool | Flags / role |
| --- | --- | --- |
| Preprocess | `CPPPSX.EXE` (PsyQ 4.4, `2.8.1 SN32 BUILD 4.0.0010`) | Preprocesses C and C++ units against `include/` and Sony Runtime Library 4.6/4.7 headers. |
| Compile (game C) | `CC1PSX.EXE` (PsyQ 4.4, GNU C `2.8.1 SN32 BUILD 4.0.0010`) | `-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float` for own-code C units (`src/BOOT/`, `src/RESIDENT/`, `src/OVL*`). |
| Compile (game C++) | `CC1PLPSX.EXE` (PsyQ 4.4, GNU C++ `2.8.1 SN32 BUILD 4.0.0010`) | `-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -frtti -fno-exceptions -fvtable-thunks` for 28 game C++ units (`-frtti` emits `type_info` tables matching `tinfo.cc`). |
| Compile (`libgcc2` & RTTI) | `CC1PSX.EXE` / `CC1PLPSX.EXE` (PsyQ 4.4, `libgcc` recipe) | `-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -fexceptions` (plus `-frtti` without `-fvtable-thunks` for `src/RESIDENT/rtti_cast.cpp`, emitting classic 8-byte vtable entries and `.eh_frame`, with divide checks enabled for `src/RESIDENT/libgcc_division.c`). |
| Compile (`CRUNTIME.LIB`) | `CC1PSX.EXE` (PsyQ 4.6, GNU C `2.95.2 19991024 BUILD 4.0.0030`) | `-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float` for the 17 own-code C runtime and heap units listed in `src/RESIDENT/CRUNTIME.LST`. |
| Compile (Sony SDK C) | Sony Unix MIPS GCC `2.7.2` / pinned PsyQ `CC1PSX.EXE` | Three per-archive `-O2 -G0` recipes (`runtime-library-4-1`, `runtime-library-4-6-cd-pad`, `runtime-library-ecoff-v1-psyq-4.4-cc1psx`) reproducing all 23 C modules under `src/lib/`. |
| Assemble (game & C/C++) | GNU `as` 2.9.1 (`mipsel-unknown-elf`, 4-byte section align) | `-mips1 -G 0` with unpadded 4-byte section alignment (`sh_addralign = 4`). |
| Assemble (hand-written `.s` & SDK) | `ASMPSX` / `ASPSX` / Unix MIPS `as` | Assembles hand-written MIPS assembly units (`src/RESIDENT/*.s`, `src/OVL0_RACE/*.s`, and `src/lib/*/*.s`). |
| Link | GNU `ld` 2.9.1 (`mipsel-unknown-ecoff`, 4-byte section align) | Links `RESIDENT` at `pc0` and each overlay (`BOOT`, `OVL0_RACE`..`OVL5_MOVIE`) at `0x80010000` using the `.LNK` object order under `config/gt2/` and `eco2exe` PS-X EXE header generation (never SN Systems `PSYLINK`). |

### Why GNU `as` 2.9.1 and 4-byte-aligned GNU `ld` 2.9.1

In `binutils-2.9.1`, checked unsigned division (`divu $d, $s, $t`) under `.set noreorder` expands
to `bne $t, $0, +8` with `divu $0, $s, $t` in the branch delay slot, followed by `break 7` and
`mflo $d`. GNU `as` 2.8.1 (used by Gran Turismo 1) places `divu` before `bne` with a delay-slot
`nop`, which mismatches GT2's checked division sequences (such as the unsigned divides in
`src/RESIDENT/libgcc_division.c`'s `__divdi3()`).

Stock GNU binutils pads ECOFF input sections to 16 bytes in `_bfd_ecoff_new_section_hook`. Using
4-byte section alignment while preserving 16-byte `COMMON` alignment reproduces the original GNU
`ld` 2.9.1 ECOFF section layout and linker boundaries (`etext`, `_fdata`, `edata`, `_fbss`, `_gp`,
`end`) across all 47 executables without artificial 16-byte gaps between object files. GNU `ld`
2.9.1 ECOFF places each `COMMON` and `SCOMMON` global in its defining object's block in link order
(`config/gt2/*.LNK`) rather than hashing by symbol name (`common_hash_order = false`).

In `crt_vsprintf()` (`src/RESIDENT/crt/crt_vspr.c`), the retail binary schedules `lw $ra, 20($sp)`
ahead of `sb $zero, 0($s0)` through EGCS's `alias.c` base-alias pass, which GCC 2.8.1 lacks;
reconstructing all 17 units of `CRUNTIME.LIB` (`src/RESIDENT/CRUNTIME.LST`) with the pinned PsyQ
4.6 GCC 2.95.2 (`19991024 BUILD 4.0.0030`) matches every byte across all six discs via upstream
GCC 2.95.2 backend equivalence. See
[compiler archaeology](findings/compiler-archaeology-and-abi.md) for the full codegen evidence.

## Source dialect and declarations

The source tree is written directly in period 1999 GNU C89 and GNU C++98 against Sony
PlayStation Programmer Tool Runtime Library 4.6 and 4.7 headers, with build differences routed
through `include/gt2_config.h` and its companion
manifest headers (`include/gt2_units.h`, `include/gt2_timing.h`, `include/gt2_volume_ids.h`,
`include/gt2_hud_layout.h`, `include/gt2_text_layout.h`, `include/gt2_race_config.h`,
`include/gt2_boot_config.h`). Shared struct layouts and cross-unit declarations live under
`include/` and per-program internal headers so all eight logical programs and six retail discs
build from one tree.

### Which classless units need C++?

Sixteen classless units were rebuilt with `CC1PSX.EXE` at `-O2 -G0`, keeping object order and data
initializers fixed while substituting struct tags, block declarations, and ordinary pointers for
C++ references. Eleven reproduce the retail images on every disc that links them: the boot disc
index, six shared menu/title units, and four resident units. This establishes that C suffices for
those eleven, not which filename suffix the original files carried.

Five classless units still require `CC1PLPSX.EXE`. Code figures below compare the indicated
half-open symbol spans in the linked image, not downstream bytes displaced by the change:

| Unit | C result versus retail C++ layout |
| --- | --- |
| `src/OVL1_TITLE/race/menu_car_parts.cpp` | `OVL4_GTMENU`: `GTMenuBuildRandomCarEntry` to `GTMenuGetWheelFilenameKey` grows 2,732 -> 2,736 B (+4) on all discs; `GTMenuBuildCarPartsCache()` also differs in place. |
| `src/OVL1_TITLE/race/title_race_entries.cpp` | `title_prepare_license_race_setup` to `GTMenuLookupValueByName` grows 868 -> 876 B (+8) on all discs; the arcade setup loop uses a `CarRecord` reference in C++. |
| `src/RESIDENT/render/ordering_table.cpp` | `ot_pool_begin` to `ot_pool_end` grows 340 -> 348 B (+8) on all discs; first instruction differences appear in `ot_pool_finalize()`. |
| `src/OVL1_TITLE/race/menu_race_codes.cpp` | String literal emission order changes: 60 literal bytes differ, plus 26 / 30 / 34 / 40 / 52 / 44 relocated pointer bytes across the six discs. |
| `src/RESIDENT/cd/volume_paths.cpp` | Same-size image, different path literal order and `g_archive_paths` pointers: 6,324 / 5,832 / 6,325 / 3,423 / 6,320 / 6,320 differing bytes across the six discs even though the unit contains no functions. |

Disc order for the last two rows: US Simulation, US Arcade, Japan Simulation, Japan Arcade, Europe
Simulation, Europe Arcade.

## Sony Runtime Library mix

Every linked Sony PlayStation Programmer Tool Runtime Library module (63 modules, 173 routines,
26,640 bytes of code, distinct from SN Systems' PsyQ kit) is reconstructed in `src/lib/` and linked
from source (23 C modules and 40 assembly modules):

| Library | Release | Units (`C` + `.s`) | Recipe / notes |
| --- | --- | ---: | --- |
| `LIBAPI` | Runtime Library 4.6 | 24 (1 + 23) | BIOS, event, interrupt, and pad low-level wrappers (`runtime-library-4-1` for `PAD`) |
| `LIBC` / `LIBC2` | Runtime Library 4.6 | 5 (0 + 5) | BIOS C stubs (`bcopy`, `bzero`, `strncmp`, `printf`, `puts`) |
| `LIBCARD` | Runtime Library 4.6 | 12 (2 + 10) | Memory card protocol and event modules (`runtime-library-4-1` + `runtime-library-ecoff-v1-psyq-4.4-cc1psx`) |
| `LIBCD` | Runtime Library 4.6 | 7 (7 + 0) | CD-ROM driver (`runtime-library-4-1` for `EVENT`, `runtime-library-4-6-cd-pad` for `BIOS_1`..`S_016`) |
| `LIBETC` | Runtime Library 4.6 | 4 (4 + 0) | Interrupt, DMA, VBlank, and VSync callbacks (`runtime-library-4-1`) |
| `LIBGTE` | Runtime Library 4.6 | 2 (0 + 2) | GTE geometry initialization (`InitGeom`, `_patch_gte`) |
| `LIBPAD` | Runtime Library 4.7 | 8 (8 + 0) | Updated DualShock and JogCon stack (`src/lib/libpad/`: `pddirini.c`..`pddirres.c`, `runtime-library-4-6-cd-pad`) |
| `LIBPRESS` | Runtime Library 4.6 | 1 (1 + 0) | MDEC decoder (`DecDCTReset`, `DecDCTin`, `DecDCTout`, `runtime-library-4-1`) |

Unreferenced archives `LIBGPU.LIB`, `LIBSND.LIB`, and `LIBSPU.LIB` remain listed in
`config/gt2/RESIDENT.LNK` but pull zero modules because Gran Turismo 2 uses its own direct GP0/DMA
renderer and in-house 24-voice SPU sound driver.

## Extracted binary content

Twelve embedded compressed binary assets (six regional `OVL1_TITLE` text archives, `data-title.txd`
and `data-global.txd` across the three layout tiers, and six `BOOT` splash screens: `notice.tim`,
`notice_eu.tim`, `logo-scea.tim`, `logo-scei.tim`, `logo-pdi.tim`, and `logo-scee.tim`) are
extracted from the reader's own retail binaries into generated C byte-array includes
(`content/*.inc`) declared in `config/gt2/assets.tsv`. None are committed to this repository.

## Verifying with `build.sh`

With the pinned period tools, runners (`WIN32_RUNNER` on non-Windows hosts), and your own retail
executables:

```sh
sh build.sh --help
```

`sh build.sh --help` prints every required kit variable, portable host GNU `as`/`ld` discovery
variable (`config/gt2/tools/build-gnu-ld-ecoff.sh` and `config/gt2/tools/patches/` build the
patched `binutils-2.9.1` MIPS ECOFF linker on any host without pinning a private `ld.exe` binary
hash), runner, and optional program selector (`[PROGRAM...]`). Every build input and every linked
executable is verified against its expected SHA-256 recorded in `config/gt2/builds.tsv`,
`config/gt2/tools.tsv`, `config/gt2/libraries.tsv`, `config/gt2/headers.sha256`, and
[build-identities.md](build-identities.md); the zero-dependency ISO C99 helper
(`config/gt2/build_tool.c`) then packs and SHA-256-verifies all 6 retail `GT2.OVL` overlay
containers via pure C99 GNU `gzip 1.2.4` deflate against `config/gt2/containers.tsv`.

`.github/workflows/verify.yml` runs on pushes to `main`/`master` and manual dispatch (skipping on
forks) to stage and upload the committed `objdiff` match reports under `config/gt2/reports/`
exported from verified local builds; it does not compile or relink in CI because neither the retail
executables nor the proprietary kits are committed to the repository.

## Shiftability and runtime verification gates

Beyond byte-exact whole-image matching across all 47 executables:

- **Relocation shift-check (`47/47`):** Uniform origin shifting (`+0x100` and `+0x1000` byte
  deltas) moves `LNK` section origins, overlay load addresses, BSS/SBSS ranges, and main-RAM base
  symbols together (proving main-RAM references use linker relocations rather than pinned
  `0x80xxxxxx` literals, while preserving relative object adjacency) and leaves PlayStation
  hardware, Scratchpad (`0x1F800000`), MMIO (`0x1F801000`), and BIOS addresses at their fixed
  absolute addresses.
- **Lockstep runtime verification (`9` scenarios, `12,070` frames):** Deterministic PlayStation
  lockstep verification exercises all 6 disc boot-to-title traces (`720` frames each), a
  `1,600`-frame GT Mode trace (`gtmenu_us_sim`), a `2,400`-frame Arcade 3D race trace
  (`race_us_arcade`), and a `3,750`-frame reactive 3D Arcade driving script
  (`gt2_arcade_race_3d`). Full scenario definitions and hardware witnesses are documented
  in [docs/runtime-verification.md](runtime-verification.md).
