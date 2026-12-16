# Constructs the original's bytes need

Across all 16,913 routines in Gran Turismo 2, zero `register` variable pins remain. All
compiled-unit COP2/GTE (`mfc2`/`mtc2`/`ctc2`/`cfc2`/`lwc2`/`swc2`/`c2`) operations live in
`include/gte_inline.h`, and all 24-bit GPU ordering-table tag splices (`lwl`/`swl`),
unaligned 32-bit loads/stores, asynchronous `HI`/`LO` multiply/divide ops, and `$sp` capture
live in `include/psx_intrinsics.h` (`include/psx_hw.h` holds pure MMIO register definitions with
zero inline assembly). Outside the 18 standalone `.s` units and those two inline-assembly headers,
`src/**/*.c{,pp}` retains 99 `__asm__` constructs: 47 file-scope singleton entry thunks, 45
symbol-alias declarations, 4 Scratchpad (`0x1f800000`) `"memory"` barriers, 2 `.globl`
aliases, and 1 alternate-stack `jal` in `src/RESIDENT/inflate_stream.c` ([assembly.md](assembly.md)).
A small set of routines (36 routines, 57 audited constructs below) retains explicit
`do { ... } while (0);` scheduling/allocation boundaries, `volatile` loads, `goto` layouts, or
duplicated/dead branches where every tested plainer form compiles to different bytes under GCC
2.8.1 (a negative result about what was tried, not a proof that no plainer C exists). Hardware
COP2/GTE macros (`include/gte_inline.h`), MIPS R3000A primitives (`include/psx_intrinsics.h`), and GNU
C++ 2.8.1 computed-`goto` tables have real machine semantics and are not compiler workarounds.

57 constructs in 36 routines: 57 whose cause is established and 0 whose cause is not.

## What the original has, and why

The original's frame keeps room for a local that no instruction touches: the source declares the local and does not use it. (1)

- `src/RESIDENT/resident_car_settings.c`, `car_model_post_relocation_noop`: `char buffer[16];`
  The original empty stub allocates and restores a 16-byte stack frame (addiu sp, -16; jr ra; addiu sp, 16), which GCC 2.8.1 emits only with an unused 16-byte local array.

Both arms of a test are the same statements: the compiler keeps one copy of them and the test before it. (2)

- `src/OVL0_RACE/car_update_time_step.c`, `car_finish_test_success`: `if (g_race_timing_mode == 5) race_set_car_driving_mode(car, 5); else race_set_car_driving_mode(car, 5);`
  The retail binary explicitly tests g_race_timing_mode == 5 and branches into an identical race_set_car_driving_mode(car, 5) call on both paths.
- `src/OVL2_ARCADE/arcade_car_info.c`, `arcade_set_car_info`: `if (hasCurve) { arcade_format_power_text(((struct Graph *)p)->text[side], arcade_display_power(spec[0])); } else { arcade_format_power_text(((struct Graph *)p)-`
  GCC 2.8.1 schedules the duplicated formatting arms independently before merging them, whereas a single call changes register allocation and stack-frame size.

A loop that runs once whose body alone compiles differently; kept because the target bytes require the loop structure, without claiming whether the original source wrote the loop explicitly or expanded a macro. (27)

- `src/OVL0_RACE/race_course_render.c`, `race_render_course_object_list`: `do { GTE_GET_IR1(tree_half_width_x); GTE_GET_IR2(tree_half_width_z); rotation_angle_z = pos - tree_half`; `do { ot_base = *(unsigned char **)(spad + 100); tree_packet_word_or_flags = 0x09000000; tree_billboard_word = *(unsigned int *)(tree_record + 12); *(unsigned in`; `do { unsigned int addr = (unsigned int)prim << 8; PSX_OT_GET_TAG(rotation_angle_z, ot_ptr); PSX_OT_SET_TAG(ot_ptr, addr); PSX_OT_SET_TAG(prim, rotation_angle_z); } while (0);`
  Removing the loop wrappers changes saved-register priority and load order across the geometry reads in the compiler.
