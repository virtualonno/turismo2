# Runtime verification and relocation shiftability

Byte-exact relinking confirms that compiled objects reproduce retail instructions and data at their
original fixed addresses. Gran Turismo 2 layers two orthogonal verification gates on top of
whole-image byte matching: deterministic PlayStation lockstep emulation across all six retail
discs and relocation shift-checking across all 47 distinct executables and overlays.

## Lockstep runtime suite (9 scenarios, 12,070 frames)

The nine-scenario runtime suite executes the rebuilt main PS-X executable and rebuilt `GT2.OVL`
side by side against the original retail disc image in a deterministic PlayStation emulator. Every
scenario mounts a virtual memory card in slot 0 (`memcard0 = true`) and replays deterministic
controller scripts. Witness scope scales by scenario: the six boot scenarios (`boot_*`) and
`gtmenu_us_sim` verify `CD_init:` console output, disc file accesses (`GT2.VOL`, `GT2.OVL`, plus
`STREAM.DAT` on Arcade discs), and minimum distinct rendered frames; `race_us_arcade` adds
`MUSIC.DAT`, GP0 polygon minimums, and the live `overlay_slot_word` selector at `0x8001000C`; and
`gt2_arcade_race_3d` checks seven staged RAM-watch and display assertions during active 3D driving.

| Scenario | Build & main EXE | Video | Frames | Input script summary | Required witnesses / assertions |
| --- | --- | --- | ---: | --- | --- |
| `boot_us_sim` | `usa/sim` (`SCUS_944.88`) | NTSC 60 Hz | 720 | 4 `START` taps (frames 250–635) | `CD_init:`, `GT2.VOL`, `GT2.OVL`, `>= 15` distinct frames |
| `boot_us_arcade` | `usa/arcade` (`SCUS_944.55`) | NTSC 60 Hz | 720 | 4 `START` taps (frames 250–635) | `CD_init:`, `GT2.VOL`, `GT2.OVL`, `STREAM.DAT`, `>= 15` distinct frames |
| `boot_jp_sim` | `japan/sim` (`SCPS_101.17`) | NTSC 60 Hz | 720 | 4 `START` taps (frames 250–635) | `CD_init:`, `GT2.VOL`, `GT2.OVL`, `>= 20` distinct frames |
| `boot_jp_arcade` | `japan/arcade` (`SCPS_101.16`) | NTSC 60 Hz | 720 | 4 `START` taps (frames 250–635) | `CD_init:`, `GT2.VOL`, `GT2.OVL`, `STREAM.DAT`, `>= 20` distinct frames |
| `boot_eu_sim` | `europe/sim` (`SCES_123.80`) | PAL 50 Hz | 720 | 4 `START` taps (frames 250–635) | `CD_init:`, `GT2.VOL`, `GT2.OVL`, `>= 25` distinct frames |
| `boot_eu_arcade` | `europe/arcade` (`SCES_023.80`) | PAL 50 Hz | 720 | 4 `START` taps (frames 250–635) | `CD_init:`, `GT2.VOL`, `GT2.OVL`, `STREAM.DAT`, `>= 25` distinct frames |
| `gtmenu_us_sim` | `usa/sim` (`SCUS_944.88`) | NTSC 60 Hz | 1,600 | Boot `START` skips + 6 `CROSS` menu confirms (frames 740–1415) | `CD_init:`, `GT2.VOL`, `GT2.OVL`, `>= 30` distinct frames |
| `race_us_arcade` | `usa/arcade` (`SCUS_944.55`) | NTSC 60 Hz | 2,400 | Boot `START` skips + 14 `CROSS` selections + 200-frame throttle hold (frames 2150–2350) | `CD_init:`, `GT2.VOL`, `GT2.OVL`, `STREAM.DAT`, `MUSIC.DAT`, `>= 200,000` GP0 polygons, `>= 500` distinct frames, `overlay_slot_word` selector at `0x8001000C` |
| `gt2_arcade_race_3d` | `usa/arcade` (`SCUS_944.55`) | NTSC 60 Hz | 3,750 | Reactive driving script: boot skips, `CROSS` taps until `OVL0_RACE` load, green-flag hold, 300-frame launch, 90-frame right/left analog ramps (`±22,000`), 30-frame `SQUARE` brake, 320-frame `CROSS` drive | 7/7 assertions: `race_overlay_loaded` (`ovl_word == 0xAFAD0010`), `race_green_flag` (`countdown == 0`, `p1_imode == 2`, `race_elapsed > 500`), `launched_and_accelerating` (`p1_speed > 4000`, `p1_rpm > 3500`, `p1_throttle == 4096`, `p1_gear >= 1`), `steered_right` (`p1_steer != 0`), `steered_left` (`p1_steer != 0`), `braked` (`p1_brake > 0`), `active_3d_race_complete` (after `>= 500` GP0 prims within 10 frames: `ovl_word == 0xAFAD0010`, `race_elapsed > 10000`, `p1_speed > 5000`, `p1_rpm > 3000`, `p1_gear >= 2`, `p1_lap >= 1`, `display_non_black` `min_luma >= 10`) |
| **Suite total** | **All 6 retail discs** | **NTSC + PAL** | **12,070** | **Boot, FMV, Title, GT Mode, Arcade, CarPrep, and 3D Race (fixed + reactive driving)** | **Every major runtime overlay (`BOOT`, `RESIDENT`, `OVL0`–`OVL5`) and live 3D driving physics exercised** |

