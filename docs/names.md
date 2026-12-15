# Naming Conventions and Provenance

Gran Turismo 2's retail executables are stripped of debugging symbols, yet several strong sources of original identifiers survive directly inside the binaries, alongside descriptive names chosen across this decompilation.

## Original Names Preserved in the Binaries

1. **GNU C++ 2.8.1 RTTI (`type_info`) class names:** Compiling the 40 C++ units with `-frtti` embeds the original authors' exact class names as null-terminated strings inside `RESIDENT` and the overlays. All 18 polymorphic view-loop and menu classes carry their verified retail names:
   - `psxViewLoop`, `psxViewLoopDoubleBuffer`, `ScreenViewLoop` (`RESIDENT`)
   - `RaceViewLoop`, `RaceMenuLoop`, `ArcadeRaceLoop`, `GranTurismoRaceLoop`, `RaceDevelopment`, `QuickMenu` (`OVL0_RACE`)
   - `BaseMenu`, `TitleMenu`, `TitleTimerPage` (`OVL1_TITLE`)
   - `ArcadeMenu`, `ArcadeRacingMenu` (`OVL2_ARCADE`)
   - `GTMenu`, `GTBattleMenu` (`OVL4_GTMENU`)
   - `psxMovieLoop` (`OVL5_MOVIE`)
2. **Sony PsyQ 4.6 / 4.7 Runtime Library symbols (`src/lib/`):** All 173 linked Sony library routines (`CdInit`, `CdGetSector`, `InitCARD`, `StartCARD`, `PadInitDirect`, `PadGetState`, `PadSetAct`, `DecDCTReset`, `InitGeom`, `VSyncCallback`, `DMACallback`, `ResetCallback`, etc.) carry Sony's authentic PsyQ API names and module filenames (`s_021.c`, `pddirini.c`, `pdmaiini.c`, `a07.s`, `c170.s`, etc.).
3. **GCC 2.8.1 runtime and `tinfo.cc` symbols:** `__main`, `_exit`, `__divdi3`, `__udivdi3`, `__moddi3`, `__umoddi3`, `__builtin_delete`, `__rtti_si`, `__rtti_user`, `__rtti_class`, and `__dynamic_cast` follow GNU C/C++ 2.8.1's `libgcc2.c` and `cp/tinfo.cc` conventions.
4. **Embedded strings and diagnostic messages:** Runtime strings anchor domain vocabulary directly from Polyphony Digital's code — such as `GT2.VOL`, `GT2.OVL`, `"/crsmap"`, `"/carparam/gtmode_race.dat.gz"`, `"One-Make"`, `"GET KIDS PRIZE!"`, `"TEST LANGUAGE SEL"`, `"Stack Overflow (%d bytes)"`, `"new_paramaS"`, and retail track codenames (`"testline"`, `"test_in2"`, `"sprint2"`, `"Gtest"`, `"tahiti_test7"`).

## Descriptive Names Authored Here

Where retail executables preserve no symbol name (the bulk of game C functions, static helpers, globals, and struct layouts), descriptive names are chosen to reflect verified runtime behavior, call graph role, and data layout:

- **Program prefixes:** Functions and globals scoped to one overlay generally begin with its domain prefix (`boot_*`, `race_*`, `car_*`, `title_*`, `arcade_*`, `GTMenu*`/`gtmenu_*`, `movie_*`, `sound_*`/`voice_*`/`seq_*`, `card_*`, `cd_stream_*`, `pad_*`, `disp_*`, `ot_pool_*`, `prim_buf_*`).
- **Global variables:** Prefixed with `g_` (file-local statics with `s_` where appropriate) — e.g., `g_game_state`, `g_race_context`, `g_overlay_archive_table`, `g_overlay_transition_state`, `g_display_vsync_state`, `g_card_manager_state`, `g_pad_ports_state`, `g_prim_buf_ptr`, `g_prim_buf_end`, `g_volume_base_lba`, `g_gtmenu_sorted_event_names`.
- **C++ methods and RTTI classes:** Member variables in C++ classes follow `m_` (`m_prim_buf`, `m_ot_pool`, `m_cur_page`, `m_unskippable`) and retain their verified RTTI class names.
- **Zero generated placeholder identifiers:** Every routine, global, type, local label, and filename across `src/` and `include/` carries a descriptive or original name rather than a raw load-address placeholder.
- **No false claim of original source text:** Descriptive names document verified behavior and layout; they are not claims of Polyphony Digital's lost internal identifier spellings except where backed by RTTI, Sony SDK headers, or embedded strings.