- `src/OVL0_RACE/race_hooks.c`, `race_update_car_voice_params`: `do { offset = sizeof(g_race_context.header); entries = (char *)&g_race_context + offset; ref = *(int *)(entries + 23848); range = voiceView->range; ratio = 4096`
  GCC 2.8.1 uses the Doppler block's loop nesting to weight register allocation, and removing it changes saved-register assignments and instruction scheduling.
- `src/OVL0_RACE/track_geometry_queries.c`, `test_track_node_wall_probes`: `do { p = probes; packed_probe_start = *(unsigned int *)&p->lx0; packed_probe_end = *(unsigned int *)&p->lz1; } while (0);`
  GCC 2.8.1's loop-end scheduling dependency keeps the induction-address calculation after both packed probe loads.
- `src/OVL2_ARCADE/arcade_record_and_text_menus.c`, `arcade_draw_course_record_row`: `do { raw = row->alternate; } while (0);`
  GCC 2.8.1 retains both loop boundaries during instruction scheduling, preserving the alternate-flag load order and saved-register allocation before applyFontStyle.
- `src/RESIDENT/camera_frustum_and_matrices.c`, `ClipAndSubmitGouraudPolygon`: `do { src = buf->input; } while (0);`
  Prevents GCC from scheduling pointer arithmetic ahead of saved-register stores.
- `src/RESIDENT/camera_frustum_and_matrices.c`, `ComputeFrustumPointClipMasks`: `do { near_z = area->near_z; width = area->width; height = area->height; } while (0);`
  GCC 2.8.1 moves the lookahead pointer addition ahead of the three unsigned-halfword loads when the bounds-load wrapper is removed.
- `src/RESIDENT/camera_frustum_and_matrices.c`, `MultiplyRotationMatrices3x3`: `do { GTE_RTV1_B(); } while (0);`
  GCC 2.8.1 changes the third-column load schedule and register allocation when the second COP2 rotation command loses its loop boundary.
- `src/RESIDENT/camera_frustum_and_matrices.c`, `matrix_set_translation_xyz`: `do { tshift += mshift; ctx->tshift = tshift; ctx->mshift = mshift; tx = ctx->transform.t[0]; } while (0);`
  Stops the compiler from hoisting the Y and Z loads above the shift-field stores.
- `src/RESIDENT/camera_frustum_and_matrices.c`, `processTextureRect`: `do { cmd = 0xc0000000; } while (0);`; `do { dma[8] = (u_long)data; dma[9] = rem; dma[10] = control; } while (0);`
  GCC 2.8.1's loop-weighted allocation preserves command, DMA base, and coordinate registers across the read-command and DMA-store wrappers.
- `src/RESIDENT/resident_car_settings.c`, `transform_packed_model_vectors_to_xy`: `do { x >>= 22; y >>= 22; } while (0);`
  GCC 2.8.1 schedules the X/Y arithmetic shifts among the lookahead load and output stores instead of after them without the shift wrapper.
- `src/RESIDENT/resident_hooks.c`, `pack_single_car_replay`: `do { p = pack_aligned_replay_data(p, (unsigned int)(sub + 256), 224); p = pack_replay_input_stream(p, (struct InputStream *)(sub + 480)); } while (0);`
  GCC 2.8.1's loop-weighted allocation changes the saved registers assigned to the replay base and subrecord.
- `src/RESIDENT/runtime_hooks.c`, `cache_texture_glyph_4bpp`: `do { rowStrideBytes = stride * 8; } while (0);`
  Removing the wrapper exchanges the stride-load and table-address registers in GCC 2.8.1. Direct multiplication, shift, and loop-increment alternatives all retain 4 register renames.
- `src/RESIDENT/runtime_hooks.c`, `clip_and_emit_polygon`: `do { src = buf->input; } while (0);`
  Removing the wrapper delays the $s0 save until immediately before the near-plane load.
- `src/RESIDENT/runtime_hooks.c`, `matrix3x3_shift_left`: `do { out[1] = y << shift; } while (0);`; `do { out[2] = z << shift; } while (0);`
  GCC 2.8.1 schedules the source increment and independent shifts ahead of the interleaved stores without the wrappers.
