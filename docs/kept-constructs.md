# Kept compiler constructs

Across all 16,913 routines in Gran Turismo 2, zero `register` variable pins and zero local scalar
`volatile` Scratchpad casts remain. All compiled-unit COP2/GTE
(`mfc2`/`mtc2`/`ctc2`/`cfc2`/`lwc2`/`swc2`/`c2`) operations live in `include/gte_inline.h`, all
24-bit GPU ordering-table tag splices (`lwl`/`swl`), unaligned 32-bit loads/stores, asynchronous
`HI`/`LO` multiply/divide ops, `$sp` capture, and the `PSX_START_INFLATE` stack-switching pivot
(called from `src/RESIDENT/cd/inflate_stream.c`) live in `include/psx_intrinsics.h`, and all 47
fallthrough entries live in `include/psx_thunks.h` (`include/psx_hw.h` holds pure MMIO register
definitions with zero inline assembly). See [assembly.md](assembly.md) for the entry and coroutine
contracts. Outside the 18 retained game `.s` units and those three headers, compiled game sources
under `src/` retain exactly 10 `__asm__` constructs: six empty register-liveness barriers in
`src/RESIDENT/car/engine_curve.c` (`fixed_mul_q{12,16,8}_low32_trunc{,_shift}`) and four Scratchpad
(`0x1f800000`) `"memory"` barriers in `src/OVL0_RACE/render/race_car_geometry_sound_and_sky.c`
(`draw_sky_f3()`, `draw_sky_g3()`, `draw_sky_ft3()`, `draw_sky_gt3()`).
A small set of routines (audited below) retains explicit
`do { ... } while (0);` scheduling/allocation boundaries, `volatile` loads, `goto` layouts, or
duplicated/dead branches where every tested plainer form compiles to different bytes under GCC
2.8.1 (a negative result about what was tried, not a proof that no plainer C exists). Hardware
COP2/GTE macros (`include/gte_inline.h`), MIPS R3000A primitives (`include/psx_intrinsics.h`), and GNU
C++ 2.8.1 computed-`goto` tables have real machine semantics and are not compiler workarounds.
In addition, 8 empirically GCC 2.8.1-pinned integer-offset pointer casts
(`(T *)(offset + (unsigned int)base)` across 7 routines in 6 source files, reduced from 26 across
14 files after rewriting 18 sites in pure typed C) are retained where typed or `char *` pointer
arithmetic reverses the `addu` operand order or alters register assignment under GCC 2.8.1.

81 constructs in 56 routines: 74 whose cause is established and 7 whose cause is not.

## What the original has, and why

The original's frame keeps room for a local that no instruction touches: the source declares the local and does not use it. (1)

- `src/RESIDENT/car/resident_car_settings.c`, `car_model_post_relocation_noop`: `char buffer[16];`
  The original empty stub allocates and restores a 16-byte stack frame (addiu sp, -16; jr ra; addiu sp, 16), which GCC 2.8.1 emits only with an unused 16-byte local array.

Both arms of a test are the same statements: the compiler keeps one copy of them and the test before it. (2)

