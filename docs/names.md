# Naming conventions and provenance

Gran Turismo 2's retail executables are stripped of debugging symbols, yet four direct sources of
original identifiers survive inside the binaries alongside descriptive names chosen across this
decompilation. This chapter separates binary-proven original spellings from descriptive names
authored during reconstruction.

## Original names preserved in the binaries

### 1. GNU C++ 2.8.1 RTTI (`type_info`) class names

Compiling the 28 game C++ units with `-frtti` embeds the original authors' exact class names as
null-terminated strings inside `BOOT`, `RESIDENT`, and the overlays. All 18 polymorphic game
view-loop and menu classes carry their verified retail names (matching
[systems/view-loops-and-rendering.md](systems/view-loops-and-rendering.md)):

| Program | Verified RTTI class names |
| --- | --- |
| `BOOT` | `VendorBootLogo` |
| `RESIDENT` | `ScreenViewLoop`, `psxViewLoop`, `psxViewLoopDoubleBuffer` |
| `OVL0_RACE` | `RaceViewLoop`, `RaceDevelopment`, `QuickMenu`, `PreQuickMenuIO`, `RaceMenuLoop`, `ArcadeRaceLoop`, `GranTurismoRaceLoop` |
| `OVL1_TITLE` | `BaseMenu` |
| `OVL2_ARCADE` | `ArcadeMenu`, `ArcadeRacingMenu` |
| `OVL4_GTMENU` | `GTMenu`, `GTLoadingMenu`, `GTBattleMenu` |
| `OVL5_MOVIE` | `psxMovieLoop` |

### 2. Sony PlayStation Programmer Tool Runtime Library 4.6 and 4.7 symbols (`src/lib/`)

All 173 linked Sony library routines (`CdInit`, `CdGetSector`, `InitCARD`, `StartCARD`,
`PadInitDirect`, `PadGetState`, `PadInfoAct`, `PadSetAct`, `PadSetActAlign`, `DecDCTReset`,
`InitGeom`, `VSync`, `DMACallback`, `ResetCallback`, `Krom2RawAdd`, and the remaining linked Sony
Runtime Library API) retain Sony's original API names and archive module filenames (`pddirini.c`, `pdmaiini.c`,
`a07.s`, `c171.s`, `s_014.c`).

### 3. GCC 2.8.1 runtime and `tinfo.cc` symbols

`__main`, `_exit`, `__divdi3`, `__builtin_delete`, `__rtti_si`, `__rtti_user`, `__rtti_class`, and
the four RTTI runtime classes in `src/RESIDENT/rtti_cast.cpp` (`type_info`, `__user_type_info`,
`__si_type_info`, `__class_type_info`) follow GNU C/C++ 2.8.1's `libgcc2.c` and `cp/tinfo.cc`
conventions directly.

### 4. Embedded strings, paths, and diagnostic messages

Runtime strings anchor domain vocabulary directly from Polyphony Digital's binaries: `GT2.VOL`,
`GT2.OVL`, `"/crsmap"`, `"/carparam/gtmode_race.dat.gz"`, `"/carparam/gtmode_data_dev.dat.gz"`,
`"General01"`, `"One-Make"`, `"GET KIDS PRIZE!"`, `"TEST LANGUAGE SEL"`,
`"Stack Overflow (%d bytes)"`, `"new_paramaS"`, and retail track codenames (`"testline"`,
`"test_in2"`, `"sprint2"`, `"Gtest"`, `"tahiti_test7"`).

## Descriptive names authored here

Where retail executables preserve no symbol name (the bulk of game C functions, static helpers,
globals, and struct layouts), descriptive names reflect verified runtime behavior, call-graph role,
and data layout:

- **Subsystem prefixes:** Functions and globals scoped to one overlay or driver begin with a domain
  prefix (`boot_*`, `race_*`, `car_*`, `camera_*`, `title_*`, `arcade_*`, `carprep_*`,
  `GTMenu*`/`gtmenu_*`, `movie_*`, `sound_*`/`voice_*`/`seq_*`/`spu_*`, `card_*`, `cd_stream_*`,
  `volume_*`, `pad_*`, `disp_*`, `gpu_*`, `ot_pool_*`, `prim_buf_*`).
- **Storage scope:** Globals use `g_` (`g_game_state`, `g_race_context`, `g_overlay_archive_table`,
  `g_overlay_transition_state`, `g_display_vsync_state`, `g_card_manager_state`,
  `g_pad_ports_state`, `g_prim_buf_ptr`, `g_prim_buf_end`, `g_volume_base_lba`,
  `g_gtmenu_sorted_event_names`); file-local statics use `s_` where appropriate.
- **C++ members:** Member fields use `m_` (`m_prim_buf`, `m_ot_pool`, `m_cur_page`,
  `m_frame_interval`, `m_disp_rect`) while preserving verified RTTI class names.
- **Capability and manifest macros:** Build variation names the behavior rather than the disc
  serial (`GT2_VIDEO_PAL`, `GT2_LOCALE_JP`, `GT2_LOCALE_US`, `GT2_LOCALE_EU`, `GT2_LOCALE_WEST`,
  `GT2_DISC_ARCADE`, `GT2_DISC_GT_MODE`, `GT2_BOUNDED_RANKING_SLOTS`, `GT2_SPU_DMA_FLUSH_BLOCK`).
- **Boundary on original spelling:** Descriptive names document verified behavior and binary
  layout; they are not claims of Polyphony Digital's lost internal identifier spellings except
  where backed by RTTI, Sony SDK archives, GCC runtime ABI, or embedded strings.