### Overlay coverage across the nine traces

```mermaid
flowchart LR
    BIOS["PS1 BIOS Reset"] --> BOOT["BOOT (0x80010000): CdInit, splash logos, GT2.VOL/GT2.OVL index"]
    BOOT -->|"Arcade discs"| OVL5["OVL5_MOVIE (STREAM.DAT MDEC opening)"]
    BOOT -->|"Sim discs"| OVL1["OVL1_TITLE (Title screen & autoload)"]
    OVL5 -->|"START skip"| OVL1
    OVL1 -->|"gtmenu_us_sim (CROSS)"| OVL4["OVL4_GTMENU (GT Mode map & menus)"]
    OVL1 -->|"race_us_arcade (CROSS)"| OVL2["OVL2_ARCADE (Arcade car & course menus)"]
    OVL2 --> OVL3["OVL3_CARPREP (800 KiB car-parts hydration)"]
    OVL3 --> OVL0["OVL0_RACE (MUSIC.DAT XA + >=200,000 GP0 polys, throttle held)"]
```

- **Disc-role divergence verified at boot:** On all three Arcade scenarios (`boot_us_arcade`,
  `boot_jp_arcade`, `boot_eu_arcade`), `BOOT` exits through `overlay_switch_to_default_entry()` into
  `OVL5_MOVIE` (slot 5) and streams the opening MDEC movie from `STREAM.DAT` before `START` skips
  to `OVL1_TITLE`. On all three Simulation scenarios (`boot_us_sim`, `boot_jp_sim`, `boot_eu_sim`),
  `BOOT` transitions directly into `OVL1_TITLE` without reading `STREAM.DAT`, matching
  `GT2_RACE_DEFAULT_RETURN` (`5` vs `1`) in `include/gt2_race_config.h`.
- **PAL 50 Hz verification:** `boot_eu_sim` and `boot_eu_arcade` pass `--pal` (`pal = true`),
  exercising `GT2_VIDEO_PAL` display initialization (`display_state.c`), 512i boot logo clamping
  (`boot_logo_sequence.cpp`), the 5-language picker, and Europe's 26-slot `OVL5_MOVIE` ring buffer
  on `europe/arcade`.
- **Full Arcade-to-Race overlay chain (`race_us_arcade`):** Over 2,400 frames, `race_us_arcade`
  chains `BOOT` -> `OVL5_MOVIE` -> `OVL1_TITLE` -> `OVL2_ARCADE` -> `OVL3_CARPREP` -> `OVL0_RACE`,
  sampling the live 32-bit `overlay_slot_word` at `0x8001000C` to track overlay swaps, reading both
  `STREAM.DAT` (opening and course preview FMV) and `MUSIC.DAT` (in-race CD-XA BGM), holding
  `CROSS` for 200 frames of active 3D driving, and confirming at least 200,000 GP0 polygons and 500
  distinct rendered frames.
- **Career Mode overlay entry (`gtmenu_us_sim`):** Over 1,600 frames, `gtmenu_us_sim` boots
  `SCUS_944.88`, passes through `OVL1_TITLE` and Memory Card autoload, and inflates `OVL4_GTMENU`
  to load the 800 KiB car-data table directory and enter Gran Turismo Mode.

