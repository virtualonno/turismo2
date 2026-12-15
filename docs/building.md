# Building and Toolchain

Gran Turismo 2's six authenticated retail discs (`47` distinct executables across `BOOT`, `RESIDENT`, and `OVL0_RACE` through `OVL5_MOVIE`) are rebuilt from one shared C, C++, and MIPS assembly source tree. No retail disc images, executables, Sony SDK archives, or third-party compilers are committed to this repository; the build tables under `config/gt2/` and `build.sh` specify every pinned input and expected SHA-256.

## Build Pipeline Overview

| Stage | Period Tool | Flags / Role |
| --- | --- | --- |
| Preprocess | `CPPPSX.EXE` (PsyQ 4.4, `2.8.1 SN32 Build 4.0.0010`) | Preprocesses C and C++ units against `include/` and Sony Runtime Library 4.6/4.7 headers. |
| Compile (game C) | `CC1PSX.EXE` (PsyQ 4.4, GNU C `2.8.1 SN32 Build 4.0.0009`) | `-O2 -G0` for all own-code C units (`src/BOOT/`, `src/RESIDENT/`, `src/OVL*`). |
| Compile (game C++) | `CC1PLPSX.EXE` (PsyQ 4.4, GNU C++ `2.8.1 SN32 Build 4.0.0009`) | `-O2 -G0 -frtti -fno-exceptions` for all 40 C++ view-loop, menu, and path units (`-frtti` emits `type_info` tables matching `tinfo.cc`). |
| Compile (`CRUNTIME.LIB`) | `CC1PSX.EXE` (PsyQ 4.6, GNU C `2.95.2 19991024 Build 4.0.0030`) | `-O2 -G0` for the 17 own-code C runtime and heap units listed in `src/RESIDENT/CRUNTIME.LST` (required by EGCS/GCC 2.95's `alias.c` scheduling in `crt_vsprintf` and sibling routines). |
| Compile (Sony SDK C) | `CC1PSX.EXE` (GNU C 2.7.2 Sony Runtime Library builds) | Per-archive `-O2 -G0` recipes (`runtime-library-4-1`, `runtime-library-4-6-cd-pad`, `runtime-library-ecoff-v1-psyq-4.4-cc1psx`) reproducing all 23 C modules under `src/lib/`. |
| Assemble (game & C/C++) | GNU `as` 2.9.1 (`mipsel-unknown-elf`, 4-byte section align) | `-mips1 -G 0` with unpadded 4-byte section alignment (`sh_addralign = 4`). |
| Assemble (hand-written `.s` & SDK) | `ASMPSX` 2.45 / Unix MIPS `as` | Assembles hand-written MIPS assembly units (`src/RESIDENT/*.s`, `src/OVL0_RACE/*.s`, and `src/lib/*/*.s`). |
| Link | GNU `ld` 2.9.1 (`mipsel-unknown-ecoff`, 4-byte section align) | Links `RESIDENT` at `pc0` and each overlay (`BOOT`, `OVL0_RACE`..`OVL5_MOVIE`) at `0x80010000` using the `.LNK` object order under `config/gt2/` and `eco2exe` PS-X EXE header generation. |

### Why GNU `as` 2.9.1 and 4-Byte-Aligned GNU `ld` 2.9.1

- **GNU `as` 2.9.1 division expansion:** In `binutils-2.9.1`, checked unsigned division (`divu $d, $s, $t`) under `.set noreorder` expands to `bne $t, $0, +8` with `divu $0, $s, $t` in the branch delay slot, followed by `break 7` and `mflo $d`. GNU `as` 2.8.1 (used by Gran Turismo 1) places `divu` before `bne` with a delay-slot `nop`, which mismatches GT2's unsigned division sequences (such as the five unsigned divides in `libgcc2.c`'s `__divdi3`).
- **4-byte ECOFF section alignment:** Stock GNU binutils pads ECOFF input sections to 16 bytes in `_bfd_ecoff_new_section_hook`. Using 4-byte section alignment while preserving 16-byte `COMMON` alignment reproduces the original GNU `ld` 2.9.1 ECOFF section layout and linker boundaries (`etext`, `_fdata`, `edata`, `_fbss`, `_gp`, `end`) across all 47 executables without forcing artificial 16-byte gaps between object files.
- **MIPS ECOFF `COMMON` placement:** GNU `ld` 2.9.1 ECOFF places each `COMMON`/`SCOMMON` global in its defining object's block in link order (`*.LNK`) rather than hashing by symbol name.
- **GCC 2.95.2 for `CRUNTIME.LIB`:** Forensics on `crt_vsprintf` (`src/RESIDENT/crt_vspr.c`) prove that Polyphony Digital linked `CRUNTIME.LIB` after compiling it with PsyQ 4.6's GCC 2.95.2 (`19991024`), which schedules `lw $ra, 20($sp)` ahead of `sb $zero, 0($s0)` via EGCS's `alias.c` base-alias pass (impossible in GCC 2.8.1).