- `src/RESIDENT/runtime_hooks_tail.c`, `card_find_directory_entry`: `do { entry += 32; } while (0);`
  Keeps the entry-stride increment scheduled after computing the end pointer.
- `src/RESIDENT/runtime_hooks_tail.c`, `card_register_bad_sector`: `do { entryPlusOne = entry + 1; if (entry == sector) *badSectorEntry = zero; ++badSectorEntry; if (!(entryPlusOne | (replacementIndex + 1))) { badSectorEntry[-1]`
  Removing the wrapper changes allocation priority between the replacement index and entry-plus-one temporary.
- `src/RESIDENT/runtime_hooks_tail.c`, `card_resolve_sector`: `do { ++badSectorEntry; } while (0);`
  Removing the wrapper changes register allocation and entry scheduling in GCC 2.8.1 across the bad-sector lookup loop.
- `src/RESIDENT/runtime_hooks_tail.c`, `card_validate_directory_and_rebuild_free_list`: `do { ++stateCursor; if (value == pendingState) stateCursor[-1] = chainValid; } while (0);`; `do { type = (*checkedEntry)[6]; invalidState = -1; if (!value && type != unusedEntryType) { *state = invalidState; card_clear_directory_entry(*checkedEntry); }`
  Structured loops hoist the directory limit and invalid-state constant, changing scheduling and saved-register allocation.
- `src/RESIDENT/runtime_hooks_tail.c`, `matrix3x3_shift_right`: `do { out[1] = y >> shift; } while (0);`; `do { out[2] = z >> shift; } while (0);`
  GCC 2.8.1 schedules independent shifts ahead of interleaved stores without the wrappers.
- `src/RESIDENT/font_and_prim_render.c`, `drawKernedString`: `do { nextCharacter = *string++; } while (0);`
  GCC 2.8.1 reverses the allocation priority of current and next characters without the character-fetch wrapper, exchanging $s0 and $s1.
- `src/RESIDENT/font_and_prim_render.c`, `getGlyphAdvance`: `do { kerningTable = text->kerning; glyphs = text->data->glyphs; } while (0);`
  GCC 2.8.1 interleaves spacing and table loads and reallocates dependent registers without the table-initialization wrapper.

A jump the original takes where every loop and conditional tried compiles differently. (8)

- `src/OVL0_RACE/input_stream.c`, `input_stream_put_run`: `goto one;`; `goto three;`; `goto two;`
  The shared big-endian varint emitter falls through three tail labels with preloaded tag bits.
- `src/OVL5_MOVIE/movie_ring.c`, `movie_ring_read_sector`: `goto done;`; `goto drop;`
  Goto drop and goto done share the single drop-flag update and struct writeback epilogue; structured drop-flag control flow grows the routine from 424 B to 436 B under GCC 2.8.1.
- `src/RESIDENT/resident_hooks.c`, `formatUnsignedNumber`: `goto check;`; `goto loop;`
  The mid-loop entry goto check reproduces the original binary's dst++ tail-check loop layout.
- `src/RESIDENT/sound_driver.c`, `seq_step_tracks`: `goto done_trk;`
  Goto done_trk performs a multi-level break out of SEQ_OP_END inside switch within the track while-loop to write back trk->ptr = 0; C has no labeled break.

A statement or declaration that leaves no instruction of its own but decides which registers hold the routine's values or the order of its instructions. (11)

- `src/OVL0_RACE/track_geometry_queries.c`, `find_grid_face_at_xz`: `{ i = row * 4 + cursor.index; count = grid->counts[i]; p = grid->cells[i]; end = p + count; if (!count) goto miss; { face = *p; i = x & 0xffff; next_face_slot =`
  Flattening the inner face-search scope exposes loop-weight register and schedule changes in GCC 2.8.1 across the GTE NCLIP vertex decode pipeline.
- `src/OVL1_TITLE/title_save_menu.c`, `title_remaining_save_space`: `(void)&n;`
  Taking the address of n via (void)&n keeps GCC 2.8.1 local-alloc from allocating a0 instead of v0 for the loaded global.