- **Reactive 3D driving script (`gt2_arcade_race_3d`):** Separates explicit controller stimuli
  from checked predicates across the staged `gt2_arcade_race_3d` driving trace. Steering predicates
  (`steered_right`, `steered_left`) verify a nonzero steering response (`p1_steer != 0`) after each
  90-frame analog ramp (`0 -> +22,000` and `+22,000 -> -22,000`); braking verifies `p1_brake > 0`
  during the 30-frame `SQUARE` hold; and `active_3d_race_complete` asserts lower bounds on active
  driving state (`race_elapsed > 10,000`, `p1_speed > 5,000`, `p1_rpm > 3,000`, `p1_gear >= 2`,
  `p1_lap >= 1`), `>= 500` GP0 primitives within 10 frames, and non-black display luma (`>= 10`)
  rather than asserting a specific top speed.

### Scope boundary of the runtime suite

The 9-scenario suite verifies lockstep parity across startup, BIOS/CD/SPU/PAD/CARD initialization,
MDEC movie streaming, Title autoload, GT Mode initialization, Arcade menu navigation, CarPrep
hydration, and 3D race simulation, live driving inputs (launch, steering, braking), and GTE
rendering. Longer endurance races, multi-lap pit stops, 2-player split-screen races, Memory Card
save/load error injection, and full career completion remain outside these nine deterministic
traces.

## Relocation shiftability (`47/47` executables and overlays)

Byte matching alone cannot detect a hardcoded main-RAM address (`0x8001xxxx`..`0x801fxxxx`) left
behind in C data tables or hand-written MIPS assembly: at the original link addresses, a literal
integer and a relocated symbol assemble to identical machine words. Uniform origin shifting at
`+0x100` bytes and `+0x1000` bytes proves that every main-RAM symbol reference across all 47
executables resolves through linker relocations rather than pinned `0x80xxxxxx` literals. Because
uniform origin shifts move adjacent sections and objects together, they preserve relative adjacency
and are distinct from inserting intra-section padding between individual routines or globals.

### How PlayStation shifted linking works

When shifting a PlayStation target by a 4-byte-aligned delta (`+0x100` or `+0x1000` bytes), the
PS1 build pipeline applies a coordinated transformation without modifying source files or
configuration:

1. **Linker command file (`*.LNK`) origin rewriting:** Every standalone `org $800xxxxx` directive
   and `group org($800xxxxx)` attribute in `config/gt2/*.LNK` shifts upward by `shift_bytes`,
   verifying 4-byte alignment and PlayStation 2 MiB main-RAM bounds (`0x80000000..0x80200000` for
   kseg0, `0xA0000000..0xA0200000` for kseg1).
2. **Overlay and resident section shifting:** Raw overlay load origins (`0x80010000` for `BOOT`
   and `OVL0_RACE`..`OVL5_MOVIE`), `RESIDENT` entry points (`pc0`), `.text`/`.data` origins, and
   `.bss`/`.sbss` boundaries shift coherently while preserving the prefix-overlay relationship
   between `BOOT` and `RESIDENT`.
3. **Cross-overlay base-symbol shifting:** Main-RAM symbols exported between `RESIDENT` and the six
   overlays shift by `shift_bytes` when the owning base program shifts.
4. **Hardware-address preservation:** Addresses outside PlayStation 2 MiB main RAM — Scratchpad RAM
   (`0x1F800000..0x1F8003FF`), hardware MMIO registers (`0x1F801000..0x1F801FFF`: DMA, GPU, MDEC,
   Root Counters, SPU, CD), and PlayStation BIOS ROM vectors — remain pinned at their fixed
   absolute hardware addresses.

### Structural guarantees checked across `+0x100` and `+0x1000`

Testing both a small 256-byte delta (`+0x100`, shifting within the same 64 KiB `lui` page for most
symbols while moving low-16-bit `%lo` offsets and `J`/`JAL` 26-bit targets) and a 4 KiB delta
(`+0x1000`, forcing `%hi`/`%lo` carry transitions across 64 KiB boundaries on `lui`/`addiu` pairs)
exercises every MIPS I relocation class (`R_MIPS_26`, `R_MIPS_HI16`, `R_MIPS_LO16`, `R_MIPS_32`)
across all 390 source units, including the 18 retained game assembly units and 47 fallthrough
thunks in `include/psx_thunks.h`.