## Source Dialect and Declarations

The source tree is written directly in period 1999 GNU C89 and GNU C++98 (`-frtti -fno-exceptions`) against Sony PsyQ 4.6 and 4.7 headers, with build differences routed through `include/gt2_config.h` and its companion manifest headers (`include/gt2_units.h`, `include/gt2_timing.h`, `include/gt2_volume_ids.h`, `include/gt2_hud_layout.h`, `include/gt2_race_config.h`). Shared struct layouts and cross-unit declarations under `include/` and `src/` are maintained under active header-unification standards across all eight logical programs and six retail discs.

## Sony Runtime Library Mix

Every linked Sony PsyQ Runtime Library module (`63` modules, `173` routines, `26,640` bytes of code) is decompiled in `src/lib/` and linked from source (`23` C modules and `40` assembly modules):

- **PsyQ 4.6 (`55` modules):** `LIBAPI` (`24` units), `LIBC`/`LIBC2` (`5` units), `LIBCARD` (`12` units), `LIBCD` (`7` units), `LIBETC` (`4` units), `LIBGTE` (`2` units), and `LIBPRESS` (`1` unit).
- **PsyQ 4.7 (`8` modules):** `LIBPAD` (`src/lib/libpad/`: `pddirini.c`, `pdmaiini.c`, `pdent2.c`, `pdent4.c`, `pdcmd1.c`, `pdcmd2.c`, `pdresres.c`, `pddirres.c`), matching the updated DualShock and JogCon controller stack shipped across all six discs.
- **Unreferenced archives:** `LIBGPU.LIB`, `LIBSND.LIB`, and `LIBSPU.LIB` appear in `config/gt2/RESIDENT.LNK` but pull zero modules because Gran Turismo 2 uses its own direct GP0/DMA renderer and in-house 24-voice SPU sound driver.

## Extracted Binary Content

Twelve embedded compressed binary assets — six regional `OVL1_TITLE` text archives (`data-title.txd` and `data-global.txd` across the three layout tiers) and six `BOOT` splash screens (`notice.tim`, `notice_eu.tim`, `logo-scea.tim`, `logo-scei.tim`, `logo-pdi.tim`, and `logo-scee.tim`) — are extracted from the reader's own authenticated retail binaries into generated C byte-array includes (`content/*.inc`). None are committed to this repository.

## Verifying with `build.sh`

With the pinned period tools, runners (`WIN32_RUNNER` on non-Windows hosts), and your own authenticated retail executables:

```sh
sh build.sh --help
```

`sh build.sh --help` prints every required kit variable, tool variable, runner, and optional program selector (`[PROGRAM...]`). Every build input and every linked executable is verified against its expected SHA-256 recorded in `config/gt2/builds.tsv`, `config/gt2/tools.tsv`, `config/gt2/libraries.tsv`, `config/gt2/headers.sha256`, and [build-identities.md](build-identities.md).

`.github/workflows/verify.yml` runs on pushes to `main`/`master` and manual dispatch (skipping on forks) to stage and upload the committed `objdiff` match reports under `config/gt2/reports/` exported from verified local builds; it does not compile or relink in CI because neither the retail executables nor the proprietary kits are committed to the repository.

### Runtime Verification Boundary

On the primary build (`usa/sim`, `SCUS_944.88`), a bounded boot verification confirms that the rebuilt main executable plus `GT2.OVL` executes from PS1 BIOS reset through `CdInit`, `SCEA Presents`, the copyright/safety notice, `GT2.VOL` directory indexing, and `OVL1_TITLE` unpacking to the live `368x480i` Title Screen over `720` frames with deterministic output identical to the retail binary.