- `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `car_finish_test_success`: `if (g_race_timing_mode == RACE_TIMING_MODE_LAP_TEST) race_set_car_driving_mode(car, CAR_DRIVING_MODE_GUIDED_STOP); else race_set_car_driving_mode(car, CAR_DRIVI`
  The retail binary explicitly tests g_race_timing_mode == 5 and branches into an identical race_set_car_driving_mode(car, 5) call on both paths.
- `src/OVL2_ARCADE/car/arcade_car_info.c`, `arcade_set_car_info`: `if (hasCurve) { arcade_format_power_text(p->power_text[side], arcade_display_power(spec[0])); } else { arcade_format_power_text(p->power_text[side], arcade_disp`
  GCC 2.8.1 schedules the duplicated formatting arms independently before merging them, whereas a single call changes register allocation and stack-frame size.

A loop that runs once whose body alone compiles differently; kept because the target bytes require the loop structure, without claiming whether the original source wrote the loop explicitly or expanded a macro. (33)

- `src/OVL0_RACE/render/race_course_render.c`, `race_render_course_object_list`: `do {`; `do { ot_base = spad->view.ordering_table; tree_packet_word_or_flags = 0x09000000; tree_billboard_word = *(unsigned int *)(tree_record + 12); *(unsigned int *)pr`
  Keeping the volatile light-record load and single-iteration loop wrappers preserves saved-register priority and GTE load order under GCC 2.8.1. Removing the volatile load or unwrapping the loops alters 16 to 18 rows across all six builds.
- `src/OVL0_RACE/render/race_simulation_and_audio.c`, `race_update_car_voice_params`: `do { offset = sizeof(g_race_context.header); entries = (char *)&g_race_context + offset; ref = ((struct RaceContextPayload *)entries)->doppler_reference_speed;`
  GCC 2.8.1 uses the Doppler block's loop nesting to weight register allocation, and removing it changes saved-register assignments and instruction scheduling.
- `src/OVL0_RACE/course/track_geometry_queries.c`, `test_track_node_wall_probes`: `do { p = probes; packed_probe_start = *(unsigned int *)&p->lx0; packed_probe_end = *(unsigned int *)&p->lz1; } while (0);`
  GCC 2.8.1's loop-end scheduling dependency keeps the induction-address calculation after both packed probe loads.
- `src/OVL2_ARCADE/records/arcade_record_and_text_menus.c`, `arcade_draw_course_record_row`: `do { raw = row->alternate; } while (0);`
  GCC 2.8.1 retains both loop boundaries during instruction scheduling, preserving the alternate-flag load order and saved-register allocation before applyFontStyle.
- `src/RESIDENT/render/camera_frustum_and_matrices.c`, `ClipAndSubmitGouraudPolygon`: `do { src = buf->input; } while (0);`
  Prevents GCC from scheduling pointer arithmetic ahead of saved-register stores.
- `src/RESIDENT/render/camera_frustum_and_matrices.c`, `ComputeFrustumPointClipMasks`: `do { near_z = area->near_z; width = area->width; height = area->height; } while (0);`
  GCC 2.8.1 moves the lookahead pointer addition ahead of the three unsigned-halfword loads when the bounds-load wrapper is removed.
- `src/RESIDENT/render/camera_frustum_and_matrices.c`, `MultiplyRotationMatrices3x3`: `do {`
  GCC 2.8.1 changes the third-column load schedule and register allocation when the second COP2 rotation command loses its loop boundary.
- `src/RESIDENT/render/camera_frustum_and_matrices.c`, `matrix_set_translation_xyz`: `do { tshift += mshift; ctx->tshift = tshift; ctx->mshift = mshift; tx = ctx->transform.t[0]; } while (0);`
  Stops the compiler from hoisting the Y and Z loads above the shift-field stores.
- `src/RESIDENT/render/camera_frustum_and_matrices.c`, `processTextureRect`: `do {`; `do { cmd = 0xc0000000; } while (0);`
  GCC 2.8.1's loop-weighted allocation preserves command, DMA base, and coordinate registers across the read-command and DMA-store wrappers.
- `src/RESIDENT/render/font_and_prim_render.c`, `drawFontGlyph`: `do {`; `do { accent = (data->words + (GLYPH_WORDS - 1))[accentIndex]; } while (0);`; `do { glyph = data->glyphs + (c & 255); right = glyph->right; left = glyph->left; } while (0);`; `do { mode = 0xe1000000; mode = (mode & ~high) | high; ot = text->ot; } while (0);`; `do { p->clut = clut + tex; packetWordCount = 5; p->uv = sprite; } while (0);`; `do { p->color = color; *(unsigned long *)&p->x = packedPosition; *(unsigned long *)&p->w = packedDimensions; } while (0);`; `do { tex = text->tex.word; field = sprite >> 16; field &= 31; mask &= field; x -= mask; field <<= 1; packedPosition |= (unsigned short)(x + glyphOffsetX); high`; `do { top &= 63; top = y - top; packedPosition = (unsigned)top << 16; } while (0);`
  Single-iteration do-while(0) blocks separate glyph fetch, coordinate packing, and sprite packet writes so GCC 2.8.1 preserves register allocation and scheduling.
- `src/RESIDENT/render/font_and_prim_render.c`, `drawKernedString`: `do { nextCharacter = *string++; } while (0);`
  GCC 2.8.1 reverses the allocation priority of current and next characters without the character-fetch wrapper, exchanging $s0 and $s1.
- `src/RESIDENT/render/font_and_prim_render.c`, `getGlyphAdvance`: `do { kerningTable = text->kerning; glyphs = text->data->glyphs; } while (0);`
  GCC 2.8.1 interleaves spacing and table loads and reallocates dependent registers without the table-initialization wrapper.
- `src/RESIDENT/car/resident_car_settings.c`, `transform_packed_model_vectors_to_xy`: `do { x >>= 22; y >>= 22; } while (0);`
  GCC 2.8.1 schedules the X/Y arithmetic shifts among the lookahead load and output stores instead of after them without the shift wrapper.
- `src/RESIDENT/save/resident_replay_dir_and_media.c`, `pack_single_car_replay`: `do { p = pack_aligned_replay_data(p, (unsigned int)(sub + 256), 224); p = pack_replay_input_stream(p, (struct InputStream *)(sub + 480)); } while (0);`
  GCC 2.8.1's loop-weighted allocation changes the saved registers assigned to the replay base and subrecord.
- `src/RESIDENT/render/resident_font_and_math.c`, `cache_texture_glyph_4bpp`: `do { rowStrideBytes = stride * 8; } while (0);`
  Removing the wrapper exchanges the stride-load and table-address registers in GCC 2.8.1. Direct multiplication, shift, and loop-increment alternatives all retain 4 register renames.
- `src/RESIDENT/render/resident_font_and_math.c`, `clip_and_emit_polygon`: `do { src = buf->input; } while (0);`
  Removing the wrapper delays the $s0 save until immediately before the near-plane load.
- `src/RESIDENT/render/resident_font_and_math.c`, `matrix3x3_shift_left`: `do { *outRow = z << shift; } while (0);`
  GCC 2.8.1 schedules the source increment and independent shifts ahead of the interleaved stores without the wrappers.
- `src/RESIDENT/runtime/runtime_hooks_tail.c`, `card_find_directory_entry`: `do { entry += 32; } while (0);`
  Keeps the entry-stride increment scheduled after computing the end pointer.
- `src/RESIDENT/runtime/runtime_hooks_tail.c`, `card_register_bad_sector`: `do { entryPlusOne = entry + 1; if (entry == sector) *badSectorEntry = zero; ++badSectorEntry; if (!(entryPlusOne | (replacementIndex + 1))) { badSectorEntry[-1]`
  Removing the wrapper changes allocation priority between the replacement index and entry-plus-one temporary.
- `src/RESIDENT/runtime/runtime_hooks_tail.c`, `card_resolve_sector`: `do { ++badSectorEntry; } while (0);`
  Removing the wrapper changes register allocation and entry scheduling in GCC 2.8.1 across the bad-sector lookup loop.
- `src/RESIDENT/runtime/runtime_hooks_tail.c`, `card_validate_directory_and_rebuild_free_list`: `do { ++stateCursor; if (value == pendingState) stateCursor[-1] = chainValid; } while (0);`; `do { type = (*checkedEntry)[6]; invalidState = -1; if (!value && type != unusedEntryType) { *state = invalidState; card_clear_directory_entry(*checkedEntry); }`
  Structured loops hoist the directory limit and invalid-state constant, changing scheduling and saved-register allocation.
- `src/RESIDENT/runtime/runtime_hooks_tail.c`, `matrix3x3_shift_right`: `do { out[1] = y >> shift; } while (0);`; `do { out[2] = z >> shift; } while (0);`
  GCC 2.8.1 schedules independent shifts ahead of interleaved stores without the wrappers.

A jump the original takes where every loop and conditional tried compiles differently. (8)

- `src/OVL0_RACE/camera/input_stream.c`, `input_stream_put_run`: `goto one;`; `goto three;`; `goto two;`
  The shared big-endian varint emitter falls through three tail labels with preloaded tag bits.
- `src/OVL5_MOVIE/movie_ring.c`, `movie_ring_read_sector`: `goto done;`; `goto drop;`
  Goto drop and goto done share the single drop-flag update and struct writeback epilogue; structured drop-flag control flow grows the routine from 424 B to 436 B under GCC 2.8.1.
- `src/RESIDENT/save/resident_replay_dir_and_media.c`, `formatUnsignedNumber`: `goto check;`; `goto loop;`
  The mid-loop entry goto check reproduces the original binary's dst++ tail-check loop layout.
- `src/RESIDENT/audio/sound_driver.c`, `seq_step_tracks`: `goto done_trk;`
  Goto done_trk performs a multi-level break out of SEQ_OP_END inside switch within the track while-loop to write back trk->ptr = 0; C has no labeled break.

A statement or declaration that leaves no instruction of its own but decides which registers hold the routine's values or the order of its instructions. (15)

- `src/BOOT/boot_hardware.c`, `boot_init_tick_counter`: `volatile struct RCntReg *tickCounterRegs = PSX_ROOT_COUNTER(2);`
  PlayStation Root Counter 2 MMIO pointer requires volatile to preserve hardware store ordering.
- `src/OVL0_RACE/render/race_course_render.c`, `race_render_course_object_list`: `*(volatile unsigned int *)light_record`
  Volatile light-record load preserves register allocation and load order before the GTE transform.
- `src/OVL0_RACE/session/race_session.c`, `race_process_car_finish_time`: `if (!car1->motion.finished) is_best = 1;`
  Regional feature predicate GT2_CHECK_EMPTY_BEST_LAP gates the empty best-lap check across discs.
- `src/OVL0_RACE/menus/race_settings_menu.c`, `race_settings_update_menu`: `{ ((RaceSettingsListHeader *)g_race_settings_menu_layout)->count = count; set_short_val(&((RaceSettingsListHeader *)g_race_settings_menu_layout)->sel, ((short *`
  Compound block around the count and selection setup preserves GCC 2.8.1 register allocation and scheduling before startMenuListOpen.
- `src/OVL0_RACE/course/track_geometry_queries.c`, `find_grid_face_at_xz`: `{ i = row * 4 + cursor.index; count = grid->counts[i]; p = grid->cells[i]; end = p + count; if (!count) goto miss; { face = *p; i = x & 0xffff; next_face_slot =`
  Flattening the inner face-search scope exposes loop-weight register and schedule changes in GCC 2.8.1 across the GTE NCLIP vertex decode pipeline.
- `src/OVL1_TITLE/menu/title_save_menu.c`, `title_remaining_save_space`: `(void)&n;`
  Taking the address of n via (void)&n keeps GCC 2.8.1 local-alloc from allocating a0 instead of v0 for the loaded global.
- `src/OVL5_MOVIE/psx_movie_loop.cpp`, `movie_entry_ending`: `if (GT2_HAS_SECOND_ENDING && which == 0) {`
  Regional feature predicate GT2_HAS_SECOND_ENDING selects the secondary ending movie path on dual-ending builds.
- `src/RESIDENT/cd/inflate_tables.c`, `inflateGzipStream`: `else if (value==16) { GET(2); repeatCount=extra+3; while (repeatCount--) dynamicCodeLengths[lengthIndex++]=previousCodeLength; }`; `else if (value==17) { GET(3); repeatCount=extra+3; while (repeatCount--) dynamicCodeLengths[lengthIndex++]=0; previousCodeLength=0; }`; `else { GET(7); repeatCount=extra+11; while (repeatCount--) dynamicCodeLengths[lengthIndex++]=0; previousCodeLength=0; }`; `for (i=6;i--;) GET(8);`; `for (lengthIndex=0;lengthIndex<codeLengthCodeCount;++lengthIndex) { unsigned *codeLengthSlot = &dynamicCodeLengths[inflateCodeLengthOrder[lengthIndex]]; GET(3); *codeLengthSlot=extra; }`; `if (gzipFlags & 8) do { GET(8); } while (extra);`; `while (total--) { if (out==outputEnd) SYNC(flush); GET(8); *out++=extra; }` (2 places)
  The standard multi-statement C macro SYNC(cb) uses do-while(0), whose loop weight keeps output_end allocated in fp across the 1058-instruction inflate routine.

A test or loop the compiler removes whose presence still shapes the code around it. (6)

- `src/OVL0_RACE/ai/car_course_line_pit_and_ai.c`, `race_ai_update_driving_controls`: `if (next != -1) race_set_car_course_line(car, next);`
  Guarding the default-line assignment with if (next != -1) preserves GCC 2.8.1 register allocation and branch layout.
- `src/OVL0_RACE/render/race_simulation_and_audio.c`, `race_render_car_lod_for_view`: `if (cur < 0x30000) goto ghost_lod;`
  Asynchronous MIPS hardware division overlaps with linked-list insertion before mflo reads the quotient.
- `src/OVL2_ARCADE/records/arcade_record_and_text_menus.c`, `arcade_draw_course_record_row`: `do { alternate = raw != 0; } while (0);`
  GCC 2.8.1 retains both loop boundaries during instruction scheduling, preserving the alternate-flag load order and saved-register allocation before applyFontStyle.
- `src/OVL2_ARCADE/records/arcade_record_view.c`, `arcade_lap_record_view_get_signed_progress`: `if (frame < 0)`
  GCC 2.8.1 CSE, Flow, Combine, jump2, and DBR delete the dead conditional body while leaving an orphaned sign extension of view->frame in the beq delay slot.
- `src/OVL2_ARCADE/records/arcade_record_view.c`, `arcade_record_pair_view_get_signed_progress`: `if (frame < 0)`
  GCC 2.8.1 CSE, Flow, Combine, jump2, and DBR delete the dead conditional body while leaving an orphaned sign extension of view->frame in the beq delay slot.
- `src/OVL3_CARPREP/carprep_setup.c`, `carprep_prepare_race_setup`: `if (count <= 0) n = 6;`
  GCC 2.8.1 treats an unconditional six as a rematerializable constant, whereas the conditional assignments keep the entry count in $s6 across the loop.

A declaration nothing uses whose presence still changes how the compiler lays out the routine. (1)

- `src/RESIDENT/render/resident_font_and_math.c`, `ComputeSquareRoot`: `int scratch[2];`
  Removing the unused scratch array eliminates the eight-byte stack frame and changes early returns.

An integer-offset pointer cast indexing a typed struct or array where every typed or byte-pointer arithmetic form reverses the addition operands or changes register allocation under GCC 2.8.1. (8)

- `src/BOOT/boot_iso_path.c`, `boot_find_iso_directory_record`: `(unsigned char *)(first + (unsigned int)ctx)`
  Typed split-buffer indexing, byte-pointer addition, and inline helper parameters all reverse the register operands of the addition or change instruction scheduling across all six builds.
- `src/OVL0_RACE/camera/camera_path.c`, `camera_find_car_by_rank`: `(char *)(setup_offset + (int)entries)`
  Typed car array indexing, reversed array subscripting, and byte-pointer addition swap the two addition operands or fold the base offset differently across all six builds.
- `src/OVL0_RACE/hud/race_hud_race_display_and_sprites.c`, `race_hud_init`: `(struct RaceSimulationCarEntry *)(offset + (unsigned int)cars)`
  Typed car array indexing, reversed array subscripting, and byte-pointer addition swap the two addition operands in the address computation across all six builds.
- `src/OVL0_RACE/hud/race_hud_race_display_and_sprites.c`, `race_hud_update`: `(struct RaceSimulationCarEntry *)(offset + (unsigned int)state)`
  Typed car array indexing, reversed array subscripting, and byte-pointer addition swap the two addition operands or change offset folding across all six builds.
- `src/OVL0_RACE/physics/car_drivetrain_tires_and_sim_init.c`, `race_update_drivetrains_and_tire_forces`: `(struct DriveScratchCar *)(offset + (unsigned int)scratch)`; `(struct DriveScratchCar *)(offset + (unsigned int)work)`
  Typed scratchpad car array indexing, reversed array subscripting, and byte-pointer addition swap the two addition operands or change register assignment across all six builds.
- `src/OVL0_RACE/physics/car_update_control_and_recording.c`, `race_update_car_control_inputs`: `(unsigned char *)(offset + (unsigned int)control)`
  Typed scratchpad flag array indexing, reversed array subscripting, and byte-pointer addition swap the two addition operands in the address computation across all six builds.
- `src/RESIDENT/save/save_records_and_garage.c`, `reset_name_slots`: `(struct NameSlot *)(offset + (unsigned int)table)`
  Typed name-slot indexing, reversed array subscripting, and byte-pointer addition swap the two addition operands or alter loop strength reduction across all six builds.

## Kept with the cause not established

Each construct below is in the source because the original's bytes need it: every plainer form tried compiles differently, and why the compiler needs this one is not established. It stays as written until its cause is found. (1)

- `src/RESIDENT/boot/boot_tables.c`, at file scope: `static unsigned int boot_bss_align_pad BOOT_BSS = 0;`
  The preceding library BSS ends one word short of the race options; the linker joins units on four-byte boundaries.

An empty inline assembly barrier or tied-operand steering shim that emits no instruction of its own and exists only to constrain the compiler. (6)

- `src/RESIDENT/car/engine_curve.c`, `fixed_mul_q12_low32_trunc`: `__asm__ volatile ("" : : "r"(a), "r"(b));`
  Empty register-liveness barrier keeps a and b live across the sign-bias xor so GCC 2.8.1 allocates bias in $v1 instead of overwriting $a0.
- `src/RESIDENT/car/engine_curve.c`, `fixed_mul_q12_low32_trunc_shift`: `__asm__ volatile ("" : : "r"(a), "r"(b));`
  Empty register-liveness barrier keeps a and b live across the sign-bias xor so GCC 2.8.1 allocates bias in $v1 instead of overwriting $a0.
- `src/RESIDENT/car/engine_curve.c`, `fixed_mul_q16_low32_trunc`: `__asm__ volatile ("" : : "r"(a), "r"(b));`
  Empty register-liveness barrier keeps a and b live across the sign-bias xor so GCC 2.8.1 allocates bias in $v1 instead of overwriting $a0.
- `src/RESIDENT/car/engine_curve.c`, `fixed_mul_q16_low32_trunc_shift`: `__asm__ volatile ("" : : "r"(a), "r"(b));`
  Empty register-liveness barrier keeps a and b live across the sign-bias xor so GCC 2.8.1 allocates bias in $v1 instead of overwriting $a0.
- `src/RESIDENT/car/engine_curve.c`, `fixed_mul_q8_low32_trunc`: `__asm__ volatile ("" : : "r"(a), "r"(b));`
  Empty register-liveness barrier keeps a and b live across the sign-bias xor so GCC 2.8.1 allocates bias in $v1 instead of overwriting $a0.
- `src/RESIDENT/car/engine_curve.c`, `fixed_mul_q8_low32_trunc_shift`: `__asm__ volatile ("" : : "r"(a), "r"(b));`
  Empty register-liveness barrier keeps a and b live across the sign-bias xor so GCC 2.8.1 allocates bias in $v1 instead of overwriting $a0.