- `src/RESIDENT/camera_frustum_and_matrices.c`, `matrix_set_translation_xyz`: `*(volatile int *)&ctx->center_y`
  Volatile load preserves projection register allocation and load order.
- `src/RESIDENT/inflate_tables.c`, `inflateGzipStream`: `else if (value==16) { GET(2); repeatCount=extra+3; while (repeatCount--) dynamicCodeLengths[lengthIndex++]=previousCodeLength; }`; `else if (value==17) { GET(3); repeatCount=extra+3; while (repeatCount--) dynamicCodeLengths[lengthIndex++]=0; previousCodeLength=0; }`; `else { GET(7); repeatCount=extra+11; while (repeatCount--) dynamicCodeLengths[lengthIndex++]=0; previousCodeLength=0; }`; `for (i=6;i--;) GET(8);`; `for (lengthIndex=0;lengthIndex<codeLengthCodeCount;++lengthIndex) { unsigned *codeLengthSlot = &dynamicCodeLengths[inflateCodeLengthOrder[lengthIndex]]; GET(3); *codeLengthSlot=extra; }`; `if (gzipFlags & 8) do { GET(8); } while (extra);`; `while (total--) { if (out==outputEnd) SYNC(flush); GET(8); *out++=extra; }` (2 places)
  The standard multi-statement C macro SYNC(cb) uses do-while(0), whose loop weight keeps output_end allocated in fp across the 1058-instruction inflate routine.

A test or loop the compiler removes whose presence still shapes the code around it. (5)

- `src/OVL0_RACE/race_hooks.c`, `race_render_car_lod_for_view`: `if (cur < 0x30000) goto ghost_lod;`
  Asynchronous MIPS hardware division overlaps with linked-list insertion before mflo reads the quotient.
- `src/OVL2_ARCADE/arcade_record_and_text_menus.c`, `arcade_draw_course_record_row`: `do { alternate = raw != 0; } while (0);`
  GCC 2.8.1 retains both loop boundaries during instruction scheduling, preserving the alternate-flag load order and saved-register allocation before applyFontStyle.
- `src/OVL2_ARCADE/arcade_record_view.c`, `arcade_lap_record_view_get_signed_progress`: `return view->frame * 128 / ARCADE_VIEW_FRAMES;`
  GCC 2.8.1 CSE, Flow, Combine, jump2, and DBR delete the dead conditional body while leaving an orphaned sign extension of view->frame in the beq delay slot.
- `src/OVL2_ARCADE/arcade_record_view.c`, `arcade_record_pair_view_get_signed_progress`: `return view->frame * 128 / ARCADE_VIEW_FRAMES;`
  GCC 2.8.1 CSE, Flow, Combine, jump2, and DBR delete the dead conditional body while leaving an orphaned sign extension of view->frame in the beq delay slot.
- `src/OVL3_CARPREP/carprep_setup.c`, `carprep_prepare_race_setup`: `if (count <= 0) n = 6;`
  GCC 2.8.1 treats an unconditional six as a rematerializable constant, whereas the conditional assignments keep the entry count in $s6 across the loop.

A declaration nothing uses whose presence still changes how the compiler lays out the routine. (1)

- `src/RESIDENT/runtime_hooks.c`, `ComputeSquareRoot`: `int scratch[2];`
  Removing the unused scratch array eliminates the eight-byte stack frame and changes early returns.

An operation and its inverse that compute nothing, which the original's code still reflects. (1)

- `src/RESIDENT/camera_frustum_and_matrices.c`, `matrix_set_translation_xyz`: `*(volatile int *)&ctx->center_x`
  Volatile load preserves projection register allocation and load order.

A declaration or form the original's code needs: each plainer one tried compiles differently. (1)

- `src/RESIDENT/runtime_hooks_tail.c`, `card_find_directory_entry`: `if (entry[6] == 0x51 && !crt_strcmp(name, filename))`
  Explicit goto preserves the loop-exit branch layout in GCC 2.8.1.
