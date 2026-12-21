#!/bin/sh
# Standalone POSIX verification build script generated from this repository's build tables.
# Requires standard POSIX utilities and the user's original build toolchain.
# Build mode: kit-libraries (game and non-kit libraries compiled from source; kit
# libraries linked from the original SDK archives).
set -eu

TARGET='gt2'
CONFIG_DIR='config/gt2'
BUILD_MODE='kit-libraries'
PRIMARY_KIT_VAR='PSYQ_4_4'
NEEDS_DOS=0
NEEDS_DIRECT_CC=0
NEEDS_GNU_AS=1
NEEDS_EXTERNAL_TOOLS=0
PSYLINK_BUCKET_WALK=0
HAS_ASSETS=1
HAS_STATED=0
COMMONS_ORDER=''

gnu_input_lists() {
    case "$1" in
        'RESIDENT')
            printf '%s\n' 'RESIDENT/overlay_exports.obj' 'RESIDENT/crt0.obj' 'RESIDENT/resident_main.obj' 'RESIDENT/volume_directory.obj' 'RESIDENT/overlay_bss_clear.obj' 'RESIDENT/overlay_dispatch.obj' 'RESIDENT/volume_paths.obj' 'RESIDENT/save_records_and_garage.obj' 'RESIDENT/resident_car_settings.obj' 'RESIDENT/model_render_gte.obj' 'RESIDENT/model_part_render_gte.obj' 'RESIDENT/quad_strips.obj' 'RESIDENT/resident_render.obj' 'RESIDENT/vehicle_clip_render_gte.obj' 'RESIDENT/resident_hooks.obj' 'RESIDENT/event_panel.obj' 'RESIDENT/range_bar.obj' 'RESIDENT/text_draw.obj' 'RESIDENT/gradient_rect.obj' 'RESIDENT/menu_arrows_and_transitions.obj' 'RESIDENT/level_meter.obj' 'OVL2_ARCADE/arcade_ring.obj' 'RESIDENT/text_slot.obj' 'RESIDENT/menu_clamp_selection.obj' 'RESIDENT/ui_list_draw.obj' 'RESIDENT/menu_slider.obj' 'RESIDENT/slot_menu.obj' 'RESIDENT/sprite_and_input_slots.obj' 'RESIDENT/texture_loader.obj' 'RESIDENT/transition_texture.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/menu_transition_text.obj' 'RESIDENT/menu_handlers.obj' 'RESIDENT/resident_sentinel.obj' 'RESIDENT/screen_transition_modes.obj' 'RESIDENT/timed_state.obj' 'RESIDENT/curve_interp.obj' 'RESIDENT/engine_curve.obj' 'RESIDENT/packed_table.obj' 'RESIDENT/table_hook.obj' 'RESIDENT/stride_table.obj' 'RESIDENT/sound_driver.obj' 'RESIDENT/sound_tables.obj' 'RESIDENT/sound_voice_mute.obj' 'RESIDENT/voice_pan.obj' 'RESIDENT/seq_control.obj' 'RESIDENT/sound_voice_control.obj' 'RESIDENT/seq_fade.obj' 'RESIDENT/sound_voice_alloc.obj' 'RESIDENT/cd_stream_seek.obj' 'RESIDENT/sector_read.obj' 'RESIDENT/load_gtzip_tim.obj' 'RESIDENT/setjmp.obj' 'RESIDENT/matrix.obj' 'RESIDENT/camera_frustum_and_matrices.obj' 'RESIDENT/spu_dma_transfer.obj' 'RESIDENT/dma_wait.obj' 'RESIDENT/cd_position.obj' 'RESIDENT/display_hooks.obj' 'RESIDENT/cd_stream_driver.obj' 'RESIDENT/cd_get_sector.obj' 'RESIDENT/menu_clip.obj' 'RESIDENT/display_state.obj' 'RESIDENT/card_op_busy.obj' 'RESIDENT/card_sector_transfer.obj' 'RESIDENT/font_and_prim_render.obj' 'RESIDENT/draw_entry.obj' 'RESIDENT/card_events.obj' 'RESIDENT/card_vsync.obj' 'RESIDENT/texture_state.obj' 'RESIDENT/glyph_and_card_format.obj' 'RESIDENT/spu_init_hardware.obj' 'RESIDENT/spu_dma.obj' 'RESIDENT/pad_port.obj' 'RESIDENT/gpu_reset.obj' 'RESIDENT/psx_view_loop_double_buffer.obj' 'RESIDENT/packet_pool.obj' 'RESIDENT/ordering_table.obj' 'RESIDENT/ot_pool.obj' 'RESIDENT/prim_buffer.obj' 'RESIDENT/font_glyph.obj' 'RESIDENT/psx_view_loop.obj' 'RESIDENT/bgm_table.obj' 'RESIDENT/cd_stream_table.obj' 'RESIDENT/vsync_hook.obj' 'RESIDENT/gpu_vram_move.obj' 'RESIDENT/runtime_hooks.obj' 'RESIDENT/matrix_gte.obj' 'RESIDENT/runtime_hooks_tail.obj' 'RESIDENT/debug_text_and_gpu_utils.obj' 'RESIDENT/vsync_list.obj' 'RESIDENT/checksum.obj' 'RESIDENT/pad_calibrate_centered_axis.obj' 'RESIDENT/analog_levels.obj' 'RESIDENT/screen_view_loop.obj' 'RESIDENT/bcd_tables.obj' 'RESIDENT/pad_vibration.obj' 'RESIDENT/bit_mapping.obj' 'RESIDENT/random.obj' 'RESIDENT/inflate_stream.obj' 'RESIDENT/inflate_resume.obj' 'RESIDENT/lzss_decompress.obj' 'RESIDENT/inflate_tables.obj' 'RESIDENT/jis_to_shift_jis.obj' 'RESIDENT/pad_axes.obj' 'RESIDENT/runtime_dtors.obj' 'RESIDENT/runtime_ctors.obj' 'RESIDENT/rtti_cast.obj' 'RESIDENT/builtin_delete.obj' 'RESIDENT/libgcc_division.obj' 'RESIDENT/libgcc_clz.obj' 'RESIDENT/boot_tables.obj' > "$2/includes.list"
            printf '%s\n' 'lib/libpress/LIBPRESS.LIB' 'lib/card/LIBCARD.LIB' 'lib/libpad/LIBPAD.LIB' 'lib/cd/LIBCD.LIB' 'LIBSPU.LIB' 'LIBGPU.LIB' 'lib/gte/LIBGTE.LIB' 'lib/etc/LIBETC.LIB' 'lib/api/LIBAPI.LIB' 'RESIDENT/CRUNTIME.LIB' 'lib/c2/LIBC.LIB' 'LIBSND.LIB' > "$2/inclibs.list"
            ;;
        'RESIDENT_US_ARCADE')
            printf '%s\n' 'RESIDENT/overlay_exports.obj' 'RESIDENT/crt0.obj' 'RESIDENT/resident_main.obj' 'RESIDENT/volume_directory.obj' 'RESIDENT/overlay_bss_clear.obj' 'RESIDENT/overlay_dispatch.obj' 'RESIDENT/volume_paths.obj' 'RESIDENT/save_records_and_garage.obj' 'RESIDENT/resident_car_settings.obj' 'RESIDENT/model_render_gte.obj' 'RESIDENT/model_part_render_gte.obj' 'RESIDENT/quad_strips.obj' 'RESIDENT/resident_render.obj' 'RESIDENT/vehicle_clip_render_gte.obj' 'RESIDENT/resident_hooks.obj' 'RESIDENT/event_panel.obj' 'RESIDENT/range_bar.obj' 'RESIDENT/text_draw.obj' 'RESIDENT/gradient_rect.obj' 'RESIDENT/menu_arrows_and_transitions.obj' 'RESIDENT/level_meter.obj' 'OVL2_ARCADE/arcade_ring.obj' 'RESIDENT/text_slot.obj' 'RESIDENT/menu_clamp_selection.obj' 'RESIDENT/ui_list_draw.obj' 'RESIDENT/menu_slider.obj' 'RESIDENT/slot_menu.obj' 'RESIDENT/sprite_and_input_slots.obj' 'RESIDENT/texture_loader.obj' 'RESIDENT/transition_texture.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/menu_transition_text.obj' 'RESIDENT/menu_handlers.obj' 'RESIDENT/resident_sentinel.obj' 'RESIDENT/screen_transition_modes.obj' 'RESIDENT/timed_state.obj' 'RESIDENT/curve_interp.obj' 'RESIDENT/engine_curve.obj' 'RESIDENT/packed_table.obj' 'RESIDENT/table_hook.obj' 'RESIDENT/stride_table.obj' 'RESIDENT/sound_driver.obj' 'RESIDENT/sound_tables.obj' 'RESIDENT/sound_voice_mute.obj' 'RESIDENT/voice_pan.obj' 'RESIDENT/seq_control.obj' 'RESIDENT/sound_voice_control.obj' 'RESIDENT/seq_fade.obj' 'RESIDENT/sound_voice_alloc.obj' 'RESIDENT/cd_stream_seek.obj' 'RESIDENT/sector_read.obj' 'RESIDENT/load_gtzip_tim.obj' 'RESIDENT/setjmp.obj' 'RESIDENT/matrix.obj' 'RESIDENT/camera_frustum_and_matrices.obj' 'RESIDENT/spu_dma_transfer.obj' 'RESIDENT/dma_wait.obj' 'RESIDENT/cd_position.obj' 'RESIDENT/display_hooks.obj' 'RESIDENT/cd_stream_driver.obj' 'RESIDENT/cd_get_sector.obj' 'RESIDENT/menu_clip.obj' 'RESIDENT/display_state.obj' 'RESIDENT/card_op_busy.obj' 'RESIDENT/card_sector_transfer.obj' 'RESIDENT/font_and_prim_render.obj' 'RESIDENT/draw_entry.obj' 'RESIDENT/card_events.obj' 'RESIDENT/card_vsync.obj' 'RESIDENT/texture_state.obj' 'RESIDENT/glyph_and_card_format.obj' 'RESIDENT/spu_init_hardware.obj' 'RESIDENT/spu_dma.obj' 'RESIDENT/pad_port.obj' 'RESIDENT/gpu_reset.obj' 'RESIDENT/psx_view_loop_double_buffer.obj' 'RESIDENT/packet_pool.obj' 'RESIDENT/ordering_table.obj' 'RESIDENT/ot_pool.obj' 'RESIDENT/prim_buffer.obj' 'RESIDENT/font_glyph.obj' 'RESIDENT/psx_view_loop.obj' 'RESIDENT/bgm_table.obj' 'RESIDENT/cd_stream_table.obj' 'RESIDENT/vsync_hook.obj' 'RESIDENT/gpu_vram_move.obj' 'RESIDENT/runtime_hooks.obj' 'RESIDENT/matrix_gte.obj' 'RESIDENT/runtime_hooks_tail.obj' 'RESIDENT/debug_text_and_gpu_utils.obj' 'RESIDENT/vsync_list.obj' 'RESIDENT/checksum.obj' 'RESIDENT/pad_calibrate_centered_axis.obj' 'RESIDENT/analog_levels.obj' 'RESIDENT/screen_view_loop.obj' 'RESIDENT/bcd_tables.obj' 'RESIDENT/pad_vibration.obj' 'RESIDENT/bit_mapping.obj' 'RESIDENT/random.obj' 'RESIDENT/inflate_stream.obj' 'RESIDENT/inflate_resume.obj' 'RESIDENT/lzss_decompress.obj' 'RESIDENT/inflate_tables.obj' 'RESIDENT/jis_to_shift_jis.obj' 'RESIDENT/pad_axes.obj' 'RESIDENT/runtime_dtors.obj' 'RESIDENT/runtime_ctors.obj' 'RESIDENT/rtti_cast.obj' 'RESIDENT/builtin_delete.obj' 'RESIDENT/libgcc_division.obj' 'RESIDENT/libgcc_clz.obj' 'RESIDENT/boot_tables.obj' > "$2/includes.list"
            printf '%s\n' 'lib/libpress/LIBPRESS.LIB' 'lib/card/LIBCARD.LIB' 'lib/libpad/LIBPAD.LIB' 'lib/cd/LIBCD.LIB' 'LIBSPU.LIB' 'LIBGPU.LIB' 'lib/gte/LIBGTE.LIB' 'lib/etc/LIBETC.LIB' 'lib/api/LIBAPI.LIB' 'RESIDENT/CRUNTIME.LIB' 'lib/c2/LIBC.LIB' 'LIBSND.LIB' > "$2/inclibs.list"
            ;;
        'RESIDENT_JP_SIM')
            printf '%s\n' 'RESIDENT/overlay_exports.obj' 'RESIDENT/crt0.obj' 'RESIDENT/resident_main.obj' 'RESIDENT/volume_directory.obj' 'RESIDENT/overlay_bss_clear.obj' 'RESIDENT/overlay_dispatch.obj' 'RESIDENT/volume_paths.obj' 'RESIDENT/save_records_and_garage.obj' 'RESIDENT/resident_car_settings.obj' 'RESIDENT/model_render_gte.obj' 'RESIDENT/model_part_render_gte.obj' 'RESIDENT/quad_strips.obj' 'RESIDENT/resident_render.obj' 'RESIDENT/vehicle_clip_render_gte.obj' 'RESIDENT/resident_hooks.obj' 'RESIDENT/event_panel.obj' 'RESIDENT/range_bar.obj' 'RESIDENT/text_draw.obj' 'RESIDENT/gradient_rect.obj' 'RESIDENT/menu_arrows_and_transitions.obj' 'RESIDENT/level_meter.obj' 'OVL2_ARCADE/arcade_ring.obj' 'RESIDENT/text_slot.obj' 'RESIDENT/menu_clamp_selection.obj' 'RESIDENT/ui_list_draw.obj' 'RESIDENT/menu_slider.obj' 'RESIDENT/slot_menu.obj' 'RESIDENT/sprite_and_input_slots.obj' 'RESIDENT/texture_loader.obj' 'RESIDENT/transition_texture.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/menu_transition_text.obj' 'RESIDENT/menu_handlers.obj' 'RESIDENT/resident_sentinel.obj' 'RESIDENT/screen_transition_modes.obj' 'RESIDENT/timed_state.obj' 'RESIDENT/curve_interp.obj' 'RESIDENT/engine_curve.obj' 'RESIDENT/packed_table.obj' 'RESIDENT/table_hook.obj' 'RESIDENT/stride_table.obj' 'RESIDENT/sound_driver.obj' 'RESIDENT/sound_tables.obj' 'RESIDENT/sound_voice_mute.obj' 'RESIDENT/voice_pan.obj' 'RESIDENT/seq_control.obj' 'RESIDENT/sound_voice_control.obj' 'RESIDENT/seq_fade.obj' 'RESIDENT/sound_voice_alloc.obj' 'RESIDENT/cd_stream_seek.obj' 'RESIDENT/sector_read.obj' 'RESIDENT/load_gtzip_tim.obj' 'RESIDENT/setjmp.obj' 'RESIDENT/matrix.obj' 'RESIDENT/camera_frustum_and_matrices.obj' 'RESIDENT/spu_dma_transfer.obj' 'RESIDENT/dma_wait.obj' 'RESIDENT/cd_position.obj' 'RESIDENT/display_hooks.obj' 'RESIDENT/cd_stream_driver.obj' 'RESIDENT/cd_get_sector.obj' 'RESIDENT/menu_clip.obj' 'RESIDENT/display_state.obj' 'RESIDENT/card_op_busy.obj' 'RESIDENT/card_sector_transfer.obj' 'RESIDENT/font_and_prim_render.obj' 'RESIDENT/draw_entry.obj' 'RESIDENT/card_events.obj' 'RESIDENT/card_vsync.obj' 'RESIDENT/texture_state.obj' 'RESIDENT/glyph_and_card_format.obj' 'RESIDENT/spu_init_hardware.obj' 'RESIDENT/spu_dma.obj' 'RESIDENT/pad_port.obj' 'RESIDENT/gpu_reset.obj' 'RESIDENT/psx_view_loop_double_buffer.obj' 'RESIDENT/packet_pool.obj' 'RESIDENT/ordering_table.obj' 'RESIDENT/ot_pool.obj' 'RESIDENT/prim_buffer.obj' 'RESIDENT/font_glyph.obj' 'RESIDENT/psx_view_loop.obj' 'RESIDENT/bgm_table.obj' 'RESIDENT/cd_stream_table.obj' 'RESIDENT/vsync_hook.obj' 'RESIDENT/gpu_vram_move.obj' 'RESIDENT/runtime_hooks.obj' 'RESIDENT/matrix_gte.obj' 'RESIDENT/runtime_hooks_tail.obj' 'RESIDENT/debug_text_and_gpu_utils.obj' 'RESIDENT/vsync_list.obj' 'RESIDENT/checksum.obj' 'RESIDENT/pad_calibrate_centered_axis.obj' 'RESIDENT/analog_levels.obj' 'RESIDENT/screen_view_loop.obj' 'RESIDENT/bcd_tables.obj' 'RESIDENT/pad_vibration.obj' 'RESIDENT/bit_mapping.obj' 'RESIDENT/random.obj' 'RESIDENT/inflate_stream.obj' 'RESIDENT/inflate_resume.obj' 'RESIDENT/lzss_decompress.obj' 'RESIDENT/inflate_tables.obj' 'RESIDENT/jis_to_shift_jis.obj' 'RESIDENT/pad_axes.obj' 'RESIDENT/runtime_dtors.obj' 'RESIDENT/runtime_ctors.obj' 'RESIDENT/rtti_cast.obj' 'RESIDENT/builtin_delete.obj' 'RESIDENT/libgcc_division.obj' 'RESIDENT/libgcc_clz.obj' 'RESIDENT/boot_tables.obj' > "$2/includes.list"
            printf '%s\n' 'lib/libpress/LIBPRESS.LIB' 'lib/card/LIBCARD.LIB' 'lib/libpad/LIBPAD.LIB' 'lib/cd/LIBCD.LIB' 'LIBSPU.LIB' 'LIBGPU.LIB' 'lib/gte/LIBGTE.LIB' 'lib/etc/LIBETC.LIB' 'lib/api/LIBAPI.LIB' 'RESIDENT/CRUNTIME.LIB' 'lib/c2/LIBC.LIB' 'LIBSND.LIB' > "$2/inclibs.list"
            ;;
        'RESIDENT_JP_ARCADE')
            printf '%s\n' 'RESIDENT/overlay_exports.obj' 'RESIDENT/crt0.obj' 'RESIDENT/resident_main.obj' 'RESIDENT/volume_directory.obj' 'RESIDENT/overlay_bss_clear.obj' 'RESIDENT/overlay_dispatch.obj' 'RESIDENT/volume_paths.obj' 'RESIDENT/save_records_and_garage.obj' 'RESIDENT/resident_car_settings.obj' 'RESIDENT/model_render_gte.obj' 'RESIDENT/model_part_render_gte.obj' 'RESIDENT/quad_strips.obj' 'RESIDENT/resident_render.obj' 'RESIDENT/vehicle_clip_render_gte.obj' 'RESIDENT/resident_hooks.obj' 'RESIDENT/event_panel.obj' 'RESIDENT/range_bar.obj' 'RESIDENT/text_draw.obj' 'RESIDENT/gradient_rect.obj' 'RESIDENT/menu_arrows_and_transitions.obj' 'RESIDENT/level_meter.obj' 'OVL2_ARCADE/arcade_ring.obj' 'RESIDENT/text_slot.obj' 'RESIDENT/menu_clamp_selection.obj' 'RESIDENT/ui_list_draw.obj' 'RESIDENT/menu_slider.obj' 'RESIDENT/slot_menu.obj' 'RESIDENT/sprite_and_input_slots.obj' 'RESIDENT/texture_loader.obj' 'RESIDENT/transition_texture.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/menu_transition_text.obj' 'RESIDENT/menu_handlers.obj' 'RESIDENT/resident_sentinel.obj' 'RESIDENT/screen_transition_modes.obj' 'RESIDENT/timed_state.obj' 'RESIDENT/curve_interp.obj' 'RESIDENT/engine_curve.obj' 'RESIDENT/packed_table.obj' 'RESIDENT/table_hook.obj' 'RESIDENT/stride_table.obj' 'RESIDENT/sound_driver.obj' 'RESIDENT/sound_tables.obj' 'RESIDENT/sound_voice_mute.obj' 'RESIDENT/voice_pan.obj' 'RESIDENT/seq_control.obj' 'RESIDENT/sound_voice_control.obj' 'RESIDENT/seq_fade.obj' 'RESIDENT/sound_voice_alloc.obj' 'RESIDENT/cd_stream_seek.obj' 'RESIDENT/sector_read.obj' 'RESIDENT/load_gtzip_tim.obj' 'RESIDENT/setjmp.obj' 'RESIDENT/matrix.obj' 'RESIDENT/camera_frustum_and_matrices.obj' 'RESIDENT/spu_dma_transfer.obj' 'RESIDENT/dma_wait.obj' 'RESIDENT/cd_position.obj' 'RESIDENT/display_hooks.obj' 'RESIDENT/cd_stream_driver.obj' 'RESIDENT/cd_get_sector.obj' 'RESIDENT/menu_clip.obj' 'RESIDENT/display_state.obj' 'RESIDENT/card_op_busy.obj' 'RESIDENT/card_sector_transfer.obj' 'RESIDENT/font_and_prim_render.obj' 'RESIDENT/draw_entry.obj' 'RESIDENT/card_events.obj' 'RESIDENT/card_vsync.obj' 'RESIDENT/texture_state.obj' 'RESIDENT/glyph_and_card_format.obj' 'RESIDENT/spu_init_hardware.obj' 'RESIDENT/spu_dma.obj' 'RESIDENT/pad_port.obj' 'RESIDENT/gpu_reset.obj' 'RESIDENT/psx_view_loop_double_buffer.obj' 'RESIDENT/packet_pool.obj' 'RESIDENT/ordering_table.obj' 'RESIDENT/ot_pool.obj' 'RESIDENT/prim_buffer.obj' 'RESIDENT/font_glyph.obj' 'RESIDENT/psx_view_loop.obj' 'RESIDENT/bgm_table.obj' 'RESIDENT/cd_stream_table.obj' 'RESIDENT/vsync_hook.obj' 'RESIDENT/gpu_vram_move.obj' 'RESIDENT/runtime_hooks.obj' 'RESIDENT/matrix_gte.obj' 'RESIDENT/runtime_hooks_tail.obj' 'RESIDENT/debug_text_and_gpu_utils.obj' 'RESIDENT/vsync_list.obj' 'RESIDENT/checksum.obj' 'RESIDENT/pad_calibrate_centered_axis.obj' 'RESIDENT/analog_levels.obj' 'RESIDENT/screen_view_loop.obj' 'RESIDENT/bcd_tables.obj' 'RESIDENT/pad_vibration.obj' 'RESIDENT/bit_mapping.obj' 'RESIDENT/random.obj' 'RESIDENT/inflate_stream.obj' 'RESIDENT/inflate_resume.obj' 'RESIDENT/lzss_decompress.obj' 'RESIDENT/inflate_tables.obj' 'RESIDENT/jis_to_shift_jis.obj' 'RESIDENT/pad_axes.obj' 'RESIDENT/runtime_dtors.obj' 'RESIDENT/runtime_ctors.obj' 'RESIDENT/rtti_cast.obj' 'RESIDENT/builtin_delete.obj' 'RESIDENT/libgcc_division.obj' 'RESIDENT/libgcc_clz.obj' 'RESIDENT/boot_tables.obj' > "$2/includes.list"
            printf '%s\n' 'lib/libpress/LIBPRESS.LIB' 'lib/card/LIBCARD.LIB' 'lib/libpad/LIBPAD.LIB' 'lib/cd/LIBCD.LIB' 'LIBSPU.LIB' 'LIBGPU.LIB' 'lib/gte/LIBGTE.LIB' 'lib/etc/LIBETC.LIB' 'lib/api/LIBAPI.LIB' 'RESIDENT/CRUNTIME.LIB' 'lib/c2/LIBC.LIB' 'LIBSND.LIB' > "$2/inclibs.list"
            ;;
        'RESIDENT_EU_SIM')
            printf '%s\n' 'RESIDENT/overlay_exports.obj' 'RESIDENT/crt0.obj' 'RESIDENT/resident_main.obj' 'RESIDENT/volume_directory.obj' 'RESIDENT/overlay_bss_clear.obj' 'RESIDENT/overlay_dispatch.obj' 'RESIDENT/volume_paths.obj' 'RESIDENT/save_records_and_garage.obj' 'RESIDENT/resident_car_settings.obj' 'RESIDENT/model_render_gte.obj' 'RESIDENT/model_part_render_gte.obj' 'RESIDENT/quad_strips.obj' 'RESIDENT/resident_render.obj' 'RESIDENT/vehicle_clip_render_gte.obj' 'RESIDENT/resident_hooks.obj' 'RESIDENT/event_panel.obj' 'RESIDENT/range_bar.obj' 'RESIDENT/text_draw.obj' 'RESIDENT/gradient_rect.obj' 'RESIDENT/menu_arrows_and_transitions.obj' 'RESIDENT/level_meter.obj' 'OVL2_ARCADE/arcade_ring.obj' 'RESIDENT/text_slot.obj' 'RESIDENT/menu_clamp_selection.obj' 'RESIDENT/ui_list_draw.obj' 'RESIDENT/menu_slider.obj' 'RESIDENT/slot_menu.obj' 'RESIDENT/sprite_and_input_slots.obj' 'RESIDENT/texture_loader.obj' 'RESIDENT/transition_texture.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/menu_transition_text.obj' 'RESIDENT/menu_handlers.obj' 'RESIDENT/resident_sentinel.obj' 'RESIDENT/screen_transition_modes.obj' 'RESIDENT/timed_state.obj' 'RESIDENT/curve_interp.obj' 'RESIDENT/engine_curve.obj' 'RESIDENT/packed_table.obj' 'RESIDENT/table_hook.obj' 'RESIDENT/stride_table.obj' 'RESIDENT/sound_driver.obj' 'RESIDENT/sound_tables.obj' 'RESIDENT/sound_voice_mute.obj' 'RESIDENT/voice_pan.obj' 'RESIDENT/seq_control.obj' 'RESIDENT/sound_voice_control.obj' 'RESIDENT/seq_fade.obj' 'RESIDENT/sound_voice_alloc.obj' 'RESIDENT/cd_stream_seek.obj' 'RESIDENT/sector_read.obj' 'RESIDENT/load_gtzip_tim.obj' 'RESIDENT/setjmp.obj' 'RESIDENT/matrix.obj' 'RESIDENT/camera_frustum_and_matrices.obj' 'RESIDENT/spu_dma_transfer.obj' 'RESIDENT/dma_wait.obj' 'RESIDENT/cd_position.obj' 'RESIDENT/display_hooks.obj' 'RESIDENT/cd_stream_driver.obj' 'RESIDENT/cd_get_sector.obj' 'RESIDENT/menu_clip.obj' 'RESIDENT/display_state.obj' 'RESIDENT/card_op_busy.obj' 'RESIDENT/card_sector_transfer.obj' 'RESIDENT/font_and_prim_render.obj' 'RESIDENT/draw_entry.obj' 'RESIDENT/card_events.obj' 'RESIDENT/card_vsync.obj' 'RESIDENT/texture_state.obj' 'RESIDENT/glyph_and_card_format.obj' 'RESIDENT/spu_init_hardware.obj' 'RESIDENT/spu_dma.obj' 'RESIDENT/pad_port.obj' 'RESIDENT/gpu_reset.obj' 'RESIDENT/psx_view_loop_double_buffer.obj' 'RESIDENT/packet_pool.obj' 'RESIDENT/ordering_table.obj' 'RESIDENT/ot_pool.obj' 'RESIDENT/prim_buffer.obj' 'RESIDENT/font_glyph.obj' 'RESIDENT/psx_view_loop.obj' 'RESIDENT/bgm_table.obj' 'RESIDENT/cd_stream_table.obj' 'RESIDENT/vsync_hook.obj' 'RESIDENT/gpu_vram_move.obj' 'RESIDENT/runtime_hooks.obj' 'RESIDENT/matrix_gte.obj' 'RESIDENT/runtime_hooks_tail.obj' 'RESIDENT/debug_text_and_gpu_utils.obj' 'RESIDENT/vsync_list.obj' 'RESIDENT/checksum.obj' 'RESIDENT/pad_calibrate_centered_axis.obj' 'RESIDENT/analog_levels.obj' 'RESIDENT/screen_view_loop.obj' 'RESIDENT/bcd_tables.obj' 'RESIDENT/pad_vibration.obj' 'RESIDENT/bit_mapping.obj' 'RESIDENT/random.obj' 'RESIDENT/inflate_stream.obj' 'RESIDENT/inflate_resume.obj' 'RESIDENT/lzss_decompress.obj' 'RESIDENT/inflate_tables.obj' 'RESIDENT/jis_to_shift_jis.obj' 'RESIDENT/pad_axes.obj' 'RESIDENT/runtime_dtors.obj' 'RESIDENT/runtime_ctors.obj' 'RESIDENT/rtti_cast.obj' 'RESIDENT/builtin_delete.obj' 'RESIDENT/libgcc_division.obj' 'RESIDENT/libgcc_clz.obj' 'RESIDENT/boot_tables.obj' > "$2/includes.list"
            printf '%s\n' 'lib/libpress/LIBPRESS.LIB' 'lib/card/LIBCARD.LIB' 'lib/libpad/LIBPAD.LIB' 'lib/cd/LIBCD.LIB' 'LIBSPU.LIB' 'LIBGPU.LIB' 'lib/gte/LIBGTE.LIB' 'lib/etc/LIBETC.LIB' 'lib/api/LIBAPI.LIB' 'RESIDENT/CRUNTIME.LIB' 'lib/c2/LIBC.LIB' 'LIBSND.LIB' > "$2/inclibs.list"
            ;;
        'RESIDENT_EU_ARCADE')
            printf '%s\n' 'RESIDENT/overlay_exports.obj' 'RESIDENT/crt0.obj' 'RESIDENT/resident_main.obj' 'RESIDENT/volume_directory.obj' 'RESIDENT/overlay_bss_clear.obj' 'RESIDENT/overlay_dispatch.obj' 'RESIDENT/volume_paths.obj' 'RESIDENT/save_records_and_garage.obj' 'RESIDENT/resident_car_settings.obj' 'RESIDENT/model_render_gte.obj' 'RESIDENT/model_part_render_gte.obj' 'RESIDENT/quad_strips.obj' 'RESIDENT/resident_render.obj' 'RESIDENT/vehicle_clip_render_gte.obj' 'RESIDENT/resident_hooks.obj' 'RESIDENT/event_panel.obj' 'RESIDENT/range_bar.obj' 'RESIDENT/text_draw.obj' 'RESIDENT/gradient_rect.obj' 'RESIDENT/menu_arrows_and_transitions.obj' 'RESIDENT/level_meter.obj' 'OVL2_ARCADE/arcade_ring.obj' 'RESIDENT/text_slot.obj' 'RESIDENT/menu_clamp_selection.obj' 'RESIDENT/ui_list_draw.obj' 'RESIDENT/menu_slider.obj' 'RESIDENT/slot_menu.obj' 'RESIDENT/sprite_and_input_slots.obj' 'RESIDENT/texture_loader.obj' 'RESIDENT/transition_texture.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/menu_transition_text.obj' 'RESIDENT/menu_handlers.obj' 'RESIDENT/resident_sentinel.obj' 'RESIDENT/screen_transition_modes.obj' 'RESIDENT/timed_state.obj' 'RESIDENT/curve_interp.obj' 'RESIDENT/engine_curve.obj' 'RESIDENT/packed_table.obj' 'RESIDENT/table_hook.obj' 'RESIDENT/stride_table.obj' 'RESIDENT/sound_driver.obj' 'RESIDENT/sound_tables.obj' 'RESIDENT/sound_voice_mute.obj' 'RESIDENT/voice_pan.obj' 'RESIDENT/seq_control.obj' 'RESIDENT/sound_voice_control.obj' 'RESIDENT/seq_fade.obj' 'RESIDENT/sound_voice_alloc.obj' 'RESIDENT/cd_stream_seek.obj' 'RESIDENT/sector_read.obj' 'RESIDENT/load_gtzip_tim.obj' 'RESIDENT/setjmp.obj' 'RESIDENT/matrix.obj' 'RESIDENT/camera_frustum_and_matrices.obj' 'RESIDENT/spu_dma_transfer.obj' 'RESIDENT/dma_wait.obj' 'RESIDENT/cd_position.obj' 'RESIDENT/display_hooks.obj' 'RESIDENT/cd_stream_driver.obj' 'RESIDENT/cd_get_sector.obj' 'RESIDENT/menu_clip.obj' 'RESIDENT/display_state.obj' 'RESIDENT/card_op_busy.obj' 'RESIDENT/card_sector_transfer.obj' 'RESIDENT/font_and_prim_render.obj' 'RESIDENT/draw_entry.obj' 'RESIDENT/card_events.obj' 'RESIDENT/card_vsync.obj' 'RESIDENT/texture_state.obj' 'RESIDENT/glyph_and_card_format.obj' 'RESIDENT/spu_init_hardware.obj' 'RESIDENT/spu_dma.obj' 'RESIDENT/pad_port.obj' 'RESIDENT/gpu_reset.obj' 'RESIDENT/psx_view_loop_double_buffer.obj' 'RESIDENT/packet_pool.obj' 'RESIDENT/ordering_table.obj' 'RESIDENT/ot_pool.obj' 'RESIDENT/prim_buffer.obj' 'RESIDENT/font_glyph.obj' 'RESIDENT/psx_view_loop.obj' 'RESIDENT/bgm_table.obj' 'RESIDENT/cd_stream_table.obj' 'RESIDENT/vsync_hook.obj' 'RESIDENT/gpu_vram_move.obj' 'RESIDENT/runtime_hooks.obj' 'RESIDENT/matrix_gte.obj' 'RESIDENT/runtime_hooks_tail.obj' 'RESIDENT/debug_text_and_gpu_utils.obj' 'RESIDENT/vsync_list.obj' 'RESIDENT/checksum.obj' 'RESIDENT/pad_calibrate_centered_axis.obj' 'RESIDENT/analog_levels.obj' 'RESIDENT/screen_view_loop.obj' 'RESIDENT/bcd_tables.obj' 'RESIDENT/pad_vibration.obj' 'RESIDENT/bit_mapping.obj' 'RESIDENT/random.obj' 'RESIDENT/inflate_stream.obj' 'RESIDENT/inflate_resume.obj' 'RESIDENT/lzss_decompress.obj' 'RESIDENT/inflate_tables.obj' 'RESIDENT/jis_to_shift_jis.obj' 'RESIDENT/pad_axes.obj' 'RESIDENT/runtime_dtors.obj' 'RESIDENT/runtime_ctors.obj' 'RESIDENT/rtti_cast.obj' 'RESIDENT/builtin_delete.obj' 'RESIDENT/libgcc_division.obj' 'RESIDENT/libgcc_clz.obj' 'RESIDENT/boot_tables.obj' > "$2/includes.list"
            printf '%s\n' 'lib/libpress/LIBPRESS.LIB' 'lib/card/LIBCARD.LIB' 'lib/libpad/LIBPAD.LIB' 'lib/cd/LIBCD.LIB' 'LIBSPU.LIB' 'LIBGPU.LIB' 'lib/gte/LIBGTE.LIB' 'lib/etc/LIBETC.LIB' 'lib/api/LIBAPI.LIB' 'RESIDENT/CRUNTIME.LIB' 'lib/c2/LIBC.LIB' 'LIBSND.LIB' > "$2/inclibs.list"
            ;;
        'OVL0_RACE')
            printf '%s\n' 'OVL0_RACE/camera_presets.obj' 'OVL0_RACE/camera_path.obj' 'OVL0_RACE/race_development.obj' 'OVL0_RACE/race_session.obj' 'OVL0_RACE/car_pose.obj' 'OVL0_RACE/race_timing.obj' 'OVL0_RACE/race_input_control.obj' 'OVL0_RACE/race_hooks.obj' 'OVL0_RACE/race_menu_loop.obj' 'OVL0_RACE/input_stream.obj' 'OVL0_RACE/race_draw_timer.obj' 'OVL0_RACE/arcade_race_loop.obj' 'OVL0_RACE/gran_turismo_race_loop.obj' 'OVL0_RACE/race_car_geometry_sound_and_sky.obj' 'OVL0_RACE/race_render_unclipped_object_part.obj' 'OVL0_RACE/race_render_clipped_object_part.obj' 'OVL0_RACE/race_course_render.obj' 'OVL0_RACE/race_render_unclipped_sector_part.obj' 'OVL0_RACE/race_render_clipped_sector_part.obj' 'OVL0_RACE/race_state_hooks.obj' 'OVL0_RACE/race_course_pack.obj' 'OVL0_RACE/race_block_result.obj' 'OVL0_RACE/race_texture_load.obj' 'OVL0_RACE/track_geometry_queries.obj' 'OVL0_RACE/race_view_setup.obj' 'OVL0_RACE/race_pause_menu.obj' 'OVL0_RACE/race_hud.obj' 'OVL0_RACE/car_control.obj' 'OVL0_RACE/race_car_performance.obj' 'OVL0_RACE/car_spec_and_init.obj' 'OVL0_RACE/car_proximity_and_wall_collision.obj' 'OVL0_RACE/car_transmission_and_engine.obj' 'OVL0_RACE/car_course_line_pit_and_ai.obj' 'OVL0_RACE/course_line_surface_and_placement.obj' 'OVL0_RACE/car_drivetrain_tires_and_sim_init.obj' 'OVL0_RACE/race_clock_and_sector_timing.obj' 'OVL0_RACE/car_update_time_step.obj' 'OVL0_RACE/race_progress.obj' 'OVL0_RACE/car_suspension_and_gears.obj' 'OVL0_RACE/angle_wrap.obj' 'OVL0_RACE/car_wheel_update.obj' 'OVL0_RACE/car_wheel_update_dispatch.obj' 'OVL0_RACE/quick_menu.obj' 'OVL0_RACE/race_request.obj' 'OVL0_RACE/quick_menu_stack.obj' 'OVL0_RACE/race_request_and_result_widgets.obj' 'OVL0_RACE/arcade_result_page.obj' 'OVL0_RACE/arcade_time_trial_pages.obj' 'OVL0_RACE/race_license_ui_and_result_transition.obj' 'OVL0_RACE/license_prefixes.obj' 'OVL0_RACE/race_retry_page.obj' 'OVL0_RACE/race_license_pages.obj' 'OVL0_RACE/race_message_pages.obj' 'OVL0_RACE/race_results_pages.obj' 'OVL0_RACE/race_settings_and_setup_menus.obj' 'OVL0_RACE/race_post_race_retry_and_prize_pages.obj' 'OVL0_RACE/race_results.obj' 'OVL0_RACE/race_settings.obj' 'OVL0_RACE/race_page_text.obj' 'OVL0_RACE/race_page_hooks.obj' 'OVL0_RACE/race_tail_hooks.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL0_RACE_US_ARCADE')
            printf '%s\n' 'OVL0_RACE/camera_presets.obj' 'OVL0_RACE/camera_path.obj' 'OVL0_RACE/race_development.obj' 'OVL0_RACE/race_session.obj' 'OVL0_RACE/car_pose.obj' 'OVL0_RACE/race_timing.obj' 'OVL0_RACE/race_input_control.obj' 'OVL0_RACE/race_hooks.obj' 'OVL0_RACE/race_menu_loop.obj' 'OVL0_RACE/input_stream.obj' 'OVL0_RACE/race_draw_timer.obj' 'OVL0_RACE/arcade_race_loop.obj' 'OVL0_RACE/gran_turismo_race_loop.obj' 'OVL0_RACE/race_car_geometry_sound_and_sky.obj' 'OVL0_RACE/race_render_unclipped_object_part.obj' 'OVL0_RACE/race_render_clipped_object_part.obj' 'OVL0_RACE/race_course_render.obj' 'OVL0_RACE/race_render_unclipped_sector_part.obj' 'OVL0_RACE/race_render_clipped_sector_part.obj' 'OVL0_RACE/race_state_hooks.obj' 'OVL0_RACE/race_course_pack.obj' 'OVL0_RACE/race_block_result.obj' 'OVL0_RACE/race_texture_load.obj' 'OVL0_RACE/track_geometry_queries.obj' 'OVL0_RACE/race_view_setup.obj' 'OVL0_RACE/race_pause_menu.obj' 'OVL0_RACE/race_hud.obj' 'OVL0_RACE/car_control.obj' 'OVL0_RACE/race_car_performance.obj' 'OVL0_RACE/car_spec_and_init.obj' 'OVL0_RACE/car_proximity_and_wall_collision.obj' 'OVL0_RACE/car_transmission_and_engine.obj' 'OVL0_RACE/car_course_line_pit_and_ai.obj' 'OVL0_RACE/course_line_surface_and_placement.obj' 'OVL0_RACE/car_drivetrain_tires_and_sim_init.obj' 'OVL0_RACE/race_clock_and_sector_timing.obj' 'OVL0_RACE/car_update_time_step.obj' 'OVL0_RACE/race_progress.obj' 'OVL0_RACE/car_suspension_and_gears.obj' 'OVL0_RACE/angle_wrap.obj' 'OVL0_RACE/car_wheel_update.obj' 'OVL0_RACE/car_wheel_update_dispatch.obj' 'OVL0_RACE/quick_menu.obj' 'OVL0_RACE/race_request.obj' 'OVL0_RACE/quick_menu_stack.obj' 'OVL0_RACE/race_request_and_result_widgets.obj' 'OVL0_RACE/arcade_result_page.obj' 'OVL0_RACE/arcade_time_trial_pages.obj' 'OVL0_RACE/race_license_ui_and_result_transition.obj' 'OVL0_RACE/license_prefixes.obj' 'OVL0_RACE/race_retry_page.obj' 'OVL0_RACE/race_license_pages.obj' 'OVL0_RACE/race_message_pages.obj' 'OVL0_RACE/race_results_pages.obj' 'OVL0_RACE/race_settings_and_setup_menus.obj' 'OVL0_RACE/race_post_race_retry_and_prize_pages.obj' 'OVL0_RACE/race_results.obj' 'OVL0_RACE/race_settings.obj' 'OVL0_RACE/race_page_text.obj' 'OVL0_RACE/race_page_hooks.obj' 'OVL0_RACE/race_tail_hooks.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL0_RACE_JP_SIM')
            printf '%s\n' 'OVL0_RACE/camera_presets.obj' 'OVL0_RACE/camera_path.obj' 'OVL0_RACE/race_development.obj' 'OVL0_RACE/race_session.obj' 'OVL0_RACE/car_pose.obj' 'OVL0_RACE/race_timing.obj' 'OVL0_RACE/race_input_control.obj' 'OVL0_RACE/race_hooks.obj' 'OVL0_RACE/race_menu_loop.obj' 'OVL0_RACE/input_stream.obj' 'OVL0_RACE/race_draw_timer.obj' 'OVL0_RACE/arcade_race_loop.obj' 'OVL0_RACE/gran_turismo_race_loop.obj' 'OVL0_RACE/race_car_geometry_sound_and_sky.obj' 'OVL0_RACE/race_render_unclipped_object_part.obj' 'OVL0_RACE/race_render_clipped_object_part.obj' 'OVL0_RACE/race_course_render.obj' 'OVL0_RACE/race_render_unclipped_sector_part.obj' 'OVL0_RACE/race_render_clipped_sector_part.obj' 'OVL0_RACE/race_state_hooks.obj' 'OVL0_RACE/race_course_pack.obj' 'OVL0_RACE/race_block_result.obj' 'OVL0_RACE/race_texture_load.obj' 'OVL0_RACE/track_geometry_queries.obj' 'OVL0_RACE/race_view_setup.obj' 'OVL0_RACE/race_pause_menu.obj' 'OVL0_RACE/race_hud.obj' 'OVL0_RACE/car_control.obj' 'OVL0_RACE/race_car_performance.obj' 'OVL0_RACE/car_spec_and_init.obj' 'OVL0_RACE/car_proximity_and_wall_collision.obj' 'OVL0_RACE/car_transmission_and_engine.obj' 'OVL0_RACE/car_course_line_pit_and_ai.obj' 'OVL0_RACE/course_line_surface_and_placement.obj' 'OVL0_RACE/car_drivetrain_tires_and_sim_init.obj' 'OVL0_RACE/race_clock_and_sector_timing.obj' 'OVL0_RACE/car_update_time_step.obj' 'OVL0_RACE/race_progress.obj' 'OVL0_RACE/car_suspension_and_gears.obj' 'OVL0_RACE/angle_wrap.obj' 'OVL0_RACE/car_wheel_update.obj' 'OVL0_RACE/car_wheel_update_dispatch.obj' 'OVL0_RACE/quick_menu.obj' 'OVL0_RACE/race_request.obj' 'OVL0_RACE/quick_menu_stack.obj' 'OVL0_RACE/race_request_and_result_widgets.obj' 'OVL0_RACE/arcade_result_page.obj' 'OVL0_RACE/arcade_time_trial_pages.obj' 'OVL0_RACE/race_license_ui_and_result_transition.obj' 'OVL0_RACE/license_prefixes.obj' 'OVL0_RACE/race_retry_page.obj' 'OVL0_RACE/race_license_pages.obj' 'OVL0_RACE/race_message_pages.obj' 'OVL0_RACE/race_results_pages.obj' 'OVL0_RACE/race_settings_and_setup_menus.obj' 'OVL0_RACE/race_post_race_retry_and_prize_pages.obj' 'OVL0_RACE/race_results.obj' 'OVL0_RACE/race_settings.obj' 'OVL0_RACE/race_page_text.obj' 'OVL0_RACE/race_page_hooks.obj' 'OVL0_RACE/race_tail_hooks.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL0_RACE_JP_ARCADE')
            printf '%s\n' 'OVL0_RACE/camera_presets.obj' 'OVL0_RACE/camera_path.obj' 'OVL0_RACE/race_development.obj' 'OVL0_RACE/race_session.obj' 'OVL0_RACE/car_pose.obj' 'OVL0_RACE/race_timing.obj' 'OVL0_RACE/race_input_control.obj' 'OVL0_RACE/race_hooks.obj' 'OVL0_RACE/race_menu_loop.obj' 'OVL0_RACE/input_stream.obj' 'OVL0_RACE/race_draw_timer.obj' 'OVL0_RACE/arcade_race_loop.obj' 'OVL0_RACE/gran_turismo_race_loop.obj' 'OVL0_RACE/race_car_geometry_sound_and_sky.obj' 'OVL0_RACE/race_render_unclipped_object_part.obj' 'OVL0_RACE/race_render_clipped_object_part.obj' 'OVL0_RACE/race_course_render.obj' 'OVL0_RACE/race_render_unclipped_sector_part.obj' 'OVL0_RACE/race_render_clipped_sector_part.obj' 'OVL0_RACE/race_state_hooks.obj' 'OVL0_RACE/race_course_pack.obj' 'OVL0_RACE/race_block_result.obj' 'OVL0_RACE/race_texture_load.obj' 'OVL0_RACE/track_geometry_queries.obj' 'OVL0_RACE/race_view_setup.obj' 'OVL0_RACE/race_pause_menu.obj' 'OVL0_RACE/race_hud.obj' 'OVL0_RACE/car_control.obj' 'OVL0_RACE/race_car_performance.obj' 'OVL0_RACE/car_spec_and_init.obj' 'OVL0_RACE/car_proximity_and_wall_collision.obj' 'OVL0_RACE/car_transmission_and_engine.obj' 'OVL0_RACE/car_course_line_pit_and_ai.obj' 'OVL0_RACE/course_line_surface_and_placement.obj' 'OVL0_RACE/car_drivetrain_tires_and_sim_init.obj' 'OVL0_RACE/race_clock_and_sector_timing.obj' 'OVL0_RACE/car_update_time_step.obj' 'OVL0_RACE/race_progress.obj' 'OVL0_RACE/car_suspension_and_gears.obj' 'OVL0_RACE/angle_wrap.obj' 'OVL0_RACE/car_wheel_update.obj' 'OVL0_RACE/car_wheel_update_dispatch.obj' 'OVL0_RACE/quick_menu.obj' 'OVL0_RACE/race_request.obj' 'OVL0_RACE/quick_menu_stack.obj' 'OVL0_RACE/race_request_and_result_widgets.obj' 'OVL0_RACE/arcade_result_page.obj' 'OVL0_RACE/arcade_time_trial_pages.obj' 'OVL0_RACE/race_license_ui_and_result_transition.obj' 'OVL0_RACE/license_prefixes.obj' 'OVL0_RACE/race_retry_page.obj' 'OVL0_RACE/race_license_pages.obj' 'OVL0_RACE/race_message_pages.obj' 'OVL0_RACE/race_results_pages.obj' 'OVL0_RACE/race_settings_and_setup_menus.obj' 'OVL0_RACE/race_post_race_retry_and_prize_pages.obj' 'OVL0_RACE/race_results.obj' 'OVL0_RACE/race_settings.obj' 'OVL0_RACE/race_page_text.obj' 'OVL0_RACE/race_page_hooks.obj' 'OVL0_RACE/race_tail_hooks.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL0_RACE_EU_SIM')
            printf '%s\n' 'OVL0_RACE/camera_presets.obj' 'OVL0_RACE/camera_path.obj' 'OVL0_RACE/race_development.obj' 'OVL0_RACE/race_session.obj' 'OVL0_RACE/car_pose.obj' 'OVL0_RACE/race_timing.obj' 'OVL0_RACE/race_input_control.obj' 'OVL0_RACE/race_hooks.obj' 'OVL0_RACE/race_menu_loop.obj' 'OVL0_RACE/input_stream.obj' 'OVL0_RACE/race_draw_timer.obj' 'OVL0_RACE/arcade_race_loop.obj' 'OVL0_RACE/gran_turismo_race_loop.obj' 'OVL0_RACE/race_car_geometry_sound_and_sky.obj' 'OVL0_RACE/race_render_unclipped_object_part.obj' 'OVL0_RACE/race_render_clipped_object_part.obj' 'OVL0_RACE/race_course_render.obj' 'OVL0_RACE/race_render_unclipped_sector_part.obj' 'OVL0_RACE/race_render_clipped_sector_part.obj' 'OVL0_RACE/race_state_hooks.obj' 'OVL0_RACE/race_course_pack.obj' 'OVL0_RACE/race_block_result.obj' 'OVL0_RACE/race_texture_load.obj' 'OVL0_RACE/track_geometry_queries.obj' 'OVL0_RACE/race_view_setup.obj' 'OVL0_RACE/race_pause_menu.obj' 'OVL0_RACE/race_hud.obj' 'OVL0_RACE/car_control.obj' 'OVL0_RACE/race_car_performance.obj' 'OVL0_RACE/car_spec_and_init.obj' 'OVL0_RACE/car_proximity_and_wall_collision.obj' 'OVL0_RACE/car_transmission_and_engine.obj' 'OVL0_RACE/car_course_line_pit_and_ai.obj' 'OVL0_RACE/course_line_surface_and_placement.obj' 'OVL0_RACE/car_drivetrain_tires_and_sim_init.obj' 'OVL0_RACE/race_clock_and_sector_timing.obj' 'OVL0_RACE/car_update_time_step.obj' 'OVL0_RACE/race_progress.obj' 'OVL0_RACE/car_suspension_and_gears.obj' 'OVL0_RACE/angle_wrap.obj' 'OVL0_RACE/car_wheel_update.obj' 'OVL0_RACE/car_wheel_update_dispatch.obj' 'OVL0_RACE/quick_menu.obj' 'OVL0_RACE/race_request.obj' 'OVL0_RACE/quick_menu_stack.obj' 'OVL0_RACE/race_request_and_result_widgets.obj' 'OVL0_RACE/arcade_result_page.obj' 'OVL0_RACE/arcade_time_trial_pages.obj' 'OVL0_RACE/race_license_ui_and_result_transition.obj' 'OVL0_RACE/license_prefixes.obj' 'OVL0_RACE/race_retry_page.obj' 'OVL0_RACE/race_license_pages.obj' 'OVL0_RACE/race_message_pages.obj' 'OVL0_RACE/race_results_pages.obj' 'OVL0_RACE/race_settings_and_setup_menus.obj' 'OVL0_RACE/race_post_race_retry_and_prize_pages.obj' 'OVL0_RACE/race_results.obj' 'OVL0_RACE/race_settings.obj' 'OVL0_RACE/race_page_text.obj' 'OVL0_RACE/race_page_hooks.obj' 'OVL0_RACE/race_tail_hooks.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL0_RACE_EU_ARCADE')
            printf '%s\n' 'OVL0_RACE/camera_presets.obj' 'OVL0_RACE/camera_path.obj' 'OVL0_RACE/race_development.obj' 'OVL0_RACE/race_session.obj' 'OVL0_RACE/car_pose.obj' 'OVL0_RACE/race_timing.obj' 'OVL0_RACE/race_input_control.obj' 'OVL0_RACE/race_hooks.obj' 'OVL0_RACE/race_menu_loop.obj' 'OVL0_RACE/input_stream.obj' 'OVL0_RACE/race_draw_timer.obj' 'OVL0_RACE/arcade_race_loop.obj' 'OVL0_RACE/gran_turismo_race_loop.obj' 'OVL0_RACE/race_car_geometry_sound_and_sky.obj' 'OVL0_RACE/race_render_unclipped_object_part.obj' 'OVL0_RACE/race_render_clipped_object_part.obj' 'OVL0_RACE/race_course_render.obj' 'OVL0_RACE/race_render_unclipped_sector_part.obj' 'OVL0_RACE/race_render_clipped_sector_part.obj' 'OVL0_RACE/race_state_hooks.obj' 'OVL0_RACE/race_course_pack.obj' 'OVL0_RACE/race_block_result.obj' 'OVL0_RACE/race_texture_load.obj' 'OVL0_RACE/track_geometry_queries.obj' 'OVL0_RACE/race_view_setup.obj' 'OVL0_RACE/race_pause_menu.obj' 'OVL0_RACE/race_hud.obj' 'OVL0_RACE/car_control.obj' 'OVL0_RACE/race_car_performance.obj' 'OVL0_RACE/car_spec_and_init.obj' 'OVL0_RACE/car_proximity_and_wall_collision.obj' 'OVL0_RACE/car_transmission_and_engine.obj' 'OVL0_RACE/car_course_line_pit_and_ai.obj' 'OVL0_RACE/course_line_surface_and_placement.obj' 'OVL0_RACE/car_drivetrain_tires_and_sim_init.obj' 'OVL0_RACE/race_clock_and_sector_timing.obj' 'OVL0_RACE/car_update_time_step.obj' 'OVL0_RACE/race_progress.obj' 'OVL0_RACE/car_suspension_and_gears.obj' 'OVL0_RACE/angle_wrap.obj' 'OVL0_RACE/car_wheel_update.obj' 'OVL0_RACE/car_wheel_update_dispatch.obj' 'OVL0_RACE/quick_menu.obj' 'OVL0_RACE/race_request.obj' 'OVL0_RACE/quick_menu_stack.obj' 'OVL0_RACE/race_request_and_result_widgets.obj' 'OVL0_RACE/arcade_result_page.obj' 'OVL0_RACE/arcade_time_trial_pages.obj' 'OVL0_RACE/race_license_ui_and_result_transition.obj' 'OVL0_RACE/license_prefixes.obj' 'OVL0_RACE/race_retry_page.obj' 'OVL0_RACE/race_license_pages.obj' 'OVL0_RACE/race_message_pages.obj' 'OVL0_RACE/race_results_pages.obj' 'OVL0_RACE/race_settings_and_setup_menus.obj' 'OVL0_RACE/race_post_race_retry_and_prize_pages.obj' 'OVL0_RACE/race_results.obj' 'OVL0_RACE/race_settings.obj' 'OVL0_RACE/race_page_text.obj' 'OVL0_RACE/race_page_hooks.obj' 'OVL0_RACE/race_tail_hooks.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL1_TITLE')
            printf '%s\n' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/title_race_entries.obj' 'OVL1_TITLE/menu_race_codes.obj' 'OVL1_TITLE/title_race_setup_dispatch.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL1_TITLE/title_buffers.obj' 'OVL1_TITLE/base_menu.obj' 'OVL1_TITLE/title_buffers_data.obj' 'OVL1_TITLE/title_hooks.obj' 'OVL1_TITLE/title_menu_options.obj' 'OVL1_TITLE/title_entry_context.obj' 'OVL1_TITLE/title_auxiliary.obj' 'OVL1_TITLE/title_timer_page.obj' 'OVL1_TITLE/title_overlay_support.obj' 'OVL1_TITLE/title_menu_buffer_handler.obj' 'OVL1_TITLE/title_timer_page2.obj' 'OVL1_TITLE/title_noop_stub_b.obj' 'OVL1_TITLE/title_menu_result_handler.obj' 'OVL1_TITLE/title_common_glyphs.obj' 'OVL1_TITLE/title_save_menu.obj' 'OVL1_TITLE/title_state.obj' 'OVL1_TITLE/title_menu_controller.obj' 'OVL1_TITLE/title_choice_events.obj' 'OVL1_TITLE/title_selection.obj' 'OVL1_TITLE/title_key_helpers.obj' 'OVL1_TITLE/title_control_bindings.obj' 'OVL1_TITLE/title_selection_state.obj' 'OVL1_TITLE/title_us_arcade_variant.obj' 'OVL1_TITLE/title_overlay_late.obj' 'OVL1_TITLE/title_overlay_late_us_arcade.obj' 'OVL1_TITLE/title_texture.obj' 'OVL1_TITLE/title_entry_helpers.obj' 'OVL1_TITLE/title_text.obj' 'OVL1_TITLE/title_entry_access.obj' 'OVL1_TITLE/title_slot.obj' 'OVL1_TITLE/title_choice_values.obj' 'OVL1_TITLE/title_entries.obj' 'OVL1_TITLE/title_choice_icons.obj' 'OVL1_TITLE/title_entry_callbacks.obj' 'OVL1_TITLE/title_timer_page3.obj' 'OVL1_TITLE/title_noop_stub_c.obj' 'OVL1_TITLE/title_task_transition.obj' 'OVL1_TITLE/title_row_menu.obj' 'OVL1_TITLE/title_menu_data.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/title_load_card_states.obj' 'OVL1_TITLE/title_menu_dispatch.obj' 'OVL1_TITLE/title_menu_display.obj' 'OVL1_TITLE/title_entry_block_chain.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL1_TITLE_US_ARCADE')
            printf '%s\n' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/title_race_entries.obj' 'OVL1_TITLE/menu_race_codes.obj' 'OVL1_TITLE/title_race_setup_dispatch.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL1_TITLE/title_buffers.obj' 'OVL1_TITLE/base_menu.obj' 'OVL1_TITLE/title_buffers_data.obj' 'OVL1_TITLE/title_hooks.obj' 'OVL1_TITLE/title_menu_options.obj' 'OVL1_TITLE/title_entry_context.obj' 'OVL1_TITLE/title_auxiliary.obj' 'OVL1_TITLE/title_timer_page.obj' 'OVL1_TITLE/title_overlay_support.obj' 'OVL1_TITLE/title_menu_buffer_handler.obj' 'OVL1_TITLE/title_timer_page2.obj' 'OVL1_TITLE/title_noop_stub_b.obj' 'OVL1_TITLE/title_menu_result_handler.obj' 'OVL1_TITLE/title_common_glyphs.obj' 'OVL1_TITLE/title_save_menu.obj' 'OVL1_TITLE/title_state.obj' 'OVL1_TITLE/title_menu_controller.obj' 'OVL1_TITLE/title_choice_events.obj' 'OVL1_TITLE/title_selection.obj' 'OVL1_TITLE/title_key_helpers.obj' 'OVL1_TITLE/title_control_bindings.obj' 'OVL1_TITLE/title_selection_state.obj' 'OVL1_TITLE/title_us_arcade_variant.obj' 'OVL1_TITLE/title_overlay_late.obj' 'OVL1_TITLE/title_overlay_late_us_arcade.obj' 'OVL1_TITLE/title_texture.obj' 'OVL1_TITLE/title_entry_helpers.obj' 'OVL1_TITLE/title_text.obj' 'OVL1_TITLE/title_entry_access.obj' 'OVL1_TITLE/title_slot.obj' 'OVL1_TITLE/title_choice_values.obj' 'OVL1_TITLE/title_entries.obj' 'OVL1_TITLE/title_choice_icons.obj' 'OVL1_TITLE/title_entry_callbacks.obj' 'OVL1_TITLE/title_timer_page3.obj' 'OVL1_TITLE/title_noop_stub_c.obj' 'OVL1_TITLE/title_task_transition.obj' 'OVL1_TITLE/title_row_menu.obj' 'OVL1_TITLE/title_menu_data.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/title_load_card_states.obj' 'OVL1_TITLE/title_menu_dispatch.obj' 'OVL1_TITLE/title_menu_display.obj' 'OVL1_TITLE/title_entry_block_chain.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL1_TITLE_JP_SIM')
            printf '%s\n' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/title_race_entries.obj' 'OVL1_TITLE/menu_race_codes.obj' 'OVL1_TITLE/title_race_setup_dispatch.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL1_TITLE/title_buffers.obj' 'OVL1_TITLE/base_menu.obj' 'OVL1_TITLE/title_buffers_data.obj' 'OVL1_TITLE/title_hooks.obj' 'OVL1_TITLE/title_menu_options.obj' 'OVL1_TITLE/title_entry_context.obj' 'OVL1_TITLE/title_auxiliary.obj' 'OVL1_TITLE/title_timer_page.obj' 'OVL1_TITLE/title_overlay_support.obj' 'OVL1_TITLE/title_menu_buffer_handler.obj' 'OVL1_TITLE/title_timer_page2.obj' 'OVL1_TITLE/title_noop_stub_b.obj' 'OVL1_TITLE/title_menu_result_handler.obj' 'OVL1_TITLE/title_common_glyphs.obj' 'OVL1_TITLE/title_save_menu.obj' 'OVL1_TITLE/title_state.obj' 'OVL1_TITLE/title_menu_controller.obj' 'OVL1_TITLE/title_choice_events.obj' 'OVL1_TITLE/title_selection.obj' 'OVL1_TITLE/title_key_helpers.obj' 'OVL1_TITLE/title_control_bindings.obj' 'OVL1_TITLE/title_selection_state.obj' 'OVL1_TITLE/title_us_arcade_variant.obj' 'OVL1_TITLE/title_overlay_late.obj' 'OVL1_TITLE/title_overlay_late_us_arcade.obj' 'OVL1_TITLE/title_texture.obj' 'OVL1_TITLE/title_entry_helpers.obj' 'OVL1_TITLE/title_text.obj' 'OVL1_TITLE/title_entry_access.obj' 'OVL1_TITLE/title_slot.obj' 'OVL1_TITLE/title_choice_values.obj' 'OVL1_TITLE/title_entries.obj' 'OVL1_TITLE/title_choice_icons.obj' 'OVL1_TITLE/title_entry_callbacks.obj' 'OVL1_TITLE/title_timer_page3.obj' 'OVL1_TITLE/title_noop_stub_c.obj' 'OVL1_TITLE/title_task_transition.obj' 'OVL1_TITLE/title_row_menu.obj' 'OVL1_TITLE/title_menu_data.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/title_load_card_states.obj' 'OVL1_TITLE/title_menu_dispatch.obj' 'OVL1_TITLE/title_menu_display.obj' 'OVL1_TITLE/title_entry_block_chain.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL1_TITLE_JP_ARCADE')
            printf '%s\n' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/title_race_entries.obj' 'OVL1_TITLE/menu_race_codes.obj' 'OVL1_TITLE/title_race_setup_dispatch.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL1_TITLE/title_buffers.obj' 'OVL1_TITLE/base_menu.obj' 'OVL1_TITLE/title_buffers_data.obj' 'OVL1_TITLE/title_hooks.obj' 'OVL1_TITLE/title_menu_options.obj' 'OVL1_TITLE/title_entry_context.obj' 'OVL1_TITLE/title_auxiliary.obj' 'OVL1_TITLE/title_timer_page.obj' 'OVL1_TITLE/title_overlay_support.obj' 'OVL1_TITLE/title_menu_buffer_handler.obj' 'OVL1_TITLE/title_timer_page2.obj' 'OVL1_TITLE/title_noop_stub_b.obj' 'OVL1_TITLE/title_menu_result_handler.obj' 'OVL1_TITLE/title_common_glyphs.obj' 'OVL1_TITLE/title_save_menu.obj' 'OVL1_TITLE/title_state.obj' 'OVL1_TITLE/title_menu_controller.obj' 'OVL1_TITLE/title_choice_events.obj' 'OVL1_TITLE/title_selection.obj' 'OVL1_TITLE/title_key_helpers.obj' 'OVL1_TITLE/title_control_bindings.obj' 'OVL1_TITLE/title_selection_state.obj' 'OVL1_TITLE/title_us_arcade_variant.obj' 'OVL1_TITLE/title_overlay_late.obj' 'OVL1_TITLE/title_overlay_late_us_arcade.obj' 'OVL1_TITLE/title_texture.obj' 'OVL1_TITLE/title_entry_helpers.obj' 'OVL1_TITLE/title_text.obj' 'OVL1_TITLE/title_entry_access.obj' 'OVL1_TITLE/title_slot.obj' 'OVL1_TITLE/title_choice_values.obj' 'OVL1_TITLE/title_entries.obj' 'OVL1_TITLE/title_choice_icons.obj' 'OVL1_TITLE/title_entry_callbacks.obj' 'OVL1_TITLE/title_timer_page3.obj' 'OVL1_TITLE/title_noop_stub_c.obj' 'OVL1_TITLE/title_task_transition.obj' 'OVL1_TITLE/title_row_menu.obj' 'OVL1_TITLE/title_menu_data.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/title_load_card_states.obj' 'OVL1_TITLE/title_menu_dispatch.obj' 'OVL1_TITLE/title_menu_display.obj' 'OVL1_TITLE/title_entry_block_chain.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL1_TITLE_EU_SIM')
            printf '%s\n' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/title_race_entries.obj' 'OVL1_TITLE/menu_race_codes.obj' 'OVL1_TITLE/title_race_setup_dispatch.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL1_TITLE/title_buffers.obj' 'OVL1_TITLE/base_menu.obj' 'OVL1_TITLE/title_buffers_data.obj' 'OVL1_TITLE/title_hooks.obj' 'OVL1_TITLE/title_menu_options.obj' 'OVL1_TITLE/title_entry_context.obj' 'OVL1_TITLE/title_auxiliary.obj' 'OVL1_TITLE/title_timer_page.obj' 'OVL1_TITLE/title_overlay_support.obj' 'OVL1_TITLE/title_menu_buffer_handler.obj' 'OVL1_TITLE/title_timer_page2.obj' 'OVL1_TITLE/title_noop_stub_b.obj' 'OVL1_TITLE/title_menu_result_handler.obj' 'OVL1_TITLE/title_common_glyphs.obj' 'OVL1_TITLE/title_save_menu.obj' 'OVL1_TITLE/title_state.obj' 'OVL1_TITLE/title_menu_controller.obj' 'OVL1_TITLE/title_choice_events.obj' 'OVL1_TITLE/title_selection.obj' 'OVL1_TITLE/title_key_helpers.obj' 'OVL1_TITLE/title_control_bindings.obj' 'OVL1_TITLE/title_selection_state.obj' 'OVL1_TITLE/title_us_arcade_variant.obj' 'OVL1_TITLE/title_overlay_late.obj' 'OVL1_TITLE/title_overlay_late_us_arcade.obj' 'OVL1_TITLE/title_texture.obj' 'OVL1_TITLE/title_entry_helpers.obj' 'OVL1_TITLE/title_text.obj' 'OVL1_TITLE/title_entry_access.obj' 'OVL1_TITLE/title_slot.obj' 'OVL1_TITLE/title_choice_values.obj' 'OVL1_TITLE/title_entries.obj' 'OVL1_TITLE/title_choice_icons.obj' 'OVL1_TITLE/title_entry_callbacks.obj' 'OVL1_TITLE/title_timer_page3.obj' 'OVL1_TITLE/title_noop_stub_c.obj' 'OVL1_TITLE/title_task_transition.obj' 'OVL1_TITLE/title_row_menu.obj' 'OVL1_TITLE/title_menu_data.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/title_load_card_states.obj' 'OVL1_TITLE/title_menu_dispatch.obj' 'OVL1_TITLE/title_menu_display.obj' 'OVL1_TITLE/title_entry_block_chain.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL1_TITLE_EU_ARCADE')
            printf '%s\n' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/title_race_entries.obj' 'OVL1_TITLE/menu_race_codes.obj' 'OVL1_TITLE/title_race_setup_dispatch.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL1_TITLE/title_buffers.obj' 'OVL1_TITLE/base_menu.obj' 'OVL1_TITLE/title_buffers_data.obj' 'OVL1_TITLE/title_hooks.obj' 'OVL1_TITLE/title_menu_options.obj' 'OVL1_TITLE/title_entry_context.obj' 'OVL1_TITLE/title_auxiliary.obj' 'OVL1_TITLE/title_timer_page.obj' 'OVL1_TITLE/title_overlay_support.obj' 'OVL1_TITLE/title_menu_buffer_handler.obj' 'OVL1_TITLE/title_timer_page2.obj' 'OVL1_TITLE/title_noop_stub_b.obj' 'OVL1_TITLE/title_menu_result_handler.obj' 'OVL1_TITLE/title_common_glyphs.obj' 'OVL1_TITLE/title_save_menu.obj' 'OVL1_TITLE/title_state.obj' 'OVL1_TITLE/title_menu_controller.obj' 'OVL1_TITLE/title_choice_events.obj' 'OVL1_TITLE/title_selection.obj' 'OVL1_TITLE/title_key_helpers.obj' 'OVL1_TITLE/title_control_bindings.obj' 'OVL1_TITLE/title_selection_state.obj' 'OVL1_TITLE/title_us_arcade_variant.obj' 'OVL1_TITLE/title_overlay_late.obj' 'OVL1_TITLE/title_overlay_late_us_arcade.obj' 'OVL1_TITLE/title_texture.obj' 'OVL1_TITLE/title_entry_helpers.obj' 'OVL1_TITLE/title_text.obj' 'OVL1_TITLE/title_entry_access.obj' 'OVL1_TITLE/title_slot.obj' 'OVL1_TITLE/title_choice_values.obj' 'OVL1_TITLE/title_entries.obj' 'OVL1_TITLE/title_choice_icons.obj' 'OVL1_TITLE/title_entry_callbacks.obj' 'OVL1_TITLE/title_timer_page3.obj' 'OVL1_TITLE/title_noop_stub_c.obj' 'OVL1_TITLE/title_task_transition.obj' 'OVL1_TITLE/title_row_menu.obj' 'OVL1_TITLE/title_menu_data.obj' 'RESIDENT/screen_transition.obj' 'RESIDENT/title_load_card_states.obj' 'OVL1_TITLE/title_menu_dispatch.obj' 'OVL1_TITLE/title_menu_display.obj' 'OVL1_TITLE/title_entry_block_chain.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL2_ARCADE')
            printf '%s\n' 'OVL2_ARCADE/arcade_channels.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL2_ARCADE/arcade_dispatch.obj' 'OVL2_ARCADE/arcade_dispatch_text.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL2_ARCADE/arcade_menu_support.obj' 'OVL2_ARCADE/arcade_menu.obj' 'OVL2_ARCADE/arcade_racing_menu.obj' 'OVL2_ARCADE/arcade_menu_pre_update.obj' 'OVL2_ARCADE/arcade_entry.obj' 'OVL2_ARCADE/arcade_car_loader.obj' 'OVL2_ARCADE/arcade_timer_presets.obj' 'OVL2_ARCADE/arcade_record_pair.obj' 'OVL2_ARCADE/arcade_ring.obj' 'OVL2_ARCADE/arcade_pair_state.obj' 'OVL2_ARCADE/arcade_record_view.obj' 'OVL2_ARCADE/arcade_list.obj' 'OVL2_ARCADE/arcade_slot_data.obj' 'OVL2_ARCADE/arcade_record_flags.obj' 'OVL2_ARCADE/arcade_car_info.obj' 'OVL2_ARCADE/arcade_panel_caption.obj' 'OVL2_ARCADE/arcade_selection.obj' 'OVL2_ARCADE/arcade_entries_and_courses_us_arcade.obj' 'OVL2_ARCADE/arcade_entry_modes.obj' 'OVL2_ARCADE/arcade_mode_and_class_menus.obj' 'OVL2_ARCADE/arcade_car_selection_menus.obj' 'OVL2_ARCADE/arcade_course_selection_menu.obj' 'OVL2_ARCADE/arcade_record_and_text_menus.obj' 'RESIDENT/screen_transition.obj' 'OVL2_ARCADE/arcade_record_handlers.obj' 'OVL2_ARCADE/arcade_record_menu.obj' 'OVL2_ARCADE/arcade_sequence.obj' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL2_ARCADE/arcade_movie_close.obj' 'OVL2_ARCADE/arcade_work.obj' 'OVL2_ARCADE/arcade_render_work.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL2_ARCADE_US_ARCADE')
            printf '%s\n' 'OVL2_ARCADE/arcade_channels.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL2_ARCADE/arcade_dispatch.obj' 'OVL2_ARCADE/arcade_dispatch_text.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL2_ARCADE/arcade_menu_support.obj' 'OVL2_ARCADE/arcade_menu.obj' 'OVL2_ARCADE/arcade_racing_menu.obj' 'OVL2_ARCADE/arcade_menu_pre_update.obj' 'OVL2_ARCADE/arcade_entry.obj' 'OVL2_ARCADE/arcade_car_loader.obj' 'OVL2_ARCADE/arcade_timer_presets.obj' 'OVL2_ARCADE/arcade_record_pair.obj' 'OVL2_ARCADE/arcade_ring.obj' 'OVL2_ARCADE/arcade_pair_state.obj' 'OVL2_ARCADE/arcade_record_view.obj' 'OVL2_ARCADE/arcade_list.obj' 'OVL2_ARCADE/arcade_slot_data.obj' 'OVL2_ARCADE/arcade_record_flags.obj' 'OVL2_ARCADE/arcade_car_info.obj' 'OVL2_ARCADE/arcade_panel_caption.obj' 'OVL2_ARCADE/arcade_selection.obj' 'OVL2_ARCADE/arcade_entries_and_courses_us_arcade.obj' 'OVL2_ARCADE/arcade_entry_modes.obj' 'OVL2_ARCADE/arcade_mode_and_class_menus.obj' 'OVL2_ARCADE/arcade_car_selection_menus.obj' 'OVL2_ARCADE/arcade_course_selection_menu.obj' 'OVL2_ARCADE/arcade_record_and_text_menus.obj' 'RESIDENT/screen_transition.obj' 'OVL2_ARCADE/arcade_record_handlers.obj' 'OVL2_ARCADE/arcade_record_menu.obj' 'OVL2_ARCADE/arcade_sequence.obj' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL2_ARCADE/arcade_movie_close.obj' 'OVL2_ARCADE/arcade_work.obj' 'OVL2_ARCADE/arcade_render_work.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL2_ARCADE_JP_SIM')
            printf '%s\n' 'OVL2_ARCADE/arcade_channels.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL2_ARCADE/arcade_dispatch.obj' 'OVL2_ARCADE/arcade_dispatch_text.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL2_ARCADE/arcade_menu_support.obj' 'OVL2_ARCADE/arcade_menu.obj' 'OVL2_ARCADE/arcade_racing_menu.obj' 'OVL2_ARCADE/arcade_menu_pre_update.obj' 'OVL2_ARCADE/arcade_entry.obj' 'OVL2_ARCADE/arcade_car_loader.obj' 'OVL2_ARCADE/arcade_timer_presets.obj' 'OVL2_ARCADE/arcade_record_pair.obj' 'OVL2_ARCADE/arcade_ring.obj' 'OVL2_ARCADE/arcade_pair_state.obj' 'OVL2_ARCADE/arcade_record_view.obj' 'OVL2_ARCADE/arcade_list.obj' 'OVL2_ARCADE/arcade_slot_data.obj' 'OVL2_ARCADE/arcade_record_flags.obj' 'OVL2_ARCADE/arcade_car_info.obj' 'OVL2_ARCADE/arcade_panel_caption.obj' 'OVL2_ARCADE/arcade_selection.obj' 'OVL2_ARCADE/arcade_entries_and_courses_us_arcade.obj' 'OVL2_ARCADE/arcade_entry_modes.obj' 'OVL2_ARCADE/arcade_mode_and_class_menus.obj' 'OVL2_ARCADE/arcade_car_selection_menus.obj' 'OVL2_ARCADE/arcade_course_selection_menu.obj' 'OVL2_ARCADE/arcade_record_and_text_menus.obj' 'RESIDENT/screen_transition.obj' 'OVL2_ARCADE/arcade_record_handlers.obj' 'OVL2_ARCADE/arcade_record_menu.obj' 'OVL2_ARCADE/arcade_sequence.obj' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL2_ARCADE/arcade_movie_close.obj' 'OVL2_ARCADE/arcade_work.obj' 'OVL2_ARCADE/arcade_render_work.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL2_ARCADE_JP_ARCADE')
            printf '%s\n' 'OVL2_ARCADE/arcade_channels.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL2_ARCADE/arcade_dispatch.obj' 'OVL2_ARCADE/arcade_dispatch_text.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL2_ARCADE/arcade_menu_support.obj' 'OVL2_ARCADE/arcade_menu.obj' 'OVL2_ARCADE/arcade_racing_menu.obj' 'OVL2_ARCADE/arcade_menu_pre_update.obj' 'OVL2_ARCADE/arcade_entry.obj' 'OVL2_ARCADE/arcade_car_loader.obj' 'OVL2_ARCADE/arcade_timer_presets.obj' 'OVL2_ARCADE/arcade_record_pair.obj' 'OVL2_ARCADE/arcade_ring.obj' 'OVL2_ARCADE/arcade_pair_state.obj' 'OVL2_ARCADE/arcade_record_view.obj' 'OVL2_ARCADE/arcade_list.obj' 'OVL2_ARCADE/arcade_slot_data.obj' 'OVL2_ARCADE/arcade_record_flags.obj' 'OVL2_ARCADE/arcade_car_info.obj' 'OVL2_ARCADE/arcade_panel_caption.obj' 'OVL2_ARCADE/arcade_selection.obj' 'OVL2_ARCADE/arcade_entries_and_courses_us_arcade.obj' 'OVL2_ARCADE/arcade_entry_modes.obj' 'OVL2_ARCADE/arcade_mode_and_class_menus.obj' 'OVL2_ARCADE/arcade_car_selection_menus.obj' 'OVL2_ARCADE/arcade_course_selection_menu.obj' 'OVL2_ARCADE/arcade_record_and_text_menus.obj' 'RESIDENT/screen_transition.obj' 'OVL2_ARCADE/arcade_record_handlers.obj' 'OVL2_ARCADE/arcade_record_menu.obj' 'OVL2_ARCADE/arcade_sequence.obj' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL2_ARCADE/arcade_movie_close.obj' 'OVL2_ARCADE/arcade_work.obj' 'OVL2_ARCADE/arcade_render_work.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL2_ARCADE_EU_SIM')
            printf '%s\n' 'OVL2_ARCADE/arcade_channels.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL2_ARCADE/arcade_dispatch.obj' 'OVL2_ARCADE/arcade_dispatch_text.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL2_ARCADE/arcade_menu_support.obj' 'OVL2_ARCADE/arcade_menu.obj' 'OVL2_ARCADE/arcade_racing_menu.obj' 'OVL2_ARCADE/arcade_menu_pre_update.obj' 'OVL2_ARCADE/arcade_entry.obj' 'OVL2_ARCADE/arcade_car_loader.obj' 'OVL2_ARCADE/arcade_timer_presets.obj' 'OVL2_ARCADE/arcade_record_pair.obj' 'OVL2_ARCADE/arcade_ring.obj' 'OVL2_ARCADE/arcade_pair_state.obj' 'OVL2_ARCADE/arcade_record_view.obj' 'OVL2_ARCADE/arcade_list.obj' 'OVL2_ARCADE/arcade_slot_data.obj' 'OVL2_ARCADE/arcade_record_flags.obj' 'OVL2_ARCADE/arcade_car_info.obj' 'OVL2_ARCADE/arcade_panel_caption.obj' 'OVL2_ARCADE/arcade_selection.obj' 'OVL2_ARCADE/arcade_entries_and_courses_us_arcade.obj' 'OVL2_ARCADE/arcade_entry_modes.obj' 'OVL2_ARCADE/arcade_mode_and_class_menus.obj' 'OVL2_ARCADE/arcade_car_selection_menus.obj' 'OVL2_ARCADE/arcade_course_selection_menu.obj' 'OVL2_ARCADE/arcade_record_and_text_menus.obj' 'RESIDENT/screen_transition.obj' 'OVL2_ARCADE/arcade_record_handlers.obj' 'OVL2_ARCADE/arcade_record_menu.obj' 'OVL2_ARCADE/arcade_sequence.obj' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL2_ARCADE/arcade_movie_close.obj' 'OVL2_ARCADE/arcade_work.obj' 'OVL2_ARCADE/arcade_render_work.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL2_ARCADE_EU_ARCADE')
            printf '%s\n' 'OVL2_ARCADE/arcade_channels.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL2_ARCADE/arcade_dispatch.obj' 'OVL2_ARCADE/arcade_dispatch_text.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL1_TITLE/menu_font_upload.obj' 'OVL2_ARCADE/arcade_menu_support.obj' 'OVL2_ARCADE/arcade_menu.obj' 'OVL2_ARCADE/arcade_racing_menu.obj' 'OVL2_ARCADE/arcade_menu_pre_update.obj' 'OVL2_ARCADE/arcade_entry.obj' 'OVL2_ARCADE/arcade_car_loader.obj' 'OVL2_ARCADE/arcade_timer_presets.obj' 'OVL2_ARCADE/arcade_record_pair.obj' 'OVL2_ARCADE/arcade_ring.obj' 'OVL2_ARCADE/arcade_pair_state.obj' 'OVL2_ARCADE/arcade_record_view.obj' 'OVL2_ARCADE/arcade_list.obj' 'OVL2_ARCADE/arcade_slot_data.obj' 'OVL2_ARCADE/arcade_record_flags.obj' 'OVL2_ARCADE/arcade_car_info.obj' 'OVL2_ARCADE/arcade_panel_caption.obj' 'OVL2_ARCADE/arcade_selection.obj' 'OVL2_ARCADE/arcade_entries_and_courses_us_arcade.obj' 'OVL2_ARCADE/arcade_entry_modes.obj' 'OVL2_ARCADE/arcade_mode_and_class_menus.obj' 'OVL2_ARCADE/arcade_car_selection_menus.obj' 'OVL2_ARCADE/arcade_course_selection_menu.obj' 'OVL2_ARCADE/arcade_record_and_text_menus.obj' 'RESIDENT/screen_transition.obj' 'OVL2_ARCADE/arcade_record_handlers.obj' 'OVL2_ARCADE/arcade_record_menu.obj' 'OVL2_ARCADE/arcade_sequence.obj' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL2_ARCADE/arcade_movie_close.obj' 'OVL2_ARCADE/arcade_work.obj' 'OVL2_ARCADE/arcade_render_work.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL3_CARPREP')
            printf '%s\n' 'OVL3_CARPREP/carprep_init.obj' 'OVL3_CARPREP/carprep_setup.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL3_CARPREP_US_ARCADE')
            printf '%s\n' 'OVL3_CARPREP/carprep_init.obj' 'OVL3_CARPREP/carprep_setup.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL3_CARPREP_JP_SIM')
            printf '%s\n' 'OVL3_CARPREP/carprep_init.obj' 'OVL3_CARPREP/carprep_setup.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL3_CARPREP_JP_ARCADE')
            printf '%s\n' 'OVL3_CARPREP/carprep_init.obj' 'OVL3_CARPREP/carprep_setup.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL3_CARPREP_EU')
            printf '%s\n' 'OVL3_CARPREP/carprep_init.obj' 'OVL3_CARPREP/carprep_setup.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL4_GTMENU')
            printf '%s\n' 'OVL4_GTMENU/license_formats.obj' 'OVL4_GTMENU/menu_name.obj' 'OVL4_GTMENU/menu_race_entry.obj' 'OVL4_GTMENU/menu_race_setup.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL1_TITLE/menu_car_parts.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL4_GTMENU/gtmenu_overlay_unit.obj' 'OVL4_GTMENU/gtmenu_screen.obj' 'OVL4_GTMENU/gtmenu_text.obj' 'OVL4_GTMENU/gtmenu_tables.obj' 'OVL4_GTMENU/gtmenu_work.obj' 'OVL4_GTMENU/gt_menu.obj' 'OVL4_GTMENU/gt_battle_menu.obj' 'OVL4_GTMENU/gtmenu_garage_parts_and_shop.obj' 'OVL4_GTMENU/gtmenu_events_music_and_eligibility.obj' 'OVL4_GTMENU/gtmenu_stats_and_battle_loader.obj' 'OVL4_GTMENU/gtmenu_car_preview.obj' 'OVL4_GTMENU/gtmenu_panel_renderer_and_anim.obj' 'OVL4_GTMENU/gtmenu_panel_cursor.obj' 'OVL4_GTMENU/gtmenu_entries.obj' 'OVL4_GTMENU/gtmenu_lookup.obj' 'OVL4_GTMENU/gtmenu_credit_format.obj' 'OVL4_GTMENU/garage_list.obj' 'OVL4_GTMENU/gtmenu_state_accessor.obj' 'OVL4_GTMENU/gtmenu_item_list.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL4_GTMENU_US_ARCADE')
            printf '%s\n' 'OVL4_GTMENU/license_formats.obj' 'OVL4_GTMENU/menu_name.obj' 'OVL4_GTMENU/menu_race_entry.obj' 'OVL4_GTMENU/menu_race_setup.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL1_TITLE/menu_car_parts.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL4_GTMENU/gtmenu_overlay_unit.obj' 'OVL4_GTMENU/gtmenu_screen.obj' 'OVL4_GTMENU/gtmenu_text.obj' 'OVL4_GTMENU/gtmenu_tables.obj' 'OVL4_GTMENU/gtmenu_work.obj' 'OVL4_GTMENU/gt_menu.obj' 'OVL4_GTMENU/gt_battle_menu.obj' 'OVL4_GTMENU/gtmenu_garage_parts_and_shop.obj' 'OVL4_GTMENU/gtmenu_events_music_and_eligibility.obj' 'OVL4_GTMENU/gtmenu_stats_and_battle_loader.obj' 'OVL4_GTMENU/gtmenu_car_preview.obj' 'OVL4_GTMENU/gtmenu_panel_renderer_and_anim.obj' 'OVL4_GTMENU/gtmenu_panel_cursor.obj' 'OVL4_GTMENU/gtmenu_entries.obj' 'OVL4_GTMENU/gtmenu_lookup.obj' 'OVL4_GTMENU/gtmenu_credit_format.obj' 'OVL4_GTMENU/garage_list.obj' 'OVL4_GTMENU/gtmenu_state_accessor.obj' 'OVL4_GTMENU/gtmenu_item_list.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL4_GTMENU_JP_SIM')
            printf '%s\n' 'OVL4_GTMENU/license_formats.obj' 'OVL4_GTMENU/menu_name.obj' 'OVL4_GTMENU/menu_race_entry.obj' 'OVL4_GTMENU/menu_race_setup.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL1_TITLE/menu_car_parts.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL4_GTMENU/gtmenu_overlay_unit.obj' 'OVL4_GTMENU/gtmenu_screen.obj' 'OVL4_GTMENU/gtmenu_text.obj' 'OVL4_GTMENU/gtmenu_tables.obj' 'OVL4_GTMENU/gtmenu_work.obj' 'OVL4_GTMENU/gt_menu.obj' 'OVL4_GTMENU/gt_battle_menu.obj' 'OVL4_GTMENU/gtmenu_garage_parts_and_shop.obj' 'OVL4_GTMENU/gtmenu_events_music_and_eligibility.obj' 'OVL4_GTMENU/gtmenu_stats_and_battle_loader.obj' 'OVL4_GTMENU/gtmenu_car_preview.obj' 'OVL4_GTMENU/gtmenu_panel_renderer_and_anim.obj' 'OVL4_GTMENU/gtmenu_panel_cursor.obj' 'OVL4_GTMENU/gtmenu_entries.obj' 'OVL4_GTMENU/gtmenu_lookup.obj' 'OVL4_GTMENU/gtmenu_credit_format.obj' 'OVL4_GTMENU/garage_list.obj' 'OVL4_GTMENU/gtmenu_state_accessor.obj' 'OVL4_GTMENU/gtmenu_item_list.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL4_GTMENU_JP_ARCADE')
            printf '%s\n' 'OVL4_GTMENU/license_formats.obj' 'OVL4_GTMENU/menu_name.obj' 'OVL4_GTMENU/menu_race_entry.obj' 'OVL4_GTMENU/menu_race_setup.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL1_TITLE/menu_car_parts.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL4_GTMENU/gtmenu_overlay_unit.obj' 'OVL4_GTMENU/gtmenu_screen.obj' 'OVL4_GTMENU/gtmenu_text.obj' 'OVL4_GTMENU/gtmenu_tables.obj' 'OVL4_GTMENU/gtmenu_work.obj' 'OVL4_GTMENU/gt_menu.obj' 'OVL4_GTMENU/gt_battle_menu.obj' 'OVL4_GTMENU/gtmenu_garage_parts_and_shop.obj' 'OVL4_GTMENU/gtmenu_events_music_and_eligibility.obj' 'OVL4_GTMENU/gtmenu_stats_and_battle_loader.obj' 'OVL4_GTMENU/gtmenu_car_preview.obj' 'OVL4_GTMENU/gtmenu_panel_renderer_and_anim.obj' 'OVL4_GTMENU/gtmenu_panel_cursor.obj' 'OVL4_GTMENU/gtmenu_entries.obj' 'OVL4_GTMENU/gtmenu_lookup.obj' 'OVL4_GTMENU/gtmenu_credit_format.obj' 'OVL4_GTMENU/garage_list.obj' 'OVL4_GTMENU/gtmenu_state_accessor.obj' 'OVL4_GTMENU/gtmenu_item_list.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL4_GTMENU_EU_SIM')
            printf '%s\n' 'OVL4_GTMENU/license_formats.obj' 'OVL4_GTMENU/menu_name.obj' 'OVL4_GTMENU/menu_race_entry.obj' 'OVL4_GTMENU/menu_race_setup.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL1_TITLE/menu_car_parts.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL4_GTMENU/gtmenu_overlay_unit.obj' 'OVL4_GTMENU/gtmenu_screen.obj' 'OVL4_GTMENU/gtmenu_text.obj' 'OVL4_GTMENU/gtmenu_tables.obj' 'OVL4_GTMENU/gtmenu_work.obj' 'OVL4_GTMENU/gt_menu.obj' 'OVL4_GTMENU/gt_battle_menu.obj' 'OVL4_GTMENU/gtmenu_garage_parts_and_shop.obj' 'OVL4_GTMENU/gtmenu_events_music_and_eligibility.obj' 'OVL4_GTMENU/gtmenu_stats_and_battle_loader.obj' 'OVL4_GTMENU/gtmenu_car_preview.obj' 'OVL4_GTMENU/gtmenu_panel_renderer_and_anim.obj' 'OVL4_GTMENU/gtmenu_panel_cursor.obj' 'OVL4_GTMENU/gtmenu_entries.obj' 'OVL4_GTMENU/gtmenu_lookup.obj' 'OVL4_GTMENU/gtmenu_credit_format.obj' 'OVL4_GTMENU/garage_list.obj' 'OVL4_GTMENU/gtmenu_state_accessor.obj' 'OVL4_GTMENU/gtmenu_item_list.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL4_GTMENU_EU_ARCADE')
            printf '%s\n' 'OVL4_GTMENU/license_formats.obj' 'OVL4_GTMENU/menu_name.obj' 'OVL4_GTMENU/menu_race_entry.obj' 'OVL4_GTMENU/menu_race_setup.obj' 'OVL1_TITLE/title_min_max.obj' 'OVL1_TITLE/menu_race_selection.obj' 'OVL1_TITLE/menu_car_entries.obj' 'OVL1_TITLE/menu_car_parts.obj' 'OVL1_TITLE/menu_font_load.obj' 'OVL4_GTMENU/gtmenu_overlay_unit.obj' 'OVL4_GTMENU/gtmenu_screen.obj' 'OVL4_GTMENU/gtmenu_text.obj' 'OVL4_GTMENU/gtmenu_tables.obj' 'OVL4_GTMENU/gtmenu_work.obj' 'OVL4_GTMENU/gt_menu.obj' 'OVL4_GTMENU/gt_battle_menu.obj' 'OVL4_GTMENU/gtmenu_garage_parts_and_shop.obj' 'OVL4_GTMENU/gtmenu_events_music_and_eligibility.obj' 'OVL4_GTMENU/gtmenu_stats_and_battle_loader.obj' 'OVL4_GTMENU/gtmenu_car_preview.obj' 'OVL4_GTMENU/gtmenu_panel_renderer_and_anim.obj' 'OVL4_GTMENU/gtmenu_panel_cursor.obj' 'OVL4_GTMENU/gtmenu_entries.obj' 'OVL4_GTMENU/gtmenu_lookup.obj' 'OVL4_GTMENU/gtmenu_credit_format.obj' 'OVL4_GTMENU/garage_list.obj' 'OVL4_GTMENU/gtmenu_state_accessor.obj' 'OVL4_GTMENU/gtmenu_item_list.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL5_MOVIE')
            printf '%s\n' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL5_MOVIE/psx_movie_loop.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL5_MOVIE_US_ARCADE')
            printf '%s\n' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL5_MOVIE/psx_movie_loop.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL5_MOVIE_JP_SIM')
            printf '%s\n' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL5_MOVIE/psx_movie_loop.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL5_MOVIE_JP_ARCADE')
            printf '%s\n' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL5_MOVIE/psx_movie_loop.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL5_MOVIE_EU_SIM')
            printf '%s\n' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL5_MOVIE/psx_movie_loop.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'OVL5_MOVIE_EU_ARCADE')
            printf '%s\n' 'OVL5_MOVIE/movie_player.obj' 'OVL5_MOVIE/movie_ring.obj' 'OVL5_MOVIE/movie_loop.obj' 'OVL5_MOVIE/psx_movie_loop.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'BOOT')
            printf '%s\n' 'BOOT/boot_overlay_loader.obj' 'BOOT/boot_archive_path.obj' 'BOOT/boot_entry_count.obj' 'BOOT/boot_volume_directory.obj' 'BOOT/boot_car_info_count.obj' 'BOOT/boot_game_state_defaults.obj' 'BOOT/boot_state_range_defaults.obj' 'BOOT/boot_resource_init.obj' 'BOOT/boot_hardware.obj' 'BOOT/boot_logo_sequence.obj' 'BOOT/boot_logo_images.obj' 'BOOT/boot_iso_sector_cache.obj' 'BOOT/boot_iso_root_directory.obj' 'BOOT/boot_iso_path.obj' 'BOOT/boot_iso_current_directory.obj' 'BOOT/boot_disc_index.obj' 'BOOT/boot_wheel_filename_key.obj' 'BOOT/boot_decimal_prefix.obj' 'BOOT/boot_core.obj' 'BOOT/boot_vehicle_resource_indices.obj' 'BOOT/boot_course_resources.obj' 'BOOT/boot_sound_bank.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'BOOT_US_ARCADE')
            printf '%s\n' 'BOOT/boot_overlay_loader.obj' 'BOOT/boot_archive_path.obj' 'BOOT/boot_entry_count.obj' 'BOOT/boot_volume_directory.obj' 'BOOT/boot_car_info_count.obj' 'BOOT/boot_game_state_defaults.obj' 'BOOT/boot_state_range_defaults.obj' 'BOOT/boot_resource_init.obj' 'BOOT/boot_hardware.obj' 'BOOT/boot_logo_sequence.obj' 'BOOT/boot_logo_images.obj' 'BOOT/boot_iso_sector_cache.obj' 'BOOT/boot_iso_root_directory.obj' 'BOOT/boot_iso_path.obj' 'BOOT/boot_iso_current_directory.obj' 'BOOT/boot_disc_index.obj' 'BOOT/boot_wheel_filename_key.obj' 'BOOT/boot_decimal_prefix.obj' 'BOOT/boot_core.obj' 'BOOT/boot_vehicle_resource_indices.obj' 'BOOT/boot_course_resources.obj' 'BOOT/boot_sound_bank.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'BOOT_JP_SIM')
            printf '%s\n' 'BOOT/boot_overlay_loader.obj' 'BOOT/boot_archive_path.obj' 'BOOT/boot_entry_count.obj' 'BOOT/boot_volume_directory.obj' 'BOOT/boot_car_info_count.obj' 'BOOT/boot_game_state_defaults.obj' 'BOOT/boot_state_range_defaults.obj' 'BOOT/boot_resource_init.obj' 'BOOT/boot_hardware.obj' 'BOOT/boot_logo_sequence.obj' 'BOOT/boot_logo_images.obj' 'BOOT/boot_iso_sector_cache.obj' 'BOOT/boot_iso_root_directory.obj' 'BOOT/boot_iso_path.obj' 'BOOT/boot_iso_current_directory.obj' 'BOOT/boot_disc_index.obj' 'BOOT/boot_wheel_filename_key.obj' 'BOOT/boot_decimal_prefix.obj' 'BOOT/boot_core.obj' 'BOOT/boot_vehicle_resource_indices.obj' 'BOOT/boot_course_resources.obj' 'BOOT/boot_sound_bank.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'BOOT_JP_ARCADE')
            printf '%s\n' 'BOOT/boot_overlay_loader.obj' 'BOOT/boot_archive_path.obj' 'BOOT/boot_entry_count.obj' 'BOOT/boot_volume_directory.obj' 'BOOT/boot_car_info_count.obj' 'BOOT/boot_game_state_defaults.obj' 'BOOT/boot_state_range_defaults.obj' 'BOOT/boot_resource_init.obj' 'BOOT/boot_hardware.obj' 'BOOT/boot_logo_sequence.obj' 'BOOT/boot_logo_images.obj' 'BOOT/boot_iso_sector_cache.obj' 'BOOT/boot_iso_root_directory.obj' 'BOOT/boot_iso_path.obj' 'BOOT/boot_iso_current_directory.obj' 'BOOT/boot_disc_index.obj' 'BOOT/boot_wheel_filename_key.obj' 'BOOT/boot_decimal_prefix.obj' 'BOOT/boot_core.obj' 'BOOT/boot_vehicle_resource_indices.obj' 'BOOT/boot_course_resources.obj' 'BOOT/boot_sound_bank.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'BOOT_EU_SIM')
            printf '%s\n' 'BOOT/boot_overlay_loader.obj' 'BOOT/boot_archive_path.obj' 'BOOT/boot_entry_count.obj' 'BOOT/boot_volume_directory.obj' 'BOOT/boot_car_info_count.obj' 'BOOT/boot_game_state_defaults.obj' 'BOOT/boot_state_range_defaults.obj' 'BOOT/boot_resource_init.obj' 'BOOT/boot_hardware.obj' 'BOOT/boot_logo_sequence.obj' 'BOOT/boot_logo_images.obj' 'BOOT/boot_iso_sector_cache.obj' 'BOOT/boot_iso_root_directory.obj' 'BOOT/boot_iso_path.obj' 'BOOT/boot_iso_current_directory.obj' 'BOOT/boot_disc_index.obj' 'BOOT/boot_wheel_filename_key.obj' 'BOOT/boot_decimal_prefix.obj' 'BOOT/boot_core.obj' 'BOOT/boot_vehicle_resource_indices.obj' 'BOOT/boot_course_resources.obj' 'BOOT/boot_sound_bank.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        'BOOT_EU_ARCADE')
            printf '%s\n' 'BOOT/boot_overlay_loader.obj' 'BOOT/boot_archive_path.obj' 'BOOT/boot_entry_count.obj' 'BOOT/boot_volume_directory.obj' 'BOOT/boot_car_info_count.obj' 'BOOT/boot_game_state_defaults.obj' 'BOOT/boot_state_range_defaults.obj' 'BOOT/boot_resource_init.obj' 'BOOT/boot_hardware.obj' 'BOOT/boot_logo_sequence.obj' 'BOOT/boot_logo_images.obj' 'BOOT/boot_iso_sector_cache.obj' 'BOOT/boot_iso_root_directory.obj' 'BOOT/boot_iso_path.obj' 'BOOT/boot_iso_current_directory.obj' 'BOOT/boot_disc_index.obj' 'BOOT/boot_wheel_filename_key.obj' 'BOOT/boot_decimal_prefix.obj' 'BOOT/boot_core.obj' 'BOOT/boot_vehicle_resource_indices.obj' 'BOOT/boot_course_resources.obj' 'BOOT/boot_sound_bank.obj' > "$2/includes.list"
            : > "$2/inclibs.list"
            ;;
        *) echo "error: no GNU link recipe for $1" >&2; return 1 ;;
    esac
}

gnu_link() {
    case "$3" in
        'RESIDENT')
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x8005d600;
  .text : {
     _ftext = . ;
    *(.init)
     eprol  =  .;
    *(.text)
    PROVIDE (__runtime_reloc_start = .);
    *(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    *(.fini)
     etext  =  .;
     _etext  =  .;
  }
  . = .;
  .rdata : {
    *(.rdata)
  }
   _fdata = ALIGN(16);
  .data : {
    *(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 : {
    *(.lit8)
  }
  .lit4 : {
    *(.lit4)
  }
  .sdata : {
    *(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x801c93b0;
   _fbss = .;
  .sbss . : {
    *(.sbss)
    *(.scommon)
  }
  .bss ALIGN(4) : {
    *(.bss)
    *(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' '-e' '_start' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj o51.obj o52.obj o53.obj o54.obj o55.obj o56.obj o57.obj o58.obj o59.obj o60.obj o61.obj o62.obj o63.obj o64.obj o65.obj o66.obj o67.obj o68.obj o69.obj o70.obj o71.obj o72.obj o73.obj o74.obj o75.obj o76.obj o77.obj o78.obj o79.obj o80.obj o81.obj o82.obj o83.obj o84.obj o85.obj o86.obj o87.obj o88.obj o89.obj o90.obj o91.obj o92.obj o93.obj o94.obj o95.obj o96.obj o97.obj o98.obj o99.obj o100.obj o101.obj o102.obj o103.obj o104.obj o105.obj o106.obj o107.obj o108.obj o109.obj o110.obj l0.a l1.a l2.a l3.a l4.a l5.a l6.a l7.a l8.a l9.a l10.a l11.a o111.obj
            ;;
        'RESIDENT_US_ARCADE')
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x8005d5c0;
  .text : {
     _ftext = . ;
    *(.init)
     eprol  =  .;
    *(.text)
    PROVIDE (__runtime_reloc_start = .);
    *(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    *(.fini)
     etext  =  .;
     _etext  =  .;
  }
  . = .;
  .rdata : {
    *(.rdata)
  }
   _fdata = ALIGN(16);
  .data : {
    *(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 : {
    *(.lit8)
  }
  .lit4 : {
    *(.lit4)
  }
  .sdata : {
    *(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x801c9180;
   _fbss = .;
  .sbss . : {
    *(.sbss)
    *(.scommon)
  }
  .bss ALIGN(4) : {
    *(.bss)
    *(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' '-e' '_start' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj o51.obj o52.obj o53.obj o54.obj o55.obj o56.obj o57.obj o58.obj o59.obj o60.obj o61.obj o62.obj o63.obj o64.obj o65.obj o66.obj o67.obj o68.obj o69.obj o70.obj o71.obj o72.obj o73.obj o74.obj o75.obj o76.obj o77.obj o78.obj o79.obj o80.obj o81.obj o82.obj o83.obj o84.obj o85.obj o86.obj o87.obj o88.obj o89.obj o90.obj o91.obj o92.obj o93.obj o94.obj o95.obj o96.obj o97.obj o98.obj o99.obj o100.obj o101.obj o102.obj o103.obj o104.obj o105.obj o106.obj o107.obj o108.obj o109.obj o110.obj l0.a l1.a l2.a l3.a l4.a l5.a l6.a l7.a l8.a l9.a l10.a l11.a o111.obj
            ;;
        'RESIDENT_JP_SIM')
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x8005d4d0;
  .text : {
     _ftext = . ;
    *(.init)
     eprol  =  .;
    *(.text)
    PROVIDE (__runtime_reloc_start = .);
    *(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    *(.fini)
     etext  =  .;
     _etext  =  .;
  }
  . = .;
  .rdata : {
    *(.rdata)
  }
   _fdata = ALIGN(16);
  .data : {
    *(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 : {
    *(.lit8)
  }
  .lit4 : {
    *(.lit4)
  }
  .sdata : {
    *(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x801c9210;
   _fbss = .;
  .sbss . : {
    *(.sbss)
    *(.scommon)
  }
  .bss ALIGN(4) : {
    *(.bss)
    *(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' '-e' '_start' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj o51.obj o52.obj o53.obj o54.obj o55.obj o56.obj o57.obj o58.obj o59.obj o60.obj o61.obj o62.obj o63.obj o64.obj o65.obj o66.obj o67.obj o68.obj o69.obj o70.obj o71.obj o72.obj o73.obj o74.obj o75.obj o76.obj o77.obj o78.obj o79.obj o80.obj o81.obj o82.obj o83.obj o84.obj o85.obj o86.obj o87.obj o88.obj o89.obj o90.obj o91.obj o92.obj o93.obj o94.obj o95.obj o96.obj o97.obj o98.obj o99.obj o100.obj o101.obj o102.obj o103.obj o104.obj o105.obj o106.obj o107.obj o108.obj o109.obj o110.obj l0.a l1.a l2.a l3.a l4.a l5.a l6.a l7.a l8.a l9.a l10.a l11.a o111.obj
            ;;
        'RESIDENT_JP_ARCADE')
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x8005d210;
  .text : {
     _ftext = . ;
    *(.init)
     eprol  =  .;
    *(.text)
    PROVIDE (__runtime_reloc_start = .);
    *(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    *(.fini)
     etext  =  .;
     _etext  =  .;
  }
  . = .;
  .rdata : {
    *(.rdata)
  }
   _fdata = ALIGN(16);
  .data : {
    *(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 : {
    *(.lit8)
  }
  .lit4 : {
    *(.lit4)
  }
  .sdata : {
    *(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x801c9800;
   _fbss = .;
  .sbss . : {
    *(.sbss)
    *(.scommon)
  }
  .bss ALIGN(4) : {
    *(.bss)
    *(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' '-e' '_start' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj o51.obj o52.obj o53.obj o54.obj o55.obj o56.obj o57.obj o58.obj o59.obj o60.obj o61.obj o62.obj o63.obj o64.obj o65.obj o66.obj o67.obj o68.obj o69.obj o70.obj o71.obj o72.obj o73.obj o74.obj o75.obj o76.obj o77.obj o78.obj o79.obj o80.obj o81.obj o82.obj o83.obj o84.obj o85.obj o86.obj o87.obj o88.obj o89.obj o90.obj o91.obj o92.obj o93.obj o94.obj o95.obj o96.obj o97.obj o98.obj o99.obj o100.obj o101.obj o102.obj o103.obj o104.obj o105.obj o106.obj o107.obj o108.obj o109.obj o110.obj l0.a l1.a l2.a l3.a l4.a l5.a l6.a l7.a l8.a l9.a l10.a l11.a o111.obj
            ;;
        'RESIDENT_EU_SIM')
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x8005d640;
  .text : {
     _ftext = . ;
    *(.init)
     eprol  =  .;
    *(.text)
    PROVIDE (__runtime_reloc_start = .);
    *(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    *(.fini)
     etext  =  .;
     _etext  =  .;
  }
  . = .;
  .rdata : {
    *(.rdata)
  }
   _fdata = ALIGN(16);
  .data : {
    *(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 : {
    *(.lit8)
  }
  .lit4 : {
    *(.lit4)
  }
  .sdata : {
    *(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x801c93e0;
   _fbss = .;
  .sbss . : {
    *(.sbss)
    *(.scommon)
  }
  .bss ALIGN(4) : {
    *(.bss)
    *(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' '-e' '_start' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj o51.obj o52.obj o53.obj o54.obj o55.obj o56.obj o57.obj o58.obj o59.obj o60.obj o61.obj o62.obj o63.obj o64.obj o65.obj o66.obj o67.obj o68.obj o69.obj o70.obj o71.obj o72.obj o73.obj o74.obj o75.obj o76.obj o77.obj o78.obj o79.obj o80.obj o81.obj o82.obj o83.obj o84.obj o85.obj o86.obj o87.obj o88.obj o89.obj o90.obj o91.obj o92.obj o93.obj o94.obj o95.obj o96.obj o97.obj o98.obj o99.obj o100.obj o101.obj o102.obj o103.obj o104.obj o105.obj o106.obj o107.obj o108.obj o109.obj o110.obj l0.a l1.a l2.a l3.a l4.a l5.a l6.a l7.a l8.a l9.a l10.a l11.a o111.obj
            ;;
        'RESIDENT_EU_ARCADE')
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x8005d640;
  .text : {
     _ftext = . ;
    *(.init)
     eprol  =  .;
    *(.text)
    PROVIDE (__runtime_reloc_start = .);
    *(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    *(.fini)
     etext  =  .;
     _etext  =  .;
  }
  . = .;
  .rdata : {
    *(.rdata)
  }
   _fdata = ALIGN(16);
  .data : {
    *(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 : {
    *(.lit8)
  }
  .lit4 : {
    *(.lit4)
  }
  .sdata : {
    *(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x801c93e0;
   _fbss = .;
  .sbss . : {
    *(.sbss)
    *(.scommon)
  }
  .bss ALIGN(4) : {
    *(.bss)
    *(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' '-e' '_start' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj o51.obj o52.obj o53.obj o54.obj o55.obj o56.obj o57.obj o58.obj o59.obj o60.obj o61.obj o62.obj o63.obj o64.obj o65.obj o66.obj o67.obj o68.obj o69.obj o70.obj o71.obj o72.obj o73.obj o74.obj o75.obj o76.obj o77.obj o78.obj o79.obj o80.obj o81.obj o82.obj o83.obj o84.obj o85.obj o86.obj o87.obj o88.obj o89.obj o90.obj o91.obj o92.obj o93.obj o94.obj o95.obj o96.obj o97.obj o98.obj o99.obj o100.obj o101.obj o102.obj o103.obj o104.obj o105.obj o106.obj o107.obj o108.obj o109.obj o110.obj l0.a l1.a l2.a l3.a l4.a l5.a l6.a l7.a l8.a l9.a l10.a l11.a o111.obj
            ;;
        'OVL0_RACE')
            mv o0.obj g0_o0.obj
            mv o1.obj g0_o1.obj
            mv o2.obj g0_o2.obj
            mv o3.obj g0_o3.obj
            mv o4.obj g0_o4.obj
            mv o5.obj g0_o5.obj
            mv o6.obj g0_o6.obj
            mv o7.obj g0_o7.obj
            mv o8.obj g0_o8.obj
            mv o9.obj g0_o9.obj
            mv o10.obj g0_o10.obj
            mv o11.obj g0_o11.obj
            mv o12.obj g0_o12.obj
            mv o13.obj g0_o13.obj
            mv o14.obj g0_o14.obj
            mv o15.obj g0_o15.obj
            mv o16.obj g0_o16.obj
            mv o17.obj g0_o17.obj
            mv o18.obj g0_o18.obj
            mv o19.obj g0_o19.obj
            mv o20.obj g0_o20.obj
            mv o21.obj g0_o21.obj
            mv o22.obj g0_o22.obj
            mv o23.obj g0_o23.obj
            mv o24.obj g0_o24.obj
            mv o25.obj g0_o25.obj
            mv o26.obj g0_o26.obj
            mv o27.obj g1_o27.obj
            mv o28.obj g1_o28.obj
            mv o29.obj g1_o29.obj
            mv o30.obj g1_o30.obj
            mv o31.obj g1_o31.obj
            mv o32.obj g1_o32.obj
            mv o33.obj g1_o33.obj
            mv o34.obj g1_o34.obj
            mv o35.obj g1_o35.obj
            mv o36.obj g1_o36.obj
            mv o37.obj g1_o37.obj
            mv o38.obj g1_o38.obj
            mv o39.obj g1_o39.obj
            mv o40.obj g1_o40.obj
            mv o41.obj g1_o41.obj
            mv o42.obj g2_o42.obj
            mv o43.obj g2_o43.obj
            mv o44.obj g2_o44.obj
            mv o45.obj g2_o45.obj
            mv o46.obj g2_o46.obj
            mv o47.obj g2_o47.obj
            mv o48.obj g2_o48.obj
            mv o49.obj g2_o49.obj
            mv o50.obj g2_o50.obj
            mv o51.obj g2_o51.obj
            mv o52.obj g2_o52.obj
            mv o53.obj g2_o53.obj
            mv o54.obj g2_o54.obj
            mv o55.obj g2_o55.obj
            mv o56.obj g2_o56.obj
            mv o57.obj g2_o57.obj
            mv o58.obj g2_o58.obj
            mv o59.obj g2_o59.obj
            mv o60.obj g2_o60.obj
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x80010000;
  .text : {
     _ftext = . ;
    g0_*(.init)
     eprol  =  .;
    g0_*(.text)
    PROVIDE (__runtime_reloc_start = .);
    g0_*(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    g0_*(.fini)
     etext  =  .;
     _etext  =  .;
  }
  .rdata ALIGN(4) : {
    g0_*(.rdata)
    g0_*(.rodata)
  }
   _fdata = ALIGN(16);
  .data ALIGN(4) : {
    g0_*(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 ALIGN(4) : {
    g0_*(.lit8)
  }
  .lit4 ALIGN(4) : {
    g0_*(.lit4)
  }
  .sdata ALIGN(4) : {
    g0_*(.sdata)
  }
  .text1 ALIGN(4) : {
    g1_*(.init)
    g1_*(.text)
    g1_*(.rel.sdata)
    g1_*(.fini)
  }
  .rdata1 ALIGN(4) : {
    g1_*(.rdata)
    g1_*(.rodata)
  }
  .data1 ALIGN(4) : {
    g1_*(.data)
  }
  .lit8_1 ALIGN(4) : {
    g1_*(.lit8)
  }
  .lit4_1 ALIGN(4) : {
    g1_*(.lit4)
  }
  .sdata1 ALIGN(4) : {
    g1_*(.sdata)
  }
  .text2 ALIGN(4) : {
    g2_*(.init)
    g2_*(.text)
    g2_*(.rel.sdata)
    g2_*(.fini)
  }
  .rdata2 ALIGN(4) : {
    g2_*(.rdata)
    g2_*(.rodata)
  }
  .data2 ALIGN(4) : {
    g2_*(.data)
  }
  .lit8_2 ALIGN(4) : {
    g2_*(.lit8)
  }
  .lit4_2 ALIGN(4) : {
    g2_*(.lit4)
  }
  .sdata2 ALIGN(4) : {
    g2_*(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x800a8d5c;
   _fbss = .;
  .sbss . : {
    g0_*(.sbss)
    g0_*(.scommon)
  }
  .bss ALIGN(4) : {
    g0_*(.bss)
    g0_*(COMMON)
  }
  .sbss1 ALIGN(4) : {
    g1_*(.sbss)
    g1_*(.scommon)
  }
  .bss1 ALIGN(4) : {
    g1_*(.bss)
    g1_*(COMMON)
  }
  .sbss2 ALIGN(4) : {
    g2_*(.sbss)
    g2_*(.scommon)
  }
  .bss2 ALIGN(4) : {
    g2_*(.bss)
    g2_*(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' -Map out.map -o out.ecoff g0_o0.obj g0_o1.obj g0_o2.obj g0_o3.obj g0_o4.obj g0_o5.obj g0_o6.obj g0_o7.obj g0_o8.obj g0_o9.obj g0_o10.obj g0_o11.obj g0_o12.obj g0_o13.obj g0_o14.obj g0_o15.obj g0_o16.obj g0_o17.obj g0_o18.obj g0_o19.obj g0_o20.obj g0_o21.obj g0_o22.obj g0_o23.obj g0_o24.obj g0_o25.obj g0_o26.obj g1_o27.obj g1_o28.obj g1_o29.obj g1_o30.obj g1_o31.obj g1_o32.obj g1_o33.obj g1_o34.obj g1_o35.obj g1_o36.obj g1_o37.obj g1_o38.obj g1_o39.obj g1_o40.obj g1_o41.obj g2_o42.obj g2_o43.obj g2_o44.obj g2_o45.obj g2_o46.obj g2_o47.obj g2_o48.obj g2_o49.obj g2_o50.obj g2_o51.obj g2_o52.obj g2_o53.obj g2_o54.obj g2_o55.obj g2_o56.obj g2_o57.obj g2_o58.obj g2_o59.obj g2_o60.obj
            ;;
        'OVL0_RACE_US_ARCADE')
            mv o0.obj g0_o0.obj
            mv o1.obj g0_o1.obj
            mv o2.obj g0_o2.obj
            mv o3.obj g0_o3.obj
            mv o4.obj g0_o4.obj
            mv o5.obj g0_o5.obj
            mv o6.obj g0_o6.obj
            mv o7.obj g0_o7.obj
            mv o8.obj g0_o8.obj
            mv o9.obj g0_o9.obj
            mv o10.obj g0_o10.obj
            mv o11.obj g0_o11.obj
            mv o12.obj g0_o12.obj
            mv o13.obj g0_o13.obj
            mv o14.obj g0_o14.obj
            mv o15.obj g0_o15.obj
            mv o16.obj g0_o16.obj
            mv o17.obj g0_o17.obj
            mv o18.obj g0_o18.obj
            mv o19.obj g0_o19.obj
            mv o20.obj g0_o20.obj
            mv o21.obj g0_o21.obj
            mv o22.obj g0_o22.obj
            mv o23.obj g0_o23.obj
            mv o24.obj g0_o24.obj
            mv o25.obj g0_o25.obj
            mv o26.obj g0_o26.obj
            mv o27.obj g1_o27.obj
            mv o28.obj g1_o28.obj
            mv o29.obj g1_o29.obj
            mv o30.obj g1_o30.obj
            mv o31.obj g1_o31.obj
            mv o32.obj g1_o32.obj
            mv o33.obj g1_o33.obj
            mv o34.obj g1_o34.obj
            mv o35.obj g1_o35.obj
            mv o36.obj g1_o36.obj
            mv o37.obj g1_o37.obj
            mv o38.obj g1_o38.obj
            mv o39.obj g1_o39.obj
            mv o40.obj g1_o40.obj
            mv o41.obj g1_o41.obj
            mv o42.obj g2_o42.obj
            mv o43.obj g2_o43.obj
            mv o44.obj g2_o44.obj
            mv o45.obj g2_o45.obj
            mv o46.obj g2_o46.obj
            mv o47.obj g2_o47.obj
            mv o48.obj g2_o48.obj
            mv o49.obj g2_o49.obj
            mv o50.obj g2_o50.obj
            mv o51.obj g2_o51.obj
            mv o52.obj g2_o52.obj
            mv o53.obj g2_o53.obj
            mv o54.obj g2_o54.obj
            mv o55.obj g2_o55.obj
            mv o56.obj g2_o56.obj
            mv o57.obj g2_o57.obj
            mv o58.obj g2_o58.obj
            mv o59.obj g2_o59.obj
            mv o60.obj g2_o60.obj
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x80010000;
  .text : {
     _ftext = . ;
    g0_*(.init)
     eprol  =  .;
    g0_*(.text)
    PROVIDE (__runtime_reloc_start = .);
    g0_*(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    g0_*(.fini)
     etext  =  .;
     _etext  =  .;
  }
  .rdata ALIGN(4) : {
    g0_*(.rdata)
    g0_*(.rodata)
  }
   _fdata = ALIGN(16);
  .data ALIGN(4) : {
    g0_*(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 ALIGN(4) : {
    g0_*(.lit8)
  }
  .lit4 ALIGN(4) : {
    g0_*(.lit4)
  }
  .sdata ALIGN(4) : {
    g0_*(.sdata)
  }
  .text1 ALIGN(4) : {
    g1_*(.init)
    g1_*(.text)
    g1_*(.rel.sdata)
    g1_*(.fini)
  }
  .rdata1 ALIGN(4) : {
    g1_*(.rdata)
    g1_*(.rodata)
  }
  .data1 ALIGN(4) : {
    g1_*(.data)
  }
  .lit8_1 ALIGN(4) : {
    g1_*(.lit8)
  }
  .lit4_1 ALIGN(4) : {
    g1_*(.lit4)
  }
  .sdata1 ALIGN(4) : {
    g1_*(.sdata)
  }
  .text2 ALIGN(4) : {
    g2_*(.init)
    g2_*(.text)
    g2_*(.rel.sdata)
    g2_*(.fini)
  }
  .rdata2 ALIGN(4) : {
    g2_*(.rdata)
    g2_*(.rodata)
  }
  .data2 ALIGN(4) : {
    g2_*(.data)
  }
  .lit8_2 ALIGN(4) : {
    g2_*(.lit8)
  }
  .lit4_2 ALIGN(4) : {
    g2_*(.lit4)
  }
  .sdata2 ALIGN(4) : {
    g2_*(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x800a8b04;
   _fbss = .;
  .sbss . : {
    g0_*(.sbss)
    g0_*(.scommon)
  }
  .bss ALIGN(4) : {
    g0_*(.bss)
    g0_*(COMMON)
  }
  .sbss1 ALIGN(4) : {
    g1_*(.sbss)
    g1_*(.scommon)
  }
  .bss1 ALIGN(4) : {
    g1_*(.bss)
    g1_*(COMMON)
  }
  .sbss2 ALIGN(4) : {
    g2_*(.sbss)
    g2_*(.scommon)
  }
  .bss2 ALIGN(4) : {
    g2_*(.bss)
    g2_*(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' -Map out.map -o out.ecoff g0_o0.obj g0_o1.obj g0_o2.obj g0_o3.obj g0_o4.obj g0_o5.obj g0_o6.obj g0_o7.obj g0_o8.obj g0_o9.obj g0_o10.obj g0_o11.obj g0_o12.obj g0_o13.obj g0_o14.obj g0_o15.obj g0_o16.obj g0_o17.obj g0_o18.obj g0_o19.obj g0_o20.obj g0_o21.obj g0_o22.obj g0_o23.obj g0_o24.obj g0_o25.obj g0_o26.obj g1_o27.obj g1_o28.obj g1_o29.obj g1_o30.obj g1_o31.obj g1_o32.obj g1_o33.obj g1_o34.obj g1_o35.obj g1_o36.obj g1_o37.obj g1_o38.obj g1_o39.obj g1_o40.obj g1_o41.obj g2_o42.obj g2_o43.obj g2_o44.obj g2_o45.obj g2_o46.obj g2_o47.obj g2_o48.obj g2_o49.obj g2_o50.obj g2_o51.obj g2_o52.obj g2_o53.obj g2_o54.obj g2_o55.obj g2_o56.obj g2_o57.obj g2_o58.obj g2_o59.obj g2_o60.obj
            ;;
        'OVL0_RACE_JP_SIM')
            mv o0.obj g0_o0.obj
            mv o1.obj g0_o1.obj
            mv o2.obj g0_o2.obj
            mv o3.obj g0_o3.obj
            mv o4.obj g0_o4.obj
            mv o5.obj g0_o5.obj
            mv o6.obj g0_o6.obj
            mv o7.obj g0_o7.obj
            mv o8.obj g0_o8.obj
            mv o9.obj g0_o9.obj
            mv o10.obj g0_o10.obj
            mv o11.obj g0_o11.obj
            mv o12.obj g0_o12.obj
            mv o13.obj g0_o13.obj
            mv o14.obj g0_o14.obj
            mv o15.obj g0_o15.obj
            mv o16.obj g0_o16.obj
            mv o17.obj g0_o17.obj
            mv o18.obj g0_o18.obj
            mv o19.obj g0_o19.obj
            mv o20.obj g0_o20.obj
            mv o21.obj g0_o21.obj
            mv o22.obj g0_o22.obj
            mv o23.obj g0_o23.obj
            mv o24.obj g0_o24.obj
            mv o25.obj g0_o25.obj
            mv o26.obj g0_o26.obj
            mv o27.obj g1_o27.obj
            mv o28.obj g1_o28.obj
            mv o29.obj g1_o29.obj
            mv o30.obj g1_o30.obj
            mv o31.obj g1_o31.obj
            mv o32.obj g1_o32.obj
            mv o33.obj g1_o33.obj
            mv o34.obj g1_o34.obj
            mv o35.obj g1_o35.obj
            mv o36.obj g1_o36.obj
            mv o37.obj g1_o37.obj
            mv o38.obj g1_o38.obj
            mv o39.obj g1_o39.obj
            mv o40.obj g1_o40.obj
            mv o41.obj g1_o41.obj
            mv o42.obj g2_o42.obj
            mv o43.obj g2_o43.obj
            mv o44.obj g2_o44.obj
            mv o45.obj g2_o45.obj
            mv o46.obj g2_o46.obj
            mv o47.obj g2_o47.obj
            mv o48.obj g2_o48.obj
            mv o49.obj g2_o49.obj
            mv o50.obj g2_o50.obj
            mv o51.obj g2_o51.obj
            mv o52.obj g2_o52.obj
            mv o53.obj g2_o53.obj
            mv o54.obj g2_o54.obj
            mv o55.obj g2_o55.obj
            mv o56.obj g2_o56.obj
            mv o57.obj g2_o57.obj
            mv o58.obj g2_o58.obj
            mv o59.obj g2_o59.obj
            mv o60.obj g2_o60.obj
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x80010000;
  .text : {
     _ftext = . ;
    g0_*(.init)
     eprol  =  .;
    g0_*(.text)
    PROVIDE (__runtime_reloc_start = .);
    g0_*(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    g0_*(.fini)
     etext  =  .;
     _etext  =  .;
  }
  .rdata ALIGN(4) : {
    g0_*(.rdata)
    g0_*(.rodata)
  }
   _fdata = ALIGN(16);
  .data ALIGN(4) : {
    g0_*(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 ALIGN(4) : {
    g0_*(.lit8)
  }
  .lit4 ALIGN(4) : {
    g0_*(.lit4)
  }
  .sdata ALIGN(4) : {
    g0_*(.sdata)
  }
  .text1 ALIGN(4) : {
    g1_*(.init)
    g1_*(.text)
    g1_*(.rel.sdata)
    g1_*(.fini)
  }
  .rdata1 ALIGN(4) : {
    g1_*(.rdata)
    g1_*(.rodata)
  }
  .data1 ALIGN(4) : {
    g1_*(.data)
  }
  .lit8_1 ALIGN(4) : {
    g1_*(.lit8)
  }
  .lit4_1 ALIGN(4) : {
    g1_*(.lit4)
  }
  .sdata1 ALIGN(4) : {
    g1_*(.sdata)
  }
  .text2 ALIGN(4) : {
    g2_*(.init)
    g2_*(.text)
    g2_*(.rel.sdata)
    g2_*(.fini)
  }
  .rdata2 ALIGN(4) : {
    g2_*(.rdata)
    g2_*(.rodata)
  }
  .data2 ALIGN(4) : {
    g2_*(.data)
  }
  .lit8_2 ALIGN(4) : {
    g2_*(.lit8)
  }
  .lit4_2 ALIGN(4) : {
    g2_*(.lit4)
  }
  .sdata2 ALIGN(4) : {
    g2_*(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x800a8bc4;
   _fbss = .;
  .sbss . : {
    g0_*(.sbss)
    g0_*(.scommon)
  }
  .bss ALIGN(4) : {
    g0_*(.bss)
    g0_*(COMMON)
  }
  .sbss1 ALIGN(4) : {
    g1_*(.sbss)
    g1_*(.scommon)
  }
  .bss1 ALIGN(4) : {
    g1_*(.bss)
    g1_*(COMMON)
  }
  .sbss2 ALIGN(4) : {
    g2_*(.sbss)
    g2_*(.scommon)
  }
  .bss2 ALIGN(4) : {
    g2_*(.bss)
    g2_*(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' -Map out.map -o out.ecoff g0_o0.obj g0_o1.obj g0_o2.obj g0_o3.obj g0_o4.obj g0_o5.obj g0_o6.obj g0_o7.obj g0_o8.obj g0_o9.obj g0_o10.obj g0_o11.obj g0_o12.obj g0_o13.obj g0_o14.obj g0_o15.obj g0_o16.obj g0_o17.obj g0_o18.obj g0_o19.obj g0_o20.obj g0_o21.obj g0_o22.obj g0_o23.obj g0_o24.obj g0_o25.obj g0_o26.obj g1_o27.obj g1_o28.obj g1_o29.obj g1_o30.obj g1_o31.obj g1_o32.obj g1_o33.obj g1_o34.obj g1_o35.obj g1_o36.obj g1_o37.obj g1_o38.obj g1_o39.obj g1_o40.obj g1_o41.obj g2_o42.obj g2_o43.obj g2_o44.obj g2_o45.obj g2_o46.obj g2_o47.obj g2_o48.obj g2_o49.obj g2_o50.obj g2_o51.obj g2_o52.obj g2_o53.obj g2_o54.obj g2_o55.obj g2_o56.obj g2_o57.obj g2_o58.obj g2_o59.obj g2_o60.obj
            ;;
        'OVL0_RACE_JP_ARCADE')
            mv o0.obj g0_o0.obj
            mv o1.obj g0_o1.obj
            mv o2.obj g0_o2.obj
            mv o3.obj g0_o3.obj
            mv o4.obj g0_o4.obj
            mv o5.obj g0_o5.obj
            mv o6.obj g0_o6.obj
            mv o7.obj g0_o7.obj
            mv o8.obj g0_o8.obj
            mv o9.obj g0_o9.obj
            mv o10.obj g0_o10.obj
            mv o11.obj g0_o11.obj
            mv o12.obj g0_o12.obj
            mv o13.obj g0_o13.obj
            mv o14.obj g0_o14.obj
            mv o15.obj g0_o15.obj
            mv o16.obj g0_o16.obj
            mv o17.obj g0_o17.obj
            mv o18.obj g0_o18.obj
            mv o19.obj g0_o19.obj
            mv o20.obj g0_o20.obj
            mv o21.obj g0_o21.obj
            mv o22.obj g0_o22.obj
            mv o23.obj g0_o23.obj
            mv o24.obj g0_o24.obj
            mv o25.obj g0_o25.obj
            mv o26.obj g0_o26.obj
            mv o27.obj g1_o27.obj
            mv o28.obj g1_o28.obj
            mv o29.obj g1_o29.obj
            mv o30.obj g1_o30.obj
            mv o31.obj g1_o31.obj
            mv o32.obj g1_o32.obj
            mv o33.obj g1_o33.obj
            mv o34.obj g1_o34.obj
            mv o35.obj g1_o35.obj
            mv o36.obj g1_o36.obj
            mv o37.obj g1_o37.obj
            mv o38.obj g1_o38.obj
            mv o39.obj g1_o39.obj
            mv o40.obj g1_o40.obj
            mv o41.obj g1_o41.obj
            mv o42.obj g2_o42.obj
            mv o43.obj g2_o43.obj
            mv o44.obj g2_o44.obj
            mv o45.obj g2_o45.obj
            mv o46.obj g2_o46.obj
            mv o47.obj g2_o47.obj
            mv o48.obj g2_o48.obj
            mv o49.obj g2_o49.obj
            mv o50.obj g2_o50.obj
            mv o51.obj g2_o51.obj
            mv o52.obj g2_o52.obj
            mv o53.obj g2_o53.obj
            mv o54.obj g2_o54.obj
            mv o55.obj g2_o55.obj
            mv o56.obj g2_o56.obj
            mv o57.obj g2_o57.obj
            mv o58.obj g2_o58.obj
            mv o59.obj g2_o59.obj
            mv o60.obj g2_o60.obj
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x80010000;
  .text : {
     _ftext = . ;
    g0_*(.init)
     eprol  =  .;
    g0_*(.text)
    PROVIDE (__runtime_reloc_start = .);
    g0_*(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    g0_*(.fini)
     etext  =  .;
     _etext  =  .;
  }
  .rdata ALIGN(4) : {
    g0_*(.rdata)
    g0_*(.rodata)
  }
   _fdata = ALIGN(16);
  .data ALIGN(4) : {
    g0_*(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 ALIGN(4) : {
    g0_*(.lit8)
  }
  .lit4 ALIGN(4) : {
    g0_*(.lit4)
  }
  .sdata ALIGN(4) : {
    g0_*(.sdata)
  }
  .text1 ALIGN(4) : {
    g1_*(.init)
    g1_*(.text)
    g1_*(.rel.sdata)
    g1_*(.fini)
  }
  .rdata1 ALIGN(4) : {
    g1_*(.rdata)
    g1_*(.rodata)
  }
  .data1 ALIGN(4) : {
    g1_*(.data)
  }
  .lit8_1 ALIGN(4) : {
    g1_*(.lit8)
  }
  .lit4_1 ALIGN(4) : {
    g1_*(.lit4)
  }
  .sdata1 ALIGN(4) : {
    g1_*(.sdata)
  }
  .text2 ALIGN(4) : {
    g2_*(.init)
    g2_*(.text)
    g2_*(.rel.sdata)
    g2_*(.fini)
  }
  .rdata2 ALIGN(4) : {
    g2_*(.rdata)
    g2_*(.rodata)
  }
  .data2 ALIGN(4) : {
    g2_*(.data)
  }
  .lit8_2 ALIGN(4) : {
    g2_*(.lit8)
  }
  .lit4_2 ALIGN(4) : {
    g2_*(.lit4)
  }
  .sdata2 ALIGN(4) : {
    g2_*(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x800a9554;
   _fbss = .;
  .sbss . : {
    g0_*(.sbss)
    g0_*(.scommon)
  }
  .bss ALIGN(4) : {
    g0_*(.bss)
    g0_*(COMMON)
  }
  .sbss1 ALIGN(4) : {
    g1_*(.sbss)
    g1_*(.scommon)
  }
  .bss1 ALIGN(4) : {
    g1_*(.bss)
    g1_*(COMMON)
  }
  .sbss2 ALIGN(4) : {
    g2_*(.sbss)
    g2_*(.scommon)
  }
  .bss2 ALIGN(4) : {
    g2_*(.bss)
    g2_*(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' -Map out.map -o out.ecoff g0_o0.obj g0_o1.obj g0_o2.obj g0_o3.obj g0_o4.obj g0_o5.obj g0_o6.obj g0_o7.obj g0_o8.obj g0_o9.obj g0_o10.obj g0_o11.obj g0_o12.obj g0_o13.obj g0_o14.obj g0_o15.obj g0_o16.obj g0_o17.obj g0_o18.obj g0_o19.obj g0_o20.obj g0_o21.obj g0_o22.obj g0_o23.obj g0_o24.obj g0_o25.obj g0_o26.obj g1_o27.obj g1_o28.obj g1_o29.obj g1_o30.obj g1_o31.obj g1_o32.obj g1_o33.obj g1_o34.obj g1_o35.obj g1_o36.obj g1_o37.obj g1_o38.obj g1_o39.obj g1_o40.obj g1_o41.obj g2_o42.obj g2_o43.obj g2_o44.obj g2_o45.obj g2_o46.obj g2_o47.obj g2_o48.obj g2_o49.obj g2_o50.obj g2_o51.obj g2_o52.obj g2_o53.obj g2_o54.obj g2_o55.obj g2_o56.obj g2_o57.obj g2_o58.obj g2_o59.obj g2_o60.obj
            ;;
        'OVL0_RACE_EU_SIM')
            mv o0.obj g0_o0.obj
            mv o1.obj g0_o1.obj
            mv o2.obj g0_o2.obj
            mv o3.obj g0_o3.obj
            mv o4.obj g0_o4.obj
            mv o5.obj g0_o5.obj
            mv o6.obj g0_o6.obj
            mv o7.obj g0_o7.obj
            mv o8.obj g0_o8.obj
            mv o9.obj g0_o9.obj
            mv o10.obj g0_o10.obj
            mv o11.obj g0_o11.obj
            mv o12.obj g0_o12.obj
            mv o13.obj g0_o13.obj
            mv o14.obj g0_o14.obj
            mv o15.obj g0_o15.obj
            mv o16.obj g0_o16.obj
            mv o17.obj g0_o17.obj
            mv o18.obj g0_o18.obj
            mv o19.obj g0_o19.obj
            mv o20.obj g0_o20.obj
            mv o21.obj g0_o21.obj
            mv o22.obj g0_o22.obj
            mv o23.obj g0_o23.obj
            mv o24.obj g0_o24.obj
            mv o25.obj g0_o25.obj
            mv o26.obj g0_o26.obj
            mv o27.obj g1_o27.obj
            mv o28.obj g1_o28.obj
            mv o29.obj g1_o29.obj
            mv o30.obj g1_o30.obj
            mv o31.obj g1_o31.obj
            mv o32.obj g1_o32.obj
            mv o33.obj g1_o33.obj
            mv o34.obj g1_o34.obj
            mv o35.obj g1_o35.obj
            mv o36.obj g1_o36.obj
            mv o37.obj g1_o37.obj
            mv o38.obj g1_o38.obj
            mv o39.obj g1_o39.obj
            mv o40.obj g1_o40.obj
            mv o41.obj g1_o41.obj
            mv o42.obj g2_o42.obj
            mv o43.obj g2_o43.obj
            mv o44.obj g2_o44.obj
            mv o45.obj g2_o45.obj
            mv o46.obj g2_o46.obj
            mv o47.obj g2_o47.obj
            mv o48.obj g2_o48.obj
            mv o49.obj g2_o49.obj
            mv o50.obj g2_o50.obj
            mv o51.obj g2_o51.obj
            mv o52.obj g2_o52.obj
            mv o53.obj g2_o53.obj
            mv o54.obj g2_o54.obj
            mv o55.obj g2_o55.obj
            mv o56.obj g2_o56.obj
            mv o57.obj g2_o57.obj
            mv o58.obj g2_o58.obj
            mv o59.obj g2_o59.obj
            mv o60.obj g2_o60.obj
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x80010000;
  .text : {
     _ftext = . ;
    g0_*(.init)
     eprol  =  .;
    g0_*(.text)
    PROVIDE (__runtime_reloc_start = .);
    g0_*(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    g0_*(.fini)
     etext  =  .;
     _etext  =  .;
  }
  .rdata ALIGN(4) : {
    g0_*(.rdata)
    g0_*(.rodata)
  }
   _fdata = ALIGN(16);
  .data ALIGN(4) : {
    g0_*(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 ALIGN(4) : {
    g0_*(.lit8)
  }
  .lit4 ALIGN(4) : {
    g0_*(.lit4)
  }
  .sdata ALIGN(4) : {
    g0_*(.sdata)
  }
  .text1 ALIGN(4) : {
    g1_*(.init)
    g1_*(.text)
    g1_*(.rel.sdata)
    g1_*(.fini)
  }
  .rdata1 ALIGN(4) : {
    g1_*(.rdata)
    g1_*(.rodata)
  }
  .data1 ALIGN(4) : {
    g1_*(.data)
  }
  .lit8_1 ALIGN(4) : {
    g1_*(.lit8)
  }
  .lit4_1 ALIGN(4) : {
    g1_*(.lit4)
  }
  .sdata1 ALIGN(4) : {
    g1_*(.sdata)
  }
  .text2 ALIGN(4) : {
    g2_*(.init)
    g2_*(.text)
    g2_*(.rel.sdata)
    g2_*(.fini)
  }
  .rdata2 ALIGN(4) : {
    g2_*(.rdata)
    g2_*(.rodata)
  }
  .data2 ALIGN(4) : {
    g2_*(.data)
  }
  .lit8_2 ALIGN(4) : {
    g2_*(.lit8)
  }
  .lit4_2 ALIGN(4) : {
    g2_*(.lit4)
  }
  .sdata2 ALIGN(4) : {
    g2_*(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x800a8d98;
   _fbss = .;
  .sbss . : {
    g0_*(.sbss)
    g0_*(.scommon)
  }
  .bss ALIGN(4) : {
    g0_*(.bss)
    g0_*(COMMON)
  }
  .sbss1 ALIGN(4) : {
    g1_*(.sbss)
    g1_*(.scommon)
  }
  .bss1 ALIGN(4) : {
    g1_*(.bss)
    g1_*(COMMON)
  }
  .sbss2 ALIGN(4) : {
    g2_*(.sbss)
    g2_*(.scommon)
  }
  .bss2 ALIGN(4) : {
    g2_*(.bss)
    g2_*(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' -Map out.map -o out.ecoff g0_o0.obj g0_o1.obj g0_o2.obj g0_o3.obj g0_o4.obj g0_o5.obj g0_o6.obj g0_o7.obj g0_o8.obj g0_o9.obj g0_o10.obj g0_o11.obj g0_o12.obj g0_o13.obj g0_o14.obj g0_o15.obj g0_o16.obj g0_o17.obj g0_o18.obj g0_o19.obj g0_o20.obj g0_o21.obj g0_o22.obj g0_o23.obj g0_o24.obj g0_o25.obj g0_o26.obj g1_o27.obj g1_o28.obj g1_o29.obj g1_o30.obj g1_o31.obj g1_o32.obj g1_o33.obj g1_o34.obj g1_o35.obj g1_o36.obj g1_o37.obj g1_o38.obj g1_o39.obj g1_o40.obj g1_o41.obj g2_o42.obj g2_o43.obj g2_o44.obj g2_o45.obj g2_o46.obj g2_o47.obj g2_o48.obj g2_o49.obj g2_o50.obj g2_o51.obj g2_o52.obj g2_o53.obj g2_o54.obj g2_o55.obj g2_o56.obj g2_o57.obj g2_o58.obj g2_o59.obj g2_o60.obj
            ;;
        'OVL0_RACE_EU_ARCADE')
            mv o0.obj g0_o0.obj
            mv o1.obj g0_o1.obj
            mv o2.obj g0_o2.obj
            mv o3.obj g0_o3.obj
            mv o4.obj g0_o4.obj
            mv o5.obj g0_o5.obj
            mv o6.obj g0_o6.obj
            mv o7.obj g0_o7.obj
            mv o8.obj g0_o8.obj
            mv o9.obj g0_o9.obj
            mv o10.obj g0_o10.obj
            mv o11.obj g0_o11.obj
            mv o12.obj g0_o12.obj
            mv o13.obj g0_o13.obj
            mv o14.obj g0_o14.obj
            mv o15.obj g0_o15.obj
            mv o16.obj g0_o16.obj
            mv o17.obj g0_o17.obj
            mv o18.obj g0_o18.obj
            mv o19.obj g0_o19.obj
            mv o20.obj g0_o20.obj
            mv o21.obj g0_o21.obj
            mv o22.obj g0_o22.obj
            mv o23.obj g0_o23.obj
            mv o24.obj g0_o24.obj
            mv o25.obj g0_o25.obj
            mv o26.obj g0_o26.obj
            mv o27.obj g1_o27.obj
            mv o28.obj g1_o28.obj
            mv o29.obj g1_o29.obj
            mv o30.obj g1_o30.obj
            mv o31.obj g1_o31.obj
            mv o32.obj g1_o32.obj
            mv o33.obj g1_o33.obj
            mv o34.obj g1_o34.obj
            mv o35.obj g1_o35.obj
            mv o36.obj g1_o36.obj
            mv o37.obj g1_o37.obj
            mv o38.obj g1_o38.obj
            mv o39.obj g1_o39.obj
            mv o40.obj g1_o40.obj
            mv o41.obj g1_o41.obj
            mv o42.obj g2_o42.obj
            mv o43.obj g2_o43.obj
            mv o44.obj g2_o44.obj
            mv o45.obj g2_o45.obj
            mv o46.obj g2_o46.obj
            mv o47.obj g2_o47.obj
            mv o48.obj g2_o48.obj
            mv o49.obj g2_o49.obj
            mv o50.obj g2_o50.obj
            mv o51.obj g2_o51.obj
            mv o52.obj g2_o52.obj
            mv o53.obj g2_o53.obj
            mv o54.obj g2_o54.obj
            mv o55.obj g2_o55.obj
            mv o56.obj g2_o56.obj
            mv o57.obj g2_o57.obj
            mv o58.obj g2_o58.obj
            mv o59.obj g2_o59.obj
            mv o60.obj g2_o60.obj
            cat <<'__LAYOUT_LD_EOF__' > layout.ld
OUTPUT_FORMAT("ecoff-littlemips", "ecoff-bigmips",
	      "ecoff-littlemips")
ENTRY(start)
SECTIONS
{
  . = 0x80010000;
  .text : {
     _ftext = . ;
    g0_*(.init)
     eprol  =  .;
    g0_*(.text)
    PROVIDE (__runtime_reloc_start = .);
    g0_*(.rel.sdata)
    PROVIDE (__runtime_reloc_stop = .);
    g0_*(.fini)
     etext  =  .;
     _etext  =  .;
  }
  .rdata ALIGN(4) : {
    g0_*(.rdata)
    g0_*(.rodata)
  }
   _fdata = ALIGN(16);
  .data ALIGN(4) : {
    g0_*(.data)
    CONSTRUCTORS
  }
   _gp = ALIGN(16) + 0x8000;
  .lit8 ALIGN(4) : {
    g0_*(.lit8)
  }
  .lit4 ALIGN(4) : {
    g0_*(.lit4)
  }
  .sdata ALIGN(4) : {
    g0_*(.sdata)
  }
  .text1 ALIGN(4) : {
    g1_*(.init)
    g1_*(.text)
    g1_*(.rel.sdata)
    g1_*(.fini)
  }
  .rdata1 ALIGN(4) : {
    g1_*(.rdata)
    g1_*(.rodata)
  }
  .data1 ALIGN(4) : {
    g1_*(.data)
  }
  .lit8_1 ALIGN(4) : {
    g1_*(.lit8)
  }
  .lit4_1 ALIGN(4) : {
    g1_*(.lit4)
  }
  .sdata1 ALIGN(4) : {
    g1_*(.sdata)
  }
  .text2 ALIGN(4) : {
    g2_*(.init)
    g2_*(.text)
    g2_*(.rel.sdata)
    g2_*(.fini)
  }
  .rdata2 ALIGN(4) : {
    g2_*(.rdata)
    g2_*(.rodata)
  }
  .data2 ALIGN(4) : {
    g2_*(.data)
  }
  .lit8_2 ALIGN(4) : {
    g2_*(.lit8)
  }
  .lit4_2 ALIGN(4) : {
    g2_*(.lit4)
  }
  .sdata2 ALIGN(4) : {
    g2_*(.sdata)
  }
   edata  =  .;
   _edata  =  .;
  . = 0x800a8d98;
   _fbss = .;
  .sbss . : {
    g0_*(.sbss)
    g0_*(.scommon)
  }
  .bss ALIGN(4) : {
    g0_*(.bss)
    g0_*(COMMON)
  }
  .sbss1 ALIGN(4) : {
    g1_*(.sbss)
    g1_*(.scommon)
  }
  .bss1 ALIGN(4) : {
    g1_*(.bss)
    g1_*(COMMON)
  }
  .sbss2 ALIGN(4) : {
    g2_*(.sbss)
    g2_*(.scommon)
  }
  .bss2 ALIGN(4) : {
    g2_*(.bss)
    g2_*(COMMON)
  }
   end = .;
   _end = .;
}
__LAYOUT_LD_EOF__
            run_tool "$1" "$2" '-N' '-G' '8' '-T' 'layout.ld' -Map out.map -o out.ecoff g0_o0.obj g0_o1.obj g0_o2.obj g0_o3.obj g0_o4.obj g0_o5.obj g0_o6.obj g0_o7.obj g0_o8.obj g0_o9.obj g0_o10.obj g0_o11.obj g0_o12.obj g0_o13.obj g0_o14.obj g0_o15.obj g0_o16.obj g0_o17.obj g0_o18.obj g0_o19.obj g0_o20.obj g0_o21.obj g0_o22.obj g0_o23.obj g0_o24.obj g0_o25.obj g0_o26.obj g1_o27.obj g1_o28.obj g1_o29.obj g1_o30.obj g1_o31.obj g1_o32.obj g1_o33.obj g1_o34.obj g1_o35.obj g1_o36.obj g1_o37.obj g1_o38.obj g1_o39.obj g1_o40.obj g1_o41.obj g2_o42.obj g2_o43.obj g2_o44.obj g2_o45.obj g2_o46.obj g2_o47.obj g2_o48.obj g2_o49.obj g2_o50.obj g2_o51.obj g2_o52.obj g2_o53.obj g2_o54.obj g2_o55.obj g2_o56.obj g2_o57.obj g2_o58.obj g2_o59.obj g2_o60.obj
            ;;
        'OVL1_TITLE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d5c' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj ;;
        'OVL1_TITLE_US_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8b04' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj ;;
        'OVL1_TITLE_JP_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8bc4' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj ;;
        'OVL1_TITLE_JP_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a9554' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj ;;
        'OVL1_TITLE_EU_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj ;;
        'OVL1_TITLE_EU_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj o41.obj o42.obj o43.obj o44.obj o45.obj o46.obj o47.obj o48.obj o49.obj o50.obj ;;
        'OVL2_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d5c' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj ;;
        'OVL2_ARCADE_US_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8b04' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj ;;
        'OVL2_ARCADE_JP_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8bc4' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj ;;
        'OVL2_ARCADE_JP_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a9554' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj ;;
        'OVL2_ARCADE_EU_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj ;;
        'OVL2_ARCADE_EU_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj o28.obj o29.obj o30.obj o31.obj o32.obj o33.obj o34.obj o35.obj o36.obj o37.obj o38.obj o39.obj o40.obj ;;
        'OVL3_CARPREP') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d5c' -Map out.map -o out.ecoff o0.obj o1.obj ;;
        'OVL3_CARPREP_US_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8b04' -Map out.map -o out.ecoff o0.obj o1.obj ;;
        'OVL3_CARPREP_JP_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8bc4' -Map out.map -o out.ecoff o0.obj o1.obj ;;
        'OVL3_CARPREP_JP_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a9554' -Map out.map -o out.ecoff o0.obj o1.obj ;;
        'OVL3_CARPREP_EU') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj ;;
        'OVL4_GTMENU') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d5c' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj ;;
        'OVL4_GTMENU_US_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8b04' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj ;;
        'OVL4_GTMENU_JP_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8bc4' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj ;;
        'OVL4_GTMENU_JP_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a9554' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj ;;
        'OVL4_GTMENU_EU_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj ;;
        'OVL4_GTMENU_EU_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj o22.obj o23.obj o24.obj o25.obj o26.obj o27.obj ;;
        'OVL5_MOVIE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d5c' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj ;;
        'OVL5_MOVIE_US_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8b04' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj ;;
        'OVL5_MOVIE_JP_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8bc4' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj ;;
        'OVL5_MOVIE_JP_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a9554' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj ;;
        'OVL5_MOVIE_EU_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj ;;
        'OVL5_MOVIE_EU_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj ;;
        'BOOT') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d5c' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj ;;
        'BOOT_US_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8b04' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj ;;
        'BOOT_JP_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8bc4' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj ;;
        'BOOT_JP_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a9554' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj ;;
        'BOOT_EU_SIM') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj ;;
        'BOOT_EU_ARCADE') run_tool "$1" "$2" '-N' '-G' '0' '-Ttext' '0x80010000' '-Tbss' '0x800a8d98' -Map out.map -o out.ecoff o0.obj o1.obj o2.obj o3.obj o4.obj o5.obj o6.obj o7.obj o8.obj o9.obj o10.obj o11.obj o12.obj o13.obj o14.obj o15.obj o16.obj o17.obj o18.obj o19.obj o20.obj o21.obj ;;
        *) echo "error: no GNU link recipe for $3" >&2; return 1 ;;
    esac
}

usage() {
    cat <<'EOF'
Usage: sh build.sh [--build-dir DIR] [--report DIR] [PROGRAM...]

Environment variables (one per PsyQ kit release):
  PSYQ_4_4         Root directory of psyq-4.4 (holds PSX/INCLUDE and tools)
  GNU_LD_2_9_1_ECOFF_ALIGN4 Root directory of the matching PsyQ kit
  PSYQ_4_6         Root directory of the matching PsyQ kit
  PSYQ_ROOTS       Optional space-separated extra kit directories to search
  PSYQ_ROOTS_LINES Optional extra kit paths, one per line; overrides PSYQ_ROOTS
  GNU_AS           GNU MIPS assembler executable (default: mipsel-unknown-elf-as)

Retail executables (for data arrays / stated sections):
  RESIDENT_EXE     Path to retail SCUS_944.88 (RESIDENT)
  RESIDENT_US_ARCADE_EXE Path to retail SCUS_944.55 (RESIDENT_US_ARCADE)
  RESIDENT_JP_SIM_EXE Path to retail SCPS_101.17 (RESIDENT_JP_SIM)
  RESIDENT_JP_ARCADE_EXE Path to retail SCPS_101.16 (RESIDENT_JP_ARCADE)
  RESIDENT_EU_SIM_EXE Path to retail SCES_123.80 (RESIDENT_EU_SIM)
  RESIDENT_EU_ARCADE_EXE Path to retail SCES_023.80 (RESIDENT_EU_ARCADE)
  OVL0_RACE_EXE    Path to retail OVL0_RACE.bin (OVL0_RACE)
  OVL0_RACE_US_ARCADE_EXE Path to retail OVL0_RACE.bin (OVL0_RACE_US_ARCADE)
  OVL0_RACE_JP_SIM_EXE Path to retail OVL0_RACE.bin (OVL0_RACE_JP_SIM)
  OVL0_RACE_JP_ARCADE_EXE Path to retail OVL0_RACE.bin (OVL0_RACE_JP_ARCADE)
  OVL0_RACE_EU_SIM_EXE Path to retail OVL0_RACE.bin (OVL0_RACE_EU_SIM)
  OVL0_RACE_EU_ARCADE_EXE Path to retail OVL0_RACE.bin (OVL0_RACE_EU_ARCADE)
  OVL1_TITLE_EXE   Path to retail OVL1_TITLE.bin (OVL1_TITLE)
  OVL1_TITLE_US_ARCADE_EXE Path to retail OVL1_TITLE.bin (OVL1_TITLE_US_ARCADE)
  OVL1_TITLE_JP_SIM_EXE Path to retail OVL1_TITLE.bin (OVL1_TITLE_JP_SIM)
  OVL1_TITLE_JP_ARCADE_EXE Path to retail OVL1_TITLE.bin (OVL1_TITLE_JP_ARCADE)
  OVL1_TITLE_EU_SIM_EXE Path to retail OVL1_TITLE.bin (OVL1_TITLE_EU_SIM)
  OVL1_TITLE_EU_ARCADE_EXE Path to retail OVL1_TITLE.bin (OVL1_TITLE_EU_ARCADE)
  OVL2_ARCADE_EXE  Path to retail OVL2_ARCADE.bin (OVL2_ARCADE)
  OVL2_ARCADE_US_ARCADE_EXE Path to retail OVL2_ARCADE.bin (OVL2_ARCADE_US_ARCADE)
  OVL2_ARCADE_JP_SIM_EXE Path to retail OVL2_ARCADE.bin (OVL2_ARCADE_JP_SIM)
  OVL2_ARCADE_JP_ARCADE_EXE Path to retail OVL2_ARCADE.bin (OVL2_ARCADE_JP_ARCADE)
  OVL2_ARCADE_EU_SIM_EXE Path to retail OVL2_ARCADE.bin (OVL2_ARCADE_EU_SIM)
  OVL2_ARCADE_EU_ARCADE_EXE Path to retail OVL2_ARCADE.bin (OVL2_ARCADE_EU_ARCADE)
  OVL3_CARPREP_EXE Path to retail OVL3_CARPREP.bin (OVL3_CARPREP)
  OVL3_CARPREP_US_ARCADE_EXE Path to retail OVL3_CARPREP.bin (OVL3_CARPREP_US_ARCADE)
  OVL3_CARPREP_JP_SIM_EXE Path to retail OVL3_CARPREP.bin (OVL3_CARPREP_JP_SIM)
  OVL3_CARPREP_JP_ARCADE_EXE Path to retail OVL3_CARPREP.bin (OVL3_CARPREP_JP_ARCADE)
  OVL3_CARPREP_EU_EXE Path to retail OVL3_CARPREP.bin (OVL3_CARPREP_EU)
  OVL4_GTMENU_EXE  Path to retail OVL4_GTMENU.bin (OVL4_GTMENU)
  OVL4_GTMENU_US_ARCADE_EXE Path to retail OVL4_GTMENU.bin (OVL4_GTMENU_US_ARCADE)
  OVL4_GTMENU_JP_SIM_EXE Path to retail OVL4_GTMENU.bin (OVL4_GTMENU_JP_SIM)
  OVL4_GTMENU_JP_ARCADE_EXE Path to retail OVL4_GTMENU.bin (OVL4_GTMENU_JP_ARCADE)
  OVL4_GTMENU_EU_SIM_EXE Path to retail OVL4_GTMENU.bin (OVL4_GTMENU_EU_SIM)
  OVL4_GTMENU_EU_ARCADE_EXE Path to retail OVL4_GTMENU.bin (OVL4_GTMENU_EU_ARCADE)
  OVL5_MOVIE_EXE   Path to retail OVL5_MOVIE.bin (OVL5_MOVIE)
  OVL5_MOVIE_US_ARCADE_EXE Path to retail OVL5_MOVIE.bin (OVL5_MOVIE_US_ARCADE)
  OVL5_MOVIE_JP_SIM_EXE Path to retail OVL5_MOVIE.bin (OVL5_MOVIE_JP_SIM)
  OVL5_MOVIE_JP_ARCADE_EXE Path to retail OVL5_MOVIE.bin (OVL5_MOVIE_JP_ARCADE)
  OVL5_MOVIE_EU_SIM_EXE Path to retail OVL5_MOVIE.bin (OVL5_MOVIE_EU_SIM)
  OVL5_MOVIE_EU_ARCADE_EXE Path to retail OVL5_MOVIE.bin (OVL5_MOVIE_EU_ARCADE)
  BOOT_EXE         Path to retail BOOT.bin (BOOT)
  BOOT_US_ARCADE_EXE Path to retail BOOT.bin (BOOT_US_ARCADE)
  BOOT_JP_SIM_EXE  Path to retail BOOT.bin (BOOT_JP_SIM)
  BOOT_JP_ARCADE_EXE Path to retail BOOT.bin (BOOT_JP_ARCADE)
  BOOT_EU_SIM_EXE  Path to retail BOOT.bin (BOOT_EU_SIM)
  BOOT_EU_ARCADE_EXE Path to retail BOOT.bin (BOOT_EU_ARCADE)
  ORIG_DIR         Optional directory searched for the retail executable(s)

Runners (on non-Windows hosts or for DOS tools):
  WIN32_RUNNER     Command prefix to run a Win32 executable (default: native on Windows).
                   Interface: $WIN32_RUNNER <exe> [args...] executed in the current directory.

Options:
  --build-dir DIR  Working/output directory (default: ./build-verify)
  --report DIR     Copy committed match reports after every executable passes SHA-256
  PROGRAM...       Build only the named program(s), executable(s), or build(s); default builds all
EOF
}

export MSYS_NO_PATHCONV=1
export MSYS2_ARG_CONV_EXCL='*'
unset C_INCLUDE_PATH CPLUS_INCLUDE_PATH GCC_EXEC_PREFIX COMPILER_PATH SN_PATH PSYQ_PATH

IS_WINDOWS=0
case "$(uname -s 2>/dev/null || echo unknown)" in
    MINGW*|MSYS*|CYGWIN*) IS_WINDOWS=1 ;;
    *) [ "${OS:-}" = "Windows_NT" ] && IS_WINDOWS=1 ;;
esac

host_path() {
    if [ "$IS_WINDOWS" = "1" ] && command -v cygpath >/dev/null 2>&1; then
        cygpath -w "$1"
    else
        printf '%s\n' "$1"
    fi
}

# Resolve a directory to its physical absolute path with CDPATH suppressed so
# build, tool, header, and kit-library paths survive per-unit and link cwd changes.
resolve_physical_dir() (
    [ -n "${1:-}" ] || exit 1
    case "$1" in -*) set -- "./$1" ;; esac
    CDPATH= cd -P "$1" && pwd -P
)

file_sha256() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | awk '{print tolower($1)}'
    elif command -v shasum >/dev/null 2>&1; then
        shasum -a 256 "$1" | awk '{print tolower($1)}'
    else
        echo "error: sha256sum or shasum is required" >&2
        exit 1
    fi
}

run_win32() {
    if [ -n "${WIN32_RUNNER:-}" ]; then
        # shellcheck disable=SC2086
        $WIN32_RUNNER "$@"
    elif [ "$IS_WINDOWS" = "1" ]; then
        "$@"
    else
        echo "error: Win32 tool requires WIN32_RUNNER on this host (interface: \$WIN32_RUNNER <exe> [args...] in cwd)" >&2
        exit 1
    fi
}

run_dos() {
    _dos_prog="$(host_path "$1")" || return
    shift
    if [ -n "${DOS_RUNNER_BIN:-}" ]; then
        # shellcheck disable=SC2086
        "$DOS_RUNNER_BIN" ${DOS_RUNNER_ARGS:-} "$_dos_prog" "$@"
    elif [ -n "${DOS_RUNNER:-}" ]; then
        # shellcheck disable=SC2086
        $DOS_RUNNER "$_dos_prog" "$@"
    else
        echo "error: DOS tool requires DOS_RUNNER or DOS_RUNNER_BIN" >&2
        exit 1
    fi
}

run_tool() {
    _os="$1"; shift
    if [ "$_os" = "dos" ]; then
        run_dos "$@"
    else
        run_win32 "$@"
    fi
}

run_direct_cc() {
    if [ -n "${CC_RUNNER:-}" ]; then
        # shellcheck disable=SC2086
        $CC_RUNNER "$@"
    else
        "$@"
    fi
}

run_external_tool() {
    _et_var="$1" _et_pers="$2"; shift 2
    eval "_et_cmd=\${${_et_var}:-}"
    if [ -z "$_et_cmd" ]; then
        echo "error: tool for $_et_pers requires $_et_var to be set" >&2
        exit 1
    fi
    # shellcheck disable=SC2086
    $_et_cmd "$@"
}

# Parse command-line arguments
BUILD_DIR="${BUILD_DIR:-}"
REPORT_DIR=""
WANT_BUILDS=""
while [ "$#" -gt 0 ]; do
    case "$1" in
        -h|--help) usage; exit 0 ;;
        --build-dir) BUILD_DIR="$2"; shift 2 ;;
        --report) REPORT_DIR="$2"; shift 2 ;;
        -*) echo "error: unknown option $1" >&2; usage >&2; exit 2 ;;
        *) WANT_BUILDS="$WANT_BUILDS $1"; shift ;;
    esac
done

ROOT="$(pwd)"
[ -n "$BUILD_DIR" ] || BUILD_DIR="$ROOT/build-verify"
case "$BUILD_DIR" in -*) BUILD_DIR="./$BUILD_DIR" ;; esac
mkdir -p "$BUILD_DIR/tmp" "$BUILD_DIR/gen" "$BUILD_DIR/work" "$BUILD_DIR/out" "$BUILD_DIR/libobjs"
# Tools run from work or link subdirectories; every derived path stays rooted
# at the caller's selected build directory across those changes of directory.
BUILD_DIR="$(resolve_physical_dir "$BUILD_DIR")"
export TMPDIR="$(host_path "$BUILD_DIR/tmp")"

if [ "$NEEDS_DOS" = "1" ] && [ -z "${DOS_RUNNER_BIN:-}" ] && [ -z "${DOS_RUNNER:-}" ]; then
    echo "error: this target uses DOS period tools and requires DOS_RUNNER or DOS_RUNNER_BIN" >&2
    exit 1
fi

# Preserve quoted primary paths and the proof's exact alternate roots. The
# public PSYQ_ROOTS compatibility variable remains a space-separated list.
kit_root_lines() {
    _last="$1"; shift
    if [ "$#" -gt 0 ]; then
        printf '%s\n' "$@"
    fi
    if [ -n "${PSYQ_ROOTS_LINES:-}" ]; then
        printf '%s\n' "$PSYQ_ROOTS_LINES"
    else
        for _extra in ${PSYQ_ROOTS:-}; do
            printf '%s\n' "$_extra"
        done
    fi
    if [ -n "$_last" ]; then
        printf '%s\n' "$_last"
    fi
}

# Locate a tool by filename and SHA-256 across the given kit directories.
find_tool() {
    _fname="$1" _want="$2" _kvar="$3"; shift 3
    _listf="$BUILD_DIR/tmp/find_tool.list"
    _wrong=""
    while IFS= read -r _dir; do
        [ -n "$_dir" ] && [ -d "$_dir" ] || continue
        _dir=$(resolve_physical_dir "$_dir" 2>/dev/null) || continue
        find "$_dir" -type f -iname "$_fname" 2>/dev/null > "$_listf" || true
        while IFS= read -r _cand; do
            [ -n "$_cand" ] || continue
            _got=$(file_sha256 "$_cand")
            if [ "$_got" = "$_want" ]; then
                printf '%s\n' "$_cand"
                return 0
            fi
            _wrong="$_wrong $_cand($_got)"
        done < "$_listf"
    done <<KIT_ROOT_LINES
$(kit_root_lines "" "$@")
KIT_ROOT_LINES
    if [ -n "$_wrong" ]; then
        echo "error: $_fname expected sha256 $_want (set $_kvar), found mismatched:$_wrong" >&2
    else
        echo "error: $_fname (sha256 $_want) not found (set $_kvar, PSYQ_ROOTS_LINES or PSYQ_ROOTS)" >&2
    fi
    return 1
}

# Verify every required period tool by SHA-256
TOOL_ERR=0
TOOL_CPP_0=$(find_tool 'CPPPSX.EXE' 'ba19129fc31a1ea8f2c4dba9301b87dc76ee27650ed246dcf5037205e700643f' PSYQ_4_4 "${PSYQ_4_4:-}") || TOOL_ERR=1
TOOLOS_CPP_0=win32
TOOL_ASMPSX_1=$(find_tool 'ASMPSX.EXE' 'c4d686bd6ec9035b3b2295429e765f90b3d997a7f2666790008676ce4d0e85fa' PSYQ_4_4 "${PSYQ_4_4:-}") || TOOL_ERR=1
TOOLOS_ASMPSX_1=win32
TOOL_LINK_2=$(find_tool 'ld.exe' 'dde2f1c1c93dae8282eb875c12e8c634e737c0d3f61210656b696969115ab9aa' GNU_LD_2_9_1_ECOFF_ALIGN4 "${GNU_LD_2_9_1_ECOFF_ALIGN4:-}") || TOOL_ERR=1
TOOLOS_LINK_2=win32
TOOL_CC1_3=$(find_tool 'CC1PSX.EXE' '26eb8259fa3e077d1980eb1e0c942006752135953dd03173200bf99ef6f5b6c9' PSYQ_4_4 "${PSYQ_4_4:-}") || TOOL_ERR=1
TOOLOS_CC1_3=win32
TOOL_CC1PLUS_4=$(find_tool 'CC1PLPSX.EXE' '70319c94de27924f5720af361afd2aa7e6de051a7718e0c1a7f07b57fa92109c' PSYQ_4_4 "${PSYQ_4_4:-}") || TOOL_ERR=1
TOOLOS_CC1PLUS_4=win32
TOOL_CC1_5=$(find_tool 'CC1PSX.EXE' '0755e509f148b6018e97e89e798493af37c290a44fc97ecd1ec661182ed56e65' PSYQ_4_6 "${PSYQ_4_6:-}") || TOOL_ERR=1
TOOLOS_CC1_5=win32
[ "$TOOL_ERR" = "0" ] || { echo "error: one or more required period tools are missing or mismatched" >&2; exit 1; }

T_CPP="$TOOL_CPP_0"
T_ASMPSX="$TOOL_ASMPSX_1"
T_DMPSX=""
T_LINK="$TOOL_LINK_2"
T_LINK_OS="$TOOLOS_LINK_2"

eval "PRIMARY_KIT=\${PSYQ_4_4:-}"
INCLUDE_KIT="${PSYQ_4_6:-}"
SDK_INC=""
while IFS= read -r _root; do
    [ -n "$_root" ] && [ -d "$_root" ] || continue
    _root=$(resolve_physical_dir "$_root" 2>/dev/null) || continue
    for _sub in "PSX/INCLUDE" "psx/include" "INCLUDE" "include"; do
        if [ -d "$_root/$_sub" ]; then
            if _cand_inc=$(resolve_physical_dir "$_root/$_sub" 2>/dev/null); then
                SDK_INC="$_cand_inc"
                break 2
            fi
        fi
    done
done <<KIT_ROOT_LINES
$(kit_root_lines "" "$INCLUDE_KIT" "$PRIMARY_KIT")
KIT_ROOT_LINES
[ -n "$SDK_INC" ] || { echo "error: PSX/INCLUDE not found in configured SDK roots ($PRIMARY_KIT_VAR)" >&2; exit 1; }

HDR_ERR=0
while read -r _hsha _hrel; do
    [ -n "$_hsha" ] || continue
    _hfile="$SDK_INC/$_hrel"
    if [ ! -f "$_hfile" ]; then
        _hfile="$SDK_INC/$(printf '%s' "$_hrel" | tr '[:upper:]' '[:lower:]')"
    fi
    if [ ! -f "$_hfile" ]; then
        echo "error: missing SDK header $_hrel in $SDK_INC" >&2
        HDR_ERR=1
        continue
    fi
    _got=$(file_sha256 "$_hfile")
    if [ "$_got" != "$_hsha" ]; then
        echo "error: SDK header $_hrel sha256 $_got != $_hsha" >&2
        HDR_ERR=1
    fi
done < "$CONFIG_DIR/headers.sha256"
[ "$HDR_ERR" = "0" ] || exit 1
echo "Verified tools and SDK headers."

SDK_LIB=""
while IFS= read -r _root; do
    [ -n "$_root" ] && [ -d "$_root" ] || continue
    _root=$(resolve_physical_dir "$_root" 2>/dev/null) || continue
    for _sub in "PSX/LIB" "psx/lib" "LIB" "lib"; do
        if [ -d "$_root/$_sub" ]; then
            if _cand_lib=$(resolve_physical_dir "$_root/$_sub" 2>/dev/null); then
                SDK_LIB="$_cand_lib"
                break 2
            fi
        fi
    done
done <<KIT_ROOT_LINES
$(kit_root_lines "" "$PRIMARY_KIT")
KIT_ROOT_LINES
[ -n "$SDK_LIB" ] || { echo "error: PSX/LIB not found under $PRIMARY_KIT_VAR" >&2; exit 1; }

find_kit_lib() {
    _file="$1" _want="$2"
    _cand="$SDK_LIB/$_file"
    if [ ! -f "$_cand" ]; then
        _cand="$SDK_LIB/$(printf '%s' "$_file" | tr '[:upper:]' '[:lower:]')"
    fi
    [ -f "$_cand" ] || { echo "error: missing kit library $_file in $SDK_LIB" >&2; return 1; }
    _got=$(file_sha256 "$_cand")
    [ "$_got" = "$_want" ] || { echo "error: kit library $_file sha256 $_got != $_want" >&2; return 1; }
    printf '%s\n' "$_cand"
}

read_u32_le() {
    _ru_f="$1" _ru_off="$2"
    dd if="$_ru_f" bs=1 skip="$_ru_off" count=4 2>/dev/null | LC_ALL=C od -An -tx1 -v | awk '
    BEGIN { hex = "0123456789ABCDEF" }
    {
        for (i=1; i<=NF; i++) {
            s = toupper($i)
            b[n++] = (index(hex, substr(s,1,1))-1)*16 + (index(hex, substr(s,2,1))-1)
        }
    }
    END { printf "%.0f\n", b[0] + b[1]*256 + b[2]*65536 + b[3]*16777216 }
    '
}

extract_slice() {
    # sh has no locals: names of its own, so a caller's `_out` stays its own.
    _xs_in="$1" _xs_off="$2" _xs_sz="$3" _xs_out="$4"
    if [ "$_xs_sz" -eq 0 ]; then
        : > "$_xs_out"
        return 0
    fi
    _xs_bs=4096
    _xs_full=$((_xs_off / _xs_bs))
    _xs_rem=$((_xs_off % _xs_bs))
    if [ "$_xs_rem" -eq 0 ] && [ $((_xs_sz % _xs_bs)) -eq 0 ]; then
        dd if="$_xs_in" of="$_xs_out" bs="$_xs_bs" skip="$_xs_full" count=$((_xs_sz / _xs_bs)) 2>/dev/null
    else
        dd if="$_xs_in" of="$_xs_out" bs=1 skip="$_xs_off" count="$_xs_sz" 2>/dev/null
    fi
}

hex_to_dec() {
    awk -v h="$1" 'BEGIN {
        hex = "0123456789ABCDEF"
        sub(/^0[xX]/, "", h); h = toupper(h); v = 0
        for (i=1; i<=length(h); i++) v = v*16 + index(hex, substr(h,i,1)) - 1
        printf "%.0f\n", v
    }'
}

# Parse SN LNK v2 object -> EXP, DEF, COM, REF, SEC, PLACEHOLDER lines
inspect_sn_obj() {
    LC_ALL=C od -An -tx1 -v "$1" | LC_ALL=C awk '
    BEGIN {
        hex = "0123456789ABCDEF"
        for (i=0; i<16; i++) h[substr(hex, i+1, 1)] = i
        n = 0
    }
    function hb(s) { s = toupper(s); return h[substr(s,1,1)]*16 + h[substr(s,2,1)] }
    function u16(p) { return b[p] + b[p+1]*256 }
    function u32(p) { return b[p] + b[p+1]*256 + b[p+2]*65536 + b[p+3]*16777216 }
    function pstr(p,   len, s, k) {
        len = b[p]; s = ""
        for (k=1; k<=len; k++) s = s sprintf("%c", b[p+k])
        pstr_next = p + 1 + len
        return s
    }
    function skip_expr(p,   op) {
        op = b[p]; p++
        if (op == 0) return p + 4
        if (op <= 24) return p + 2
        p = skip_expr(p)
        return skip_expr(p)
    }
    { for (i=1; i<=NF; i++) b[n++] = hb($i) }
    END {
        if (n < 4 || b[0] != 76 || b[1] != 78 || b[2] != 75 || b[3] != 2) exit 1
        p = 4; cur_sec = -1; has_ph = 0; nexp = 0; nsec = 0
        while (p < n) {
            tag = b[p]; p++
            if (tag == 0) break
            else if (tag == 2) {
                len = u16(p); p += 2
                if (cur_sec in sec_name && sec_name[cur_sec] == ".text") {
                    base = sec_sz[cur_sec]
                    for (off = 0; off + 4 <= len; off++) {
                        if ((base + off) % 4 == 0) {
                            w = u32(p + off)
                            if (int(w / 67108864) == 0 && (w % 64) == 63) has_ph = 1
                        }
                    }
                }
                if (cur_sec in sec_sz) sec_sz[cur_sec] += len
                p += len
            }
            else if (tag == 4) { p += 6 }
            else if (tag == 6) { cur_sec = u16(p); p += 2 }
            else if (tag == 8) { sz = u32(p); p += 4; if (cur_sec in sec_sz) sec_sz[cur_sec] += sz }
            else if (tag == 10) { p += 3; p = skip_expr(p) }
            else if (tag == 12) {
                sec = u16(p+2); nm = pstr(p+8); p = pstr_next
                exp_kind[++nexp] = "XDEF"; exp_name[nexp] = nm
                def_sec[nexp] = sec
            }
            else if (tag == 14) { nm = pstr(p+2); p = pstr_next; refs[++nref] = nm }
            else if (tag == 16) {
                sym = u16(p); nm = pstr(p+5); p = pstr_next
                sec_name[sym] = nm; sec_sz[sym] = 0; sec_ord[++nsec] = sym
            }
            else if (tag == 18 || tag == 40) { pstr(p+6); p = pstr_next }
            else if (tag == 20) { pstr(p+3); p = pstr_next }
            else if (tag == 22 || tag == 24 || tag == 26 || tag == 42) { p = skip_expr(p); p += 2 }
            else if (tag == 28) { pstr(p+2); p = pstr_next }
            else if (tag == 30) { p += 6 }
            else if (tag == 32) { p += 4 }
            else if (tag == 34) { }
            else if (tag == 36) { p += 1 }
            else if (tag == 38) { p += 2 }
            else if (tag == 44) { p += 3 }
            else if (tag == 46) { p += 1 }
            else if (tag == 48) {
                sec = u16(p+2); sz = u32(p+4); nm = pstr(p+8); p = pstr_next
                exp_kind[++nexp] = "XBSS"; exp_name[nexp] = nm
                com_sec[nexp] = sec; com_sz[nexp] = sz
            }
            else if (tag == 50 || tag == 60) { p += 2 }
            else if (tag == 52) { p += 3 }
            else if (tag == 54) { p += 4 }
            else if (tag == 56) { p += 6 }
            else if (tag == 58) { p += 8 }
            else if (tag == 62 || tag == 64 || tag == 66 || tag == 72) { p = skip_expr(p); p += 4 }
            else if (tag == 68) { p += 11 }
            else if (tag == 70) { p += 10 }
            else if (tag == 74) { pstr(p+24); p = pstr_next }
            else if (tag == 76 || tag == 78 || tag == 80) { p += 10 }
            else if (tag == 82) { pstr(p+14); p = pstr_next }
            else if (tag == 84) {
                nd = u16(p+14); p += 16 + nd*4
                pstr(p); p = pstr_next
                pstr(p); p = pstr_next
            }
            else exit 2
        }
        for (i=1; i<=nexp; i++) {
            print "EXP\t" exp_kind[i] "\t" exp_name[i]
            if (exp_kind[i] == "XDEF") print "DEF\t" sec_name[def_sec[i]] "\t" exp_name[i]
            else print "COM\t" sec_name[com_sec[i]] "\t" com_sz[i] "\t" exp_name[i]
        }
        for (i=1; i<=nref; i++) print "REF\t" refs[i]
        for (i=1; i<=nsec; i++) print "SEC\t" sec_name[sec_ord[i]] "\t" sec_sz[sec_ord[i]]
        if (has_ph) print "PLACEHOLDER"
    }'
}

# Pack SN LIB v1 archive (plain or marked commons). Skips 0-XDEF modules unless
# an explicit export override is supplied.
pack_lib_fast() {
    _out="$1" _mode="$2" _spec="$3"
    printf 'LIB\001' > "$_out"
    while IFS="$(printf '\t')" read -r _stem _obj _meta _expov; do
        [ -n "$_stem" ] || continue
        if [ "$_expov" = "-" ] || [ -z "$_expov" ]; then
            grep -q '^EXP	XDEF	' "$_meta" || continue
        fi
        _objsz=$(wc -c < "$_obj" | tr -d ' \r\n')
        if [ "$_expov" != "-" ] && [ -n "$_expov" ]; then
            printf '%s\n' "$_expov"
        else
            awk -F '\t' -v mode="$_mode" '$1=="EXP" { print ($2=="XBSS" && mode=="marked" ? "C" : "D") "\t" $3 }' "$_meta"
        fi | LC_ALL=C awk -F '\t' -v stem="$_stem" -v objsz="$_objsz" '
        BEGIN {
            ascii = " !\"#$%&'\''()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~"
            s = toupper(stem); while (length(s)<8) s = s " "; s = substr(s, 1, 8)
            elen = 0
        }
        NF >= 2 {
            nm = $2; nl = length(nm)
            if ($1 == "C") { e[elen++] = nl + 1; e[elen++] = 0 }
            else { e[elen++] = nl }
            for (k=1; k<=nl; k++) e[elen++] = index(ascii, substr(nm, k, 1)) + 31
        }
        END {
            e[elen++] = 0
            hl = 20 + elen; ent = hl + objsz
            printf "%s%c%c%c%c", s, 0, 0, 0, 0
            printf "%c%c%c%c", hl%256, int(hl/256)%256, int(hl/65536)%256, int(hl/16777216)%256
            printf "%c%c%c%c", ent%256, int(ent/256)%256, int(ent/65536)%256, int(ent/16777216)%256
            for (i=0; i<elen; i++) printf "%c", e[i]
        }
        ' >> "$_out"
        cat "$_obj" >> "$_out"
    done < "$_spec"
}

# Convert PSYLINK CPE to PS-X EXE or headerless raw overlay (1-pass pure POSIX awk)
cpe_to_exe_fast() {
    _cpe="$1" _exe="$2" _marker="$3" _fmt="${4:-psx-exe}"
    LC_ALL=C od -An -tx1 -v "$_cpe" | LC_ALL=C awk -v marker="$_marker" -v fmt="$_fmt" '
    BEGIN {
        hex = "0123456789ABCDEF"
        for (i=0; i<16; i++) h[substr(hex, i+1, 1)] = i
        n = 0; low = 4294967295; high = 0; pc = -1
        ascii = " !\"#$%&'\''()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~"
    }
    function hb(s) { s = toupper(s); return h[substr(s,1,1)]*16 + h[substr(s,2,1)] }
    function u16(p) { return b[p] + b[p+1]*256 }
    function u32(p) { return b[p] + b[p+1]*256 + b[p+2]*65536 + b[p+3]*16777216 }
    function put32(arr, off, v) {
        arr[off] = v % 256; arr[off+1] = int(v / 256) % 256
        arr[off+2] = int(v / 65536) % 256; arr[off+3] = int(v / 16777216) % 256
    }
    { for (i=1; i<=NF; i++) b[n++] = hb($i) }
    END {
        if (n < 4 || b[0]!=67 || b[1]!=80 || b[2]!=69 || b[3]!=1) exit 1
        p = 4; nl = 0
        while (p < n) {
            t = b[p]; p++
            if (t == 0) break
            else if (t == 1) {
                a = u32(p); l = u32(p+4); p += 8
                if (l > 0) {
                    if (a < low) low = a
                    if (a + l > high) high = a + l
                    lf[++nl] = p; la[nl] = a; ll[nl] = l
                }
                p += l
            }
            else if (t == 2) p += 4
            else if (t == 3) { reg = u16(p); val = u32(p+2); p += 6; if (reg == 144) pc = val }
            else if (t == 4) p += 4
            else if (t == 5) p += 3
            else if (t == 6) p += 5
            else if (t == 7) p += 4
            else if (t == 8) p += 1
            else exit 1
        }
        if (fmt == "raw") {
            sz = (high > low) ? (high - low) : 0
        } else {
            sz = int((high - low + 2047) / 2048) * 2048
            for (i=0; i<2048; i++) hdr[i] = 0
            m = "PS-X EXE"
            for (i=1; i<=length(m); i++) hdr[i-1] = index(ascii, substr(m,i,1)) + 31
            put32(hdr, 16, pc); put32(hdr, 24, low); put32(hdr, 28, sz); put32(hdr, 48, 2149580784)
            for (i=1; i<=length(marker); i++) hdr[76 + i - 1] = index(ascii, substr(marker,i,1)) + 31
            for (i=0; i<2048; i++) printf "%c", hdr[i]
        }
        for (i=1; i<=nl; i++) {
            off = la[i] - low; src = lf[i]; len = ll[i]
            for (k=0; k<len; k++) img[off + k] = b[src + k]
        }
        for (i=0; i<sz; i++) printf "%c", (i in img ? img[i] : 0)
    }
    ' > "$_exe"
}

# Envelope the GNU linker's loaded sections, as ps1-build/gnu/image.rs does.
# Inspect the header and section table only; copy payloads as binary ranges.
ecoff_to_exe() (
    set -e
    _input="$1" _output="$2" _region="$3" _fmt="${4:-psx-exe}"
    _plan="${_output}.sections"
    _bytes=$(LC_ALL=C wc -c < "$_input" | tr -d ' \t\r\n')
    _count=$(LC_ALL=C od -An -tu1 -N4 "$_input" |
        LC_ALL=C awk 'NF == 4 {
            if ($1 == 1) printf "%d", 256 * $3 + $4
            else printf "%d", $3 + 256 * $4
        }')
    [ -n "$_count" ] || exit 1
    _limit=$((76 + 40 * _count))
    [ "$_bytes" -ge "$_limit" ] || exit 1
    LC_ALL=C od -An -v -tu1 -N"$_limit" "$_input" |
        LC_ALL=C awk -v bytes="$_bytes" -v limit="$_limit" -v fmt="$_fmt" '
        function u16(p) { return big ? 256*b[p] + b[p+1] : b[p] + 256*b[p+1] }
        function u32(p) { return big ? 65536*u16(p) + u16(p+2) : u16(p) + 65536*u16(p+2) }
        { for (i=1; i<=NF; i++) b[n++] = $i }
        END {
            big = b[0] == 1
            magic = u16(0)
            if (n != limit || (magic != 354 && magic != 358 && magic != 322) ||
                u16(16) != 56 || int(u16(18)/2)%2 != 1 ||
                76 + 40*u16(2) != limit) exit 1
            base = u32(40); high = 0; d_addr = 0
            for (p=76; p<limit; p+=40) {
                addr = u32(p+12); size = u32(p+16); off = u32(p+20); f = u32(p+36)
                if (!size || int(f/128)%2 || int(f/1024)%2) continue
                if (addr < base || addr+size > 4294967296 || off < limit ||
                    off+size > bytes) exit 1
                secname = ""
                for (k=0; k<8 && b[p+k] != 0; k++) secname = secname sprintf("%c", b[p+k])
                sub(/[0-9]+$/, "", secname)
                if (secname == ".data" || secname == ".lit8" || secname == ".lit4" || secname == ".sdata") {
                    if (d_addr == 0 || addr < d_addr) d_addr = addr
                }
                start = addr-base; end = start+size
                if (end > high) high = end
                printf "%.0f %.0f %.0f\n", start, off, size
            }
            if (fmt == "raw") {
                if (high > 16777216 || base+high > 4294967296) exit 1
                printf "H %.0f %.0f %.0f %.0f %.0f %.0f\n", u32(36), u32(72), base, high, high, d_addr
            } else {
                padded = int((high+2047)/2048)*2048
                if (padded > 16777216 || base+padded > 4294967296) exit 1
                printf "H %.0f %.0f %.0f %.0f %.0f %.0f\n", u32(36), u32(72), base, padded, high, d_addr
            }
        }' > "$_plan" || exit 1
    _meta=$(sed -n 's/^H //p' "$_plan")
    [ -n "$_meta" ] || exit 1
    # Decimal metadata is produced above, not obtained from an input string.
    set -- $_meta
    _body="$4"
    if [ "$_fmt" = "raw" ]; then
        _hdr=0
        : > "$_output"
    else
        _hdr=2048
        _markersz=$(printf '%s' "$_region" | LC_ALL=C wc -c | tr -d ' \t\r\n')
        [ "$_markersz" -lt 1972 ] || exit 1
        LC_ALL=C awk -v pc="$1" -v base="$3" -v size="$4" -v high="$5" -v daddr="$6" '
            function le(v) {
                printf "%c%c%c%c", v%256, int(v/256)%256, int(v/65536)%256, int(v/16777216)%256
            }
            BEGIN {
                if (daddr > 0 && base + high >= daddr) {
                    doff = 2048 + (daddr - base)
                    dsize = (base + high) - daddr
                } else {
                    daddr = 0; doff = 0; dsize = 0
                }
                printf "PS-X EXE"; le(2048); le(doff); le(pc); le(0); le(base); le(size); le(daddr); le(dsize)
                for (i=40; i<76; i++) printf "%c", 0
            }' > "$_output" || exit 1
        printf '%s' "$_region" >> "$_output" || exit 1
        dd if=/dev/zero bs=1 count=$((1972 - _markersz)) 2>/dev/null >> "$_output" || exit 1
    fi

    sed '/^H /d' "$_plan" | LC_ALL=C sort -n > "${_plan}.sorted" || exit 1
    # GNU dd can use byte counts with large I/O; the stock POSIX fallback has
    # the same semantics on hosts without those flags.
    _fast=0
    if dd if=/dev/null of=/dev/null bs=65536 count=0 iflag=skip_bytes,count_bytes 2>/dev/null; then
        _fast=1
    fi
    _pos=0
    while read -r _start _offset _size; do
        [ "$_start" -ge "$_pos" ] || exit 1
        _gap=$((_start - _pos))
        if [ "$_gap" -ne 0 ]; then
            dd if=/dev/zero bs=2048 count=$((_gap / 2048)) 2>/dev/null >> "$_output" || exit 1
            dd if=/dev/zero bs=1 count=$((_gap % 2048)) 2>/dev/null >> "$_output" || exit 1
        fi
        if [ "$_fast" = 1 ]; then
            dd if="$_input" bs=65536 skip="$_offset" count="$_size" iflag=skip_bytes,count_bytes 2>/dev/null >> "$_output" || exit 1
        else
            dd if="$_input" bs=1 skip="$_offset" count="$_size" 2>/dev/null >> "$_output" || exit 1
        fi
        _pos=$((_start + _size))
    done < "${_plan}.sorted"
    _gap=$((_body - _pos))
    if [ "$_gap" -ne 0 ]; then
        dd if=/dev/zero bs=2048 count=$((_gap / 2048)) 2>/dev/null >> "$_output" || exit 1
        dd if=/dev/zero bs=1 count=$((_gap % 2048)) 2>/dev/null >> "$_output" || exit 1
    fi
    [ "$(LC_ALL=C wc -c < "$_output" | tr -d ' \t\r\n')" -eq $((_hdr + _body)) ] || exit 1
    rm -f "$_plan" "${_plan}.sorted"
)

emit_asset_inc() {
    _raw="$1" _out="$2" _layout="$3"
    LC_ALL=C od -An -tx1 -v "$_raw" | awk -v layout="$_layout" '
    BEGIN {
        hex = "0123456789ABCDEF"
        for (i=0; i<16; i++) h[substr(hex, i+1, 1)] = i
        n = 0; row_el = 0
        if (index(layout, ", rows of ") > 0) {
            split(layout, rp, ", rows of ")
            layout = rp[1]; row_el = rp[2] + 0
        }
        lang = "c"
        if (substr(layout, 1, 8) == "asm_psx ") { lang = "asm_psx"; layout = substr(layout, 9) }
        else if (substr(layout, 1, 4) == "asm ") { lang = "asm"; layout = substr(layout, 5) }
        split(layout, lp, " ")
        elem = lp[1]; endi = lp[2]
        w = (elem == "u8" || elem == "s8") ? 1 : ((elem == "u16" || elem == "s16") ? 2 : 4)
        cols = (w == 1) ? 16 : ((w == 2) ? 8 : 4)
    }
    function hb(s) { s = toupper(s); return h[substr(s,1,1)]*16 + h[substr(s,2,1)] }
    function fmt(v) {
        if (lang == "asm_psx") {
            if (w == 1) return sprintf("$%02X", v)
            if (w == 2) return sprintf("$%04X", v)
            return sprintf("$%08X", v)
        }
        if (w == 1) return sprintf("0x%02X", v)
        if (w == 2) return sprintf("0x%04X", v)
        return sprintf("0x%08X", v)
    }
    { for (i=1; i<=NF; i++) b[n++] = hb($i) }
    END {
        nel = int(n / w)
        for (i=0; i<nel; i++) {
            p = i * w
            if (w == 1) val = b[p]
            else if (w == 2) val = (endi == "big-endian") ? (b[p]*256 + b[p+1]) : (b[p] + b[p+1]*256)
            else val = (endi == "big-endian") ? (b[p]*16777216 + b[p+1]*65536 + b[p+2]*256 + b[p+3]) : (b[p] + b[p+1]*256 + b[p+2]*65536 + b[p+3]*16777216)
            els[i] = fmt(val)
        }
        if (lang == "c") {
            if (row_el > 0) {
                for (r=0; r<nel; r+=row_el) {
                    printf "    { "
                    for (j=0; j<row_el && r+j<nel; j++) printf "%s%s", (j>0?", ":""), els[r+j]
                    printf " }%s\n", (r+row_el<nel ? "," : "")
                }
            } else {
                for (i=0; i<nel; i+=cols) {
                    printf "    "
                    for (j=0; j<cols && i+j<nel; j++) {
                        sep = (j>0 ? ", " : "")
                        printf "%s%s", sep, els[i+j]
                    }
                    printf "%s\n", (i+cols<nel ? "," : "")
                }
            }
        } else {
            dir = (lang == "asm_psx") ? (w==1 ? "db" : (w==2 ? "dh" : "dw")) : (w==1 ? ".byte" : (w==2 ? ".half" : ".word"))
            for (i=0; i<nel; i+=cols) {
                printf "\t%s\t", dir
                for (j=0; j<cols && i+j<nel; j++) printf "%s%s", (j>0?", ":""), els[i+j]
                printf "\n"
            }
        }
    }' > "$_out"
}

materialize_assets() {
    _prog="$1" _exe="$2" _fmt="${3:-psx-exe}" _load="${4:-}"
    [ -f "$CONFIG_DIR/assets.tsv" ] || return 0
    if [ "$_fmt" = "raw" ]; then
        _hdr=0
        _taddr=$(hex_to_dec "$_load")
    else
        _hdr=2048
        _taddr=$(read_u32_le "$_exe" 24)
    fi
    awk -F '\t' -v p="$_prog" '!/^#/ && $1!="include" && NF>=10 && $4==p { print $1 "\t" $5 "\t" $6 "\t" $8 "\t" $10 }' "$CONFIG_DIR/assets.tsv" > "$BUILD_DIR/tmp/assets.list"
    while IFS="$(printf '\t')" read -r _inc _addr _sz _asha _layout; do
        [ -n "$_inc" ] || continue
        _dec=$(hex_to_dec "$_addr")
        _off=$((_hdr + _dec - _taddr))
        mkdir -p "$BUILD_DIR/gen/$(dirname "$_inc")"
        _raw="$BUILD_DIR/tmp/asset.bin"
        extract_slice "$_exe" "$_off" "$_sz" "$_raw"
        _got=$(file_sha256 "$_raw")
        [ "$_got" = "$_asha" ] || { echo "error: asset $_inc sha256 $_got != $_asha" >&2; exit 1; }
        emit_asset_inc "$_raw" "$BUILD_DIR/gen/$_inc" "$_layout"
    done < "$BUILD_DIR/tmp/assets.list"
}

H_GEN="$(host_path "$BUILD_DIR/gen")"
H_SDK="$(host_path "$SDK_INC")"

compile_c() {
    _src="$1" _out="$2" _cc1="$3" _cc1os="$4" _cflags="$5" _as="$6" _asos="$7" _div="$8" _pflag="$9"
    shift 9
    _def="$1" _hinc="$2"
    _lang="-lang-c" _input="in.i"
    _pp="-D__GNUC__=2 -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D__CHAR_UNSIGNED__ -D_LANGUAGE_C -DLANGUAGE_C"
    if [ "${3:-c}" = "cxx" ]; then
        _lang="-lang-c++" _input="unit.ii" _pp="$R_CXX_PP"
    fi
    _w="$BUILD_DIR/work"
    _sdir="$(host_path "$(dirname "$_src")")"
    _gflag=$(printf '%s\n' "$_cflags" | awk '{for(i=1;i<=NF;i++) if($i~/^-G[0-9]+$/) print $i}')
    _opt_def=""
    case " $_cflags " in *" -O0 "*) ;; *) _opt_def="-D__OPTIMIZE__" ;; esac
    [ "${3:-c}" != "cxx" ] || _opt_def=""
    _dflag=""
    [ "$_def" = "-" ] || for _d in $_def; do _dflag="$_dflag -D$_d"; done
    _divflag=""
    [ "$_div" = "no" ] && _divflag="-0"
    _as_p=""
    [ "$_pflag" = "yes" ] && _as_p="-P"
    (
        cd "$_w"
        if [ "$_cc1os" = "direct" ]; then
            # shellcheck disable=SC2086
            run_direct_cc "$_cc1" -c $_cflags $_dflag "-I${_sdir}" "-I${_hinc}" "-I${H_GEN}" "-I${H_SDK}" "$_src" -o "out.obj"
            cp "out.obj" "$_out"
            : > "${_out}.meta"
            exit 0
        fi
        case "$_cc1os" in
            external-cc:*)
                # shellcheck disable=SC2086
                run_external_tool "$_cc1" "${_cc1os#external-cc:}" -c $_cflags $_dflag "-I${_sdir}" "-I${_hinc}" "-I${H_GEN}" "-I${H_SDK}" "$_src" -o "out.obj"
                cp "out.obj" "$_out"
                : > "${_out}.meta"
                exit 0
                ;;
        esac
        # shellcheck disable=SC2086
        run_win32 "$T_CPP" -undef "$_lang" \
            $_pp $_opt_def $_dflag \
            "-I${_sdir}/" "-I${_hinc}/" "-I${H_GEN}/" "-I${H_SDK}/" \
            "$(host_path "$_src")" "$_input"
        case "$_cc1os" in
            external:*)
                # shellcheck disable=SC2086
                run_external_tool "$_cc1" "${_cc1os#external:}" -quiet $_cflags "$_input" -o "in.s"
                ;;
            *)
                # shellcheck disable=SC2086
                run_tool "$_cc1os" "$_cc1" -quiet $_cflags "$_input" -o "in.s"
                ;;
        esac
        case "$_asos" in
            gnu-as)
                _gas="${GNU_AS:-mipsel-unknown-elf-as}"
                # shellcheck disable=SC2086
                "$_gas" -EL -mips1 $_gflag ${R_ASFLAGS:-} "in.s" -o "out.obj"
                cp "out.obj" "$_out"
                : > "${_out}.meta"
                exit 0
                ;;
            external:*)
                # shellcheck disable=SC2086
                run_external_tool "$_as" "${_asos#external:}" -EL -mips1 $_gflag "in.s" -o "out.obj"
                cp "out.obj" "$_out"
                : > "${_out}.meta"
                exit 0
                ;;
        esac
        # shellcheck disable=SC2086
        run_tool "$_asos" "$_as" -q $_as_p $_gflag $_divflag "in.s" -o "out.obj"
        inspect_sn_obj "out.obj" > "out.meta"
        if [ -n "$T_DMPSX" ] && grep -q '^PLACEHOLDER' "out.meta"; then
            run_win32 "$T_DMPSX" "out.obj" -b >/dev/null
            inspect_sn_obj "out.obj" > "out.meta"
        fi
        cp "out.obj" "$_out"
        cp "out.meta" "${_out}.meta"
    )
}

assemble_s() {
    _src="$1" _out="$2" _as="$3" _asos="$4" _cflags="$5" _div="$6" _pflag="$7" _def="$8" _hinc="$9"
    _w="$BUILD_DIR/work"
    _sdir="$(host_path "$(dirname "$_src")")"
    _gflag=$(printf '%s\n' "$_cflags" | awk '{for(i=1;i<=NF;i++) if($i~/^-G[0-9]+$/) print $i}')
    _opt_def=""
    case " $_cflags " in *" -O0 "*) ;; *) _opt_def="-D__OPTIMIZE__" ;; esac
    _divflag=""
    [ "$_div" = "no" ] && _divflag="-0"
    _as_p=""
    [ "$_pflag" = "yes" ] && _as_p="-P"
    (
        cd "$_w"
        cp "$_src" "raw.s"
        _in="raw.s"
        if grep -Eq '^[[:space:]]*#[[:space:]]*(include|define|undef|if|ifdef|ifndef|elif|else|endif)\b' "raw.s"; then
            _dflag=""
            [ "$_def" = "-" ] || for _d in $_def; do _dflag="$_dflag -D$_d"; done
            # shellcheck disable=SC2086
            run_win32 "$T_CPP" -undef -lang-asm -traditional -P \
                -D__GNUC__=2 -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx \
                -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D__CHAR_UNSIGNED__ -D_LANGUAGE_ASSEMBLY -DLANGUAGE_ASSEMBLY \
                $_opt_def $_dflag \
                "-I${_sdir}/" "-I${_hinc}/" "-I${H_GEN}/" "-I${H_SDK}/" \
                "raw.s" "pp.s"
            _in="pp.s"
        fi
        if [ -z "$T_ASMPSX" ] || grep -Eiq '^[[:space:]]*\.globl\b' "$_in"; then
            case "$_asos" in
                gnu-as)
                    _gas="${GNU_AS:-mipsel-unknown-elf-as}"
                    # shellcheck disable=SC2086
                    "$_gas" -EL -mips1 $_gflag ${R_ASFLAGS:-} "$_in" -o "out.obj"
                    cp "out.obj" "$_out"
                    : > "${_out}.meta"
                    exit 0
                    ;;
                external:*)
                    # shellcheck disable=SC2086
                    run_external_tool "$_as" "${_asos#external:}" -EL -mips1 $_gflag "$_in" -o "out.obj"
                    cp "out.obj" "$_out"
                    : > "${_out}.meta"
                    exit 0
                    ;;
            esac
        fi
        if [ -z "$T_ASMPSX" ] || grep -Eiq '^[[:space:]]*\.globl\b' "$_in"; then
            # shellcheck disable=SC2086
            run_tool "$_asos" "$_as" -q $_as_p $_gflag $_divflag "$_in" -o "out.obj"
            inspect_sn_obj "out.obj" > "out.meta"
            if [ -n "$T_DMPSX" ] && grep -q '^PLACEHOLDER' "out.meta"; then
                run_win32 "$T_DMPSX" "out.obj" -b >/dev/null
                inspect_sn_obj "out.obj" > "out.meta"
            fi
        else
            _eflag=""
            [ "$_def" = "-" ] || for _d in $_def; do
                case "$_d" in
                    *=*) _eflag="${_eflag:+$_eflag }/e $_d" ;;
                    *) _eflag="${_eflag:+$_eflag }/e ${_d}=1" ;;
                esac
            done
            printf '/l /q %s /j %s /j %s /j %s /j %s %s,out.obj\r\n' "$_eflag" "$_sdir" "$_hinc" "$H_GEN" "$H_SDK" "$_in" > "asmpsx.rsp"
            run_win32 "$T_ASMPSX" "@asmpsx.rsp"
            inspect_sn_obj "out.obj" > "out.meta"
            if [ -n "$T_DMPSX" ] && grep -Eiq '^[[:space:]]*#?[[:space:]]*include\b' "raw.s" && grep -q '^PLACEHOLDER' "out.meta"; then
                run_win32 "$T_DMPSX" "out.obj" -b >/dev/null
                inspect_sn_obj "out.obj" > "out.meta"
            fi
        fi
        cp "out.obj" "$_out"
        cp "out.meta" "${_out}.meta"
    )
}

select_program_recipe() {
    case "$1" in
        *)
            R_CC1="$TOOL_CC1_3"; R_CC1OS="$TOOLOS_CC1_3"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -frtti -fno-exceptions -fvtable-thunks'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            ;;
    esac
}

select_unit_recipe() {
    _uprog="$1" _upath="$2"
    case "$_upath" in
        'src/RESIDENT/crt_init.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_cmp.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_sprt.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_ncpy.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_len.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_mcpy.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_cat.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_ncmp.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/hp_alloc.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_abs.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_mcmp.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_fmt.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/hp_init.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/hp_free.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/crt_vspr.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/hp_split.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/hp_merge.c')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/runtime_dtors.c')
            R_CC1="$TOOL_CC1_3"; R_CC1OS="$TOOLOS_CC1_3"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -fexceptions'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=yes; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -frtti -fexceptions'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/runtime_ctors.c')
            R_CC1="$TOOL_CC1_3"; R_CC1OS="$TOOLOS_CC1_3"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -fexceptions'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=yes; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -frtti -fexceptions'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/rtti_cast.cpp')
            R_CC1="$TOOL_CC1_3"; R_CC1OS="$TOOLOS_CC1_3"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -fexceptions'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=yes; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -frtti -fexceptions'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/builtin_delete.c')
            R_CC1="$TOOL_CC1_3"; R_CC1OS="$TOOLOS_CC1_3"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -fexceptions'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=yes; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -frtti -fexceptions'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/libgcc_division.c')
            R_CC1="$TOOL_CC1_3"; R_CC1OS="$TOOLOS_CC1_3"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -fexceptions'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=yes; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -frtti -fexceptions'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
        'src/RESIDENT/libgcc_clz.c')
            R_CC1="$TOOL_CC1_3"; R_CC1OS="$TOOLOS_CC1_3"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -fexceptions'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=yes; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float -frtti -fexceptions'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            return 0
            ;;
    esac
    select_program_recipe "$_uprog"
}

select_library_recipe() {
    _lib="$1" _mod="$2"
    case "$_lib" in
        'CRUNTIME')
            R_CC1="$TOOL_CC1_5"; R_CC1OS="$TOOLOS_CC1_5"; R_CFLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_AS='gnu-as-2.9.1'; R_ASOS=gnu-as; R_DIV=no; R_PFLAG=yes; R_ASFLAGS=''
            R_CXX="$TOOL_CC1PLUS_4"; R_CXXOS="$TOOLOS_CC1PLUS_4"; R_CXX_FLAGS='-O2 -G0 -mgas -msplit-addresses -fsigned-char -mhard-float'; R_CXX_PP='-D__GNUC__=2 -D__GNUG__=2 -D__cplusplus -Dmips -D__mips__ -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C_PLUS_PLUS -DLANGUAGE_C_PLUS_PLUS -D__OPTIMIZE__'
            ;;
        *)
            echo "error: no compiled library recipe for $_lib" >&2
            exit 1
            ;;
    esac
}

H_LIB_INC="$(host_path "$ROOT/include")"
# Build source libraries once (shared across builds)
LIB_BUILT_COUNT=0
LIB_MOD_COUNT=0
awk -F '\t' -v mode="$BUILD_MODE" \
    '!/^#/ && $1!="library" && $2!="-" && (mode=="full-source" || $3=="-") { print $1 "\t" $2 "\t" $5 }' \
    "$CONFIG_DIR/libraries.tsv" > "$BUILD_DIR/tmp/src_libs.list"

while IFS="$(printf '\t')" read -r _lib _lst _clisting; do
    [ -n "$_lib" ] || continue
    _ldir="$(dirname "$_lst")"
    _outlib="$BUILD_DIR/libobjs/${_lib}.LIB"
    _spec="$BUILD_DIR/libobjs/${_lib}.spec"
    : > "$_spec"
    awk '!/^[[:space:]]*;/ && NF>0 { gsub(/\r/, ""); print $1 }' "$_lst" > "$BUILD_DIR/tmp/lib_members.list"
    while IFS= read -r _mobj; do
        [ -n "$_mobj" ] || continue
        _stem="${_mobj%.obj}"
        _mname=$(basename "$_stem")
        _flat=$(printf '%s' "$_stem" | tr '/\\' '__')
        _dst="$BUILD_DIR/libobjs/${_lib}_${_flat}.obj"
        select_library_recipe "$_lib" "$(printf '%s' "$_mname" | tr '[:lower:]' '[:upper:]')"
        if [ -f "$ROOT/$_ldir/${_stem}.c" ]; then
            compile_c "$ROOT/$_ldir/${_stem}.c" "$_dst" "$R_CC1" "$R_CC1OS" "$R_CFLAGS" "$R_AS" "$R_ASOS" "$R_DIV" "$R_PFLAG" "-" "$H_LIB_INC"
        elif [ -f "$ROOT/$_ldir/${_stem}.s" ]; then
            assemble_s "$ROOT/$_ldir/${_stem}.s" "$_dst" "$R_AS" "$R_ASOS" "$R_CFLAGS" "$R_DIV" "$R_PFLAG" "-" "$H_LIB_INC"
        else
            echo "error: missing library source for $_lib:$_stem in $_ldir" >&2
            exit 1
        fi
        printf '%s\t%s\t%s\t-\n' "$_mname" "$_dst" "${_dst}.meta" >> "$_spec"
        LIB_MOD_COUNT=$((LIB_MOD_COUNT + 1))
    done < "$BUILD_DIR/tmp/lib_members.list"
    pack_lib_fast "$_outlib" "$_clisting" "$_spec"
    LIB_BUILT_COUNT=$((LIB_BUILT_COUNT + 1))
    echo "  built library ${_lib}.LIB"
done < "$BUILD_DIR/tmp/src_libs.list"

# Locate the exact executable for this build. Filename alone is not enough
# when regions ship identically named executables.
find_orig_exe() {
    _evar="$1" _ename="$2" _eself="$3" _expected="$4"
    if [ -n "$_eself" ]; then
        [ -f "$_eself" ] || { echo "error: $_evar does not name a file: $_eself" >&2; return 1; }
        _source_sha=$(file_sha256 "$_eself")
        [ "$_source_sha" = "$_expected" ] || {
            echo "error: $_evar sha256 $_source_sha != expected $_expected" >&2
            return 1
        }
        printf '%s\n' "$_eself"
        return 0
    fi
    if [ -n "${ORIG_DIR:-}" ] && [ -d "$ORIG_DIR" ]; then
        _listf="$BUILD_DIR/tmp/find_exe.list"
        find "$ORIG_DIR" -type f -iname "$_ename" 2>/dev/null > "$_listf" || true
        while IFS= read -r _cand; do
            [ -n "$_cand" ] || continue
            [ "$(file_sha256 "$_cand")" = "$_expected" ] || continue
            printf '%s\n' "$_cand"
            return 0
        done < "$_listf"
    fi
    echo "error: retail $_ename with sha256 $_expected not found (set $_evar or ORIG_DIR)" >&2
    return 1
}

table_has_program() {
    awk -F '\t' -v col="$2" -v fields="$3" -v p="$4" \
        '!/^#/ && NF>=fields && $col==p { found=1; exit } END { exit !found }' "$1"
}

build_program() {
    _prog="$1" _exename="$2" _evar="$3" _eself="$4" _cmdfile="$5" _objsin="$6" _hdrsin="$7" _def="$8" _wantsha="$9"
    shift 9
    _marker="$1"
    _bname="${2:--}" _blink="${3:-$T_LINK}" _blinkos="${4:-$T_LINK_OS}" _bcorder="${5:-$COMMONS_ORDER}" _bbwalk="${6:-$PSYLINK_BUCKET_WALK}" _outsub="${7:-}" _ldef="${8:--}"
    _fmt="${9:-psx-exe}" _load="${10:-}"

    if [ -n "$WANT_BUILDS" ]; then
        _want_ok=0
        case " $WANT_BUILDS " in
            *" $_prog "*|*" $_exename "*) _want_ok=1 ;;
        esac
        if [ "$_want_ok" = "0" ] && [ "$_bname" != "-" ]; then
            case " $WANT_BUILDS " in
                *" $_bname "*) _want_ok=1 ;;
            esac
        fi
        [ "$_want_ok" = "1" ] || return 0
    fi

    echo "Building $_prog ($_exename)..."
    _exe_in="" _use_assets=0 _use_stated=0
    if [ "$HAS_ASSETS" = "1" ]; then
        [ -r "$CONFIG_DIR/assets.tsv" ] || { echo "error: missing assets.tsv" >&2; exit 1; }
        if table_has_program "$CONFIG_DIR/assets.tsv" 4 10 "$_prog"; then _use_assets=1; fi
    fi
    if [ "$HAS_STATED" = "1" ]; then
        [ -r "$CONFIG_DIR/stated.tsv" ] || { echo "error: missing stated.tsv" >&2; exit 1; }
        if table_has_program "$CONFIG_DIR/stated.tsv" 1 9 "$_prog"; then _use_stated=1; fi
    fi
    if [ "$_use_assets" = "1" ] || [ "$_use_stated" = "1" ]; then
        _exe_in=$(find_orig_exe "$_evar" "$_exename" "$_eself" "$_wantsha")
    fi
    if [ "$_use_assets" = "1" ]; then
        materialize_assets "$_prog" "$_exe_in" "${_fmt:-psx-exe}" "${_load:-}"
    fi

    _hinc="$(host_path "$ROOT/$_hdrsin")"
    select_program_recipe "$_prog"
    _ldir="$BUILD_DIR/link_${_prog}"
    rm -rf "$_ldir" && mkdir -p "$_ldir"

    # Compile every included unit in command-file order
    _oi=0
    : > "$_ldir/all.meta"
    : > "$_ldir/inc.meta"
    gnu_input_lists "$_prog" "$_ldir"
    while IFS= read -r _relobj; do
        [ -n "$_relobj" ] || continue
        _stem="${_relobj%.obj}"
        _dst="$_ldir/o${_oi}.obj"
        _udef="$_def"
        if [ -f "$ROOT/$_objsin/${_stem}.c" ]; then
            select_unit_recipe "$_prog" "$_objsin/${_stem}.c"
            compile_c "$ROOT/$_objsin/${_stem}.c" "$_dst" "$R_CC1" "$R_CC1OS" "$R_CFLAGS" "$R_AS" "$R_ASOS" "$R_DIV" "$R_PFLAG" "$_udef" "$_hinc"
        elif [ -f "$ROOT/$_objsin/${_stem}.cpp" ]; then
            select_unit_recipe "$_prog" "$_objsin/${_stem}.cpp"
            if [ -z "$R_CXX" ] || [ "$R_ASOS" != "gnu-as" ]; then
                echo "error: no pinned GNU C++ recipe for $_prog: $_objsin/${_stem}.cpp" >&2
                exit 1
            fi
            compile_c "$ROOT/$_objsin/${_stem}.cpp" "$_dst" "$R_CXX" "$R_CXXOS" "$R_CXX_FLAGS" "$R_AS" "$R_ASOS" "$R_DIV" "$R_PFLAG" "$_udef" "$_hinc" cxx
        elif [ -f "$ROOT/$_objsin/${_stem}.s" ]; then
            select_unit_recipe "$_prog" "$_objsin/${_stem}.s"
            assemble_s "$ROOT/$_objsin/${_stem}.s" "$_dst" "$R_AS" "$R_ASOS" "$R_CFLAGS" "$R_DIV" "$R_PFLAG" "$_udef" "$_hinc"
        else
            echo "error: missing source for $_objsin/$_stem" >&2
            exit 1
        fi
        cat "${_dst}.meta" >> "$_ldir/all.meta"
        awk -v idx="$_oi" '{ print idx "\t" $0 }' "${_dst}.meta" >> "$_ldir/inc.meta"
        _oi=$((_oi + 1))
    done < "$_ldir/includes.list"

    # Resolve library archives in command-file order for GNU ld
    _li=0
    _kit_libs=0
    while IFS= read -r _rellib; do
        [ -n "$_rellib" ] || continue
        _lfile=$(basename "$_rellib" | tr '[:lower:]' '[:upper:]')
        _lname="${_lfile%.LIB}"
        if [ "$BUILD_MODE" = "full-source" ] || [ -f "$BUILD_DIR/libobjs/$_lfile" ]; then
            cp "$BUILD_DIR/libobjs/$_lfile" "$_ldir/l${_li}.a"
        else
            _lrow=$(awk -F '\t' -v l="$_lname" '!/^#/ && $1==l && $7=="-" { print $3 "\t" $4; exit }' "$CONFIG_DIR/libraries.tsv")
            _kfile=$(printf '%s\n' "$_lrow" | cut -f1)
            _ksha=$(printf '%s\n' "$_lrow" | cut -f2)
            _kpath=$(find_kit_lib "$_kfile" "$_ksha")
            _kit_libs=$((_kit_libs + 1))
            cp "$_kpath" "$_ldir/l${_li}.a"
        fi
        _li=$((_li + 1))
    done < "$_ldir/inclibs.list"

    _outsub="${_outsub:-}"
    _outpath="$BUILD_DIR/out/${_outsub:+${_outsub}/}$_exename"
    mkdir -p "$(dirname "$_outpath")"
    (
        cd "$_ldir"
        if ! gnu_link "$_blinkos" "$_blink" "$_prog" > "ld.log" 2>&1; then
            cat "ld.log" >&2
            exit 1
        fi
    )
    if ! ecoff_to_exe "$_ldir/out.ecoff" "$_ldir/out.psx" "$_marker" "${_fmt:-psx-exe}"; then
        echo "error: $_prog ($_exename): invalid linked ECOFF" >&2
        exit 1
    fi
    _gotsha=$(file_sha256 "$_ldir/out.psx")
    if [ "$_gotsha" != "$_wantsha" ]; then
        echo "error: $_prog ($_exename) sha256 mismatch: got $_gotsha, expected $_wantsha" >&2
        exit 1
    fi
    mv "$_ldir/out.psx" "$_outpath"
    echo "  $_prog ($_exename): $_gotsha OK ($_oi units; $_kit_libs kit libraries)"
    VERIFIED=$((VERIFIED + 1))
}

VERIFIED=0
build_program 'RESIDENT' 'SCUS_944.88' 'RESIDENT_EXE' "${RESIDENT_EXE:-}" 'config/gt2/RESIDENT.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_SIM' '4dd40d01a3e83967e2d4301106890eb314d72027802bee077bbbc246f152e331' 'Sony Computer Entertainment Inc. for North America area' '-' "$T_LINK" "$T_LINK_OS" '' '0' '' '-' 'psx-exe' ''
build_program 'RESIDENT_US_ARCADE' 'SCUS_944.55' 'RESIDENT_US_ARCADE_EXE' "${RESIDENT_US_ARCADE_EXE:-}" 'config/gt2/RESIDENT.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_ARCADE' '43ebc26665d088ad87af1aea67c7f359a6c0a9ed9809d1f143e268b350ad69cc' 'Sony Computer Entertainment Inc. for North America area' '-' "$T_LINK" "$T_LINK_OS" '' '0' '' '-' 'psx-exe' ''
build_program 'RESIDENT_JP_SIM' 'SCPS_101.17' 'RESIDENT_JP_SIM_EXE' "${RESIDENT_JP_SIM_EXE:-}" 'config/gt2/RESIDENT.LNK' 'src' 'include' 'VERSION_JP DISC_SIM' 'c4657d2b983b5b6a968f4e8ed33d71699bdb9d37c97594f6ef4f53f6153e6fbb' 'Sony Computer Entertainment Inc. for Japan area' '-' "$T_LINK" "$T_LINK_OS" '' '0' '' '-' 'psx-exe' ''
build_program 'RESIDENT_JP_ARCADE' 'SCPS_101.16' 'RESIDENT_JP_ARCADE_EXE' "${RESIDENT_JP_ARCADE_EXE:-}" 'config/gt2/RESIDENT.LNK' 'src' 'include' 'VERSION_JP DISC_ARCADE' 'f28da23040dd77b1f53f2190b2fa9f23654628668f51eca54f53a011b5313ac4' 'Sony Computer Entertainment Inc. for Japan area' '-' "$T_LINK" "$T_LINK_OS" '' '0' '' '-' 'psx-exe' ''
build_program 'RESIDENT_EU_SIM' 'SCES_123.80' 'RESIDENT_EU_SIM_EXE' "${RESIDENT_EU_SIM_EXE:-}" 'config/gt2/RESIDENT.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_SIM' 'd7ec68071a1dcb1a5607a4788ae593a3d78881f4822adda39079a231a50eac7b' 'Sony Computer Entertainment Inc. for Europe area' '-' "$T_LINK" "$T_LINK_OS" '' '0' '' '-' 'psx-exe' ''
build_program 'RESIDENT_EU_ARCADE' 'SCES_023.80' 'RESIDENT_EU_ARCADE_EXE' "${RESIDENT_EU_ARCADE_EXE:-}" 'config/gt2/RESIDENT.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_ARCADE' '4dcb921dfcc485e2e0fcb2e7393411fb102887f8b752a83e6948bc094f66d978' 'Sony Computer Entertainment Inc. for Europe area' '-' "$T_LINK" "$T_LINK_OS" '' '0' '' '-' 'psx-exe' ''
build_program 'OVL0_RACE' 'OVL0_RACE.bin' 'OVL0_RACE_EXE' "${OVL0_RACE_EXE:-}" 'config/gt2/OVL0_RACE.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_SIM' 'f1b05700bdc13ee2af125ad9bd9cea834f59d098661b45a7cb80de2213b0fd5c' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-sim' '-' 'raw' '0x80010000'
build_program 'OVL0_RACE_US_ARCADE' 'OVL0_RACE.bin' 'OVL0_RACE_US_ARCADE_EXE' "${OVL0_RACE_US_ARCADE_EXE:-}" 'config/gt2/OVL0_RACE.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_ARCADE' '40d362aebfd22e7799c71cb7bf985b2c8e77e62584b02e7b65a4d8f7e2cd0352' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-arcade' '-' 'raw' '0x80010000'
build_program 'OVL0_RACE_JP_SIM' 'OVL0_RACE.bin' 'OVL0_RACE_JP_SIM_EXE' "${OVL0_RACE_JP_SIM_EXE:-}" 'config/gt2/OVL0_RACE.LNK' 'src' 'include' 'VERSION_JP DISC_SIM' '79bce831ff73a0cce4c8a7b689423ada50a304e75ed7c94235466c37833c87fd' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-sim' '-' 'raw' '0x80010000'
build_program 'OVL0_RACE_JP_ARCADE' 'OVL0_RACE.bin' 'OVL0_RACE_JP_ARCADE_EXE' "${OVL0_RACE_JP_ARCADE_EXE:-}" 'config/gt2/OVL0_RACE.LNK' 'src' 'include' 'VERSION_JP DISC_ARCADE' 'd55895e2c444eeb1e20ca9bba1597051e5a520ec8df6e1bb275330b814e3c570' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-arcade' '-' 'raw' '0x80010000'
build_program 'OVL0_RACE_EU_SIM' 'OVL0_RACE.bin' 'OVL0_RACE_EU_SIM_EXE' "${OVL0_RACE_EU_SIM_EXE:-}" 'config/gt2/OVL0_RACE.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_SIM' '81ffa6ad3454297fddb4920f47757b956c480ffd95f6e6b80b175501cde3a98e' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-sim' '-' 'raw' '0x80010000'
build_program 'OVL0_RACE_EU_ARCADE' 'OVL0_RACE.bin' 'OVL0_RACE_EU_ARCADE_EXE' "${OVL0_RACE_EU_ARCADE_EXE:-}" 'config/gt2/OVL0_RACE.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_ARCADE' 'a2c0df684233e7096243c57eb7072fe8fc9ca4f537ae1bc4e932f8fa556d98d1' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-arcade' '-' 'raw' '0x80010000'
build_program 'OVL1_TITLE' 'OVL1_TITLE.bin' 'OVL1_TITLE_EXE' "${OVL1_TITLE_EXE:-}" 'config/gt2/OVL1_TITLE.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_SIM' '45e8c55933f42abb9c4371e0268b1b6488f310e543a34e095f16c77182e7537c' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-sim' '-' 'raw' '0x80010000'
build_program 'OVL1_TITLE_US_ARCADE' 'OVL1_TITLE.bin' 'OVL1_TITLE_US_ARCADE_EXE' "${OVL1_TITLE_US_ARCADE_EXE:-}" 'config/gt2/OVL1_TITLE.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_ARCADE' 'd3e42d3cf491085fee743b0e41ff0b32e77a93437f146da91cf98bbe57736df2' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-arcade' '-' 'raw' '0x80010000'
build_program 'OVL1_TITLE_JP_SIM' 'OVL1_TITLE.bin' 'OVL1_TITLE_JP_SIM_EXE' "${OVL1_TITLE_JP_SIM_EXE:-}" 'config/gt2/OVL1_TITLE.LNK' 'src' 'include' 'VERSION_JP DISC_SIM' 'bc378f0eaa1ee8aa455329f032d308a84172c66dd19c6796357013e87ac908b9' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-sim' '-' 'raw' '0x80010000'
build_program 'OVL1_TITLE_JP_ARCADE' 'OVL1_TITLE.bin' 'OVL1_TITLE_JP_ARCADE_EXE' "${OVL1_TITLE_JP_ARCADE_EXE:-}" 'config/gt2/OVL1_TITLE.LNK' 'src' 'include' 'VERSION_JP DISC_ARCADE' '0928b2a24d801c764657dfc35efcf15ff34788e0c9a160a0f36065b404797e99' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-arcade' '-' 'raw' '0x80010000'
build_program 'OVL1_TITLE_EU_SIM' 'OVL1_TITLE.bin' 'OVL1_TITLE_EU_SIM_EXE' "${OVL1_TITLE_EU_SIM_EXE:-}" 'config/gt2/OVL1_TITLE.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_SIM' '72115c717cdca8912d3737ca910353c1cbe42ee727b50be160fbb1d67e75eeec' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-sim' '-' 'raw' '0x80010000'
build_program 'OVL1_TITLE_EU_ARCADE' 'OVL1_TITLE.bin' 'OVL1_TITLE_EU_ARCADE_EXE' "${OVL1_TITLE_EU_ARCADE_EXE:-}" 'config/gt2/OVL1_TITLE.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_ARCADE' '258a3d63b04a8182a9b0d82d23ba7817ffd5dc7c107f04e35163fa1623db896d' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-arcade' '-' 'raw' '0x80010000'
build_program 'OVL2_ARCADE' 'OVL2_ARCADE.bin' 'OVL2_ARCADE_EXE' "${OVL2_ARCADE_EXE:-}" 'config/gt2/OVL2_ARCADE.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_SIM' '12293f9deb0c0a3a3c0124d181ff5ac452722788cbc3f49f6cc908b1eb41cd81' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-sim' '-' 'raw' '0x80010000'
build_program 'OVL2_ARCADE_US_ARCADE' 'OVL2_ARCADE.bin' 'OVL2_ARCADE_US_ARCADE_EXE' "${OVL2_ARCADE_US_ARCADE_EXE:-}" 'config/gt2/OVL2_ARCADE.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_ARCADE' '3caea68c541f010c54e5374b63017eb4695eb72e9dc861a34f346129fb24d5f1' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-arcade' '-' 'raw' '0x80010000'
build_program 'OVL2_ARCADE_JP_SIM' 'OVL2_ARCADE.bin' 'OVL2_ARCADE_JP_SIM_EXE' "${OVL2_ARCADE_JP_SIM_EXE:-}" 'config/gt2/OVL2_ARCADE.LNK' 'src' 'include' 'VERSION_JP DISC_SIM' 'ab9175aa1b08ddeda49c1f3a29db21fc25995d5b1cdbc13542aead48be85654c' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-sim' '-' 'raw' '0x80010000'
build_program 'OVL2_ARCADE_JP_ARCADE' 'OVL2_ARCADE.bin' 'OVL2_ARCADE_JP_ARCADE_EXE' "${OVL2_ARCADE_JP_ARCADE_EXE:-}" 'config/gt2/OVL2_ARCADE.LNK' 'src' 'include' 'VERSION_JP DISC_ARCADE' '81dc0ca81b838f147c22a1be46445259590efd6f1f58df189ce212d33608ce00' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-arcade' '-' 'raw' '0x80010000'
build_program 'OVL2_ARCADE_EU_SIM' 'OVL2_ARCADE.bin' 'OVL2_ARCADE_EU_SIM_EXE' "${OVL2_ARCADE_EU_SIM_EXE:-}" 'config/gt2/OVL2_ARCADE.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_SIM' '224eab9c032d9c680b02de42e35457eb758cd3cbf50c1eb441d9e97370e31b25' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-sim' '-' 'raw' '0x80010000'
build_program 'OVL2_ARCADE_EU_ARCADE' 'OVL2_ARCADE.bin' 'OVL2_ARCADE_EU_ARCADE_EXE' "${OVL2_ARCADE_EU_ARCADE_EXE:-}" 'config/gt2/OVL2_ARCADE.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_ARCADE' '218d8253d0db6f02c824a642ecf912f815e2aeae7661320b6690fce17d99bac1' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-arcade' '-' 'raw' '0x80010000'
build_program 'OVL3_CARPREP' 'OVL3_CARPREP.bin' 'OVL3_CARPREP_EXE' "${OVL3_CARPREP_EXE:-}" 'config/gt2/OVL3_CARPREP.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_SIM' 'ae698801fa94b4143df6cc0dc8aa8e6ae15581314aa29c0ca9e6988e1c118eb0' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-sim' '-' 'raw' '0x80010000'
build_program 'OVL3_CARPREP_US_ARCADE' 'OVL3_CARPREP.bin' 'OVL3_CARPREP_US_ARCADE_EXE' "${OVL3_CARPREP_US_ARCADE_EXE:-}" 'config/gt2/OVL3_CARPREP.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_ARCADE' '31ad32c84c53d326aa383d4c1dd39b24abff6591ba472c8bc662d972cb23a68e' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-arcade' '-' 'raw' '0x80010000'
build_program 'OVL3_CARPREP_JP_SIM' 'OVL3_CARPREP.bin' 'OVL3_CARPREP_JP_SIM_EXE' "${OVL3_CARPREP_JP_SIM_EXE:-}" 'config/gt2/OVL3_CARPREP.LNK' 'src' 'include' 'VERSION_JP DISC_SIM' 'e9bbebaa13de0cd11c3ed54fd6adbb4ac6ebb690adb991d4d8ffb5cd27b9dfd7' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-sim' '-' 'raw' '0x80010000'
build_program 'OVL3_CARPREP_JP_ARCADE' 'OVL3_CARPREP.bin' 'OVL3_CARPREP_JP_ARCADE_EXE' "${OVL3_CARPREP_JP_ARCADE_EXE:-}" 'config/gt2/OVL3_CARPREP.LNK' 'src' 'include' 'VERSION_JP DISC_ARCADE' '1c2b55a71db770e0a8daa7e679bc86a9db3a6f67ecf3e02931513ae46ece57a4' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-arcade' '-' 'raw' '0x80010000'
build_program 'OVL3_CARPREP_EU' 'OVL3_CARPREP.bin' 'OVL3_CARPREP_EU_EXE' "${OVL3_CARPREP_EU_EXE:-}" 'config/gt2/OVL3_CARPREP.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_SIM' 'e2299b93cb4372539a094c3b04caa28672d156e6f7564bd1cf3ffd465115dbda' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-sim' '-' 'raw' '0x80010000'
build_program 'OVL4_GTMENU' 'OVL4_GTMENU.bin' 'OVL4_GTMENU_EXE' "${OVL4_GTMENU_EXE:-}" 'config/gt2/OVL4_GTMENU.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_SIM' 'c635f0c5a284ca5eb1a31d96aa0cf9d349fb2fb36e1ea2866fe9dbe35071af51' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-sim' '-' 'raw' '0x80010000'
build_program 'OVL4_GTMENU_US_ARCADE' 'OVL4_GTMENU.bin' 'OVL4_GTMENU_US_ARCADE_EXE' "${OVL4_GTMENU_US_ARCADE_EXE:-}" 'config/gt2/OVL4_GTMENU.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_ARCADE' '8d9ab0a9ffcf484090362ee9cb27d1d04193298e6c730cd2d5273588d0e6715c' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-arcade' '-' 'raw' '0x80010000'
build_program 'OVL4_GTMENU_JP_SIM' 'OVL4_GTMENU.bin' 'OVL4_GTMENU_JP_SIM_EXE' "${OVL4_GTMENU_JP_SIM_EXE:-}" 'config/gt2/OVL4_GTMENU.LNK' 'src' 'include' 'VERSION_JP DISC_SIM' 'b4324dbc567f1a128de5dd8c88f5437f765ec4c5d7d1b9ef39656c056022f865' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-sim' '-' 'raw' '0x80010000'
build_program 'OVL4_GTMENU_JP_ARCADE' 'OVL4_GTMENU.bin' 'OVL4_GTMENU_JP_ARCADE_EXE' "${OVL4_GTMENU_JP_ARCADE_EXE:-}" 'config/gt2/OVL4_GTMENU.LNK' 'src' 'include' 'VERSION_JP DISC_ARCADE' '244720552007d9929cf629389ecad892e038f4e217ee954e7b0c84c13e9df4ac' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-arcade' '-' 'raw' '0x80010000'
build_program 'OVL4_GTMENU_EU_SIM' 'OVL4_GTMENU.bin' 'OVL4_GTMENU_EU_SIM_EXE' "${OVL4_GTMENU_EU_SIM_EXE:-}" 'config/gt2/OVL4_GTMENU.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_SIM' 'eca4f857d9b257e130a0e901701373abd4c6b4dce17327e01806c0efcd6a26c9' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-sim' '-' 'raw' '0x80010000'
build_program 'OVL4_GTMENU_EU_ARCADE' 'OVL4_GTMENU.bin' 'OVL4_GTMENU_EU_ARCADE_EXE' "${OVL4_GTMENU_EU_ARCADE_EXE:-}" 'config/gt2/OVL4_GTMENU.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_ARCADE' 'cf90979a988b60a9ae826aed42637f21529d18ed7e056dd4dbb108e4b2f725cb' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-arcade' '-' 'raw' '0x80010000'
build_program 'OVL5_MOVIE' 'OVL5_MOVIE.bin' 'OVL5_MOVIE_EXE' "${OVL5_MOVIE_EXE:-}" 'config/gt2/OVL5_MOVIE.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_SIM' '872ae0a8b27f7bee1a5ec5474c2ab9bfd1be08cfc69ecd4d944d2db5dd2e7743' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-sim' '-' 'raw' '0x80010000'
build_program 'OVL5_MOVIE_US_ARCADE' 'OVL5_MOVIE.bin' 'OVL5_MOVIE_US_ARCADE_EXE' "${OVL5_MOVIE_US_ARCADE_EXE:-}" 'config/gt2/OVL5_MOVIE.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_ARCADE' 'bb37fa7dde6ff3a420e6fe6bf7c7730d3149f00b0fd2c1fa0e8499ae5e28749e' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-arcade' '-' 'raw' '0x80010000'
build_program 'OVL5_MOVIE_JP_SIM' 'OVL5_MOVIE.bin' 'OVL5_MOVIE_JP_SIM_EXE' "${OVL5_MOVIE_JP_SIM_EXE:-}" 'config/gt2/OVL5_MOVIE.LNK' 'src' 'include' 'VERSION_JP DISC_SIM' 'f2f2deb359fdcc29ce3579ee4560ed3eda615ae2e17742bc1eff886d63527702' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-sim' '-' 'raw' '0x80010000'
build_program 'OVL5_MOVIE_JP_ARCADE' 'OVL5_MOVIE.bin' 'OVL5_MOVIE_JP_ARCADE_EXE' "${OVL5_MOVIE_JP_ARCADE_EXE:-}" 'config/gt2/OVL5_MOVIE.LNK' 'src' 'include' 'VERSION_JP DISC_ARCADE' '8b1d01ba51ebcf606bb78692a087502563ace4ef7138548ef77f4e820897c3c7' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-arcade' '-' 'raw' '0x80010000'
build_program 'OVL5_MOVIE_EU_SIM' 'OVL5_MOVIE.bin' 'OVL5_MOVIE_EU_SIM_EXE' "${OVL5_MOVIE_EU_SIM_EXE:-}" 'config/gt2/OVL5_MOVIE.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_SIM' '207da2d779adeb0d3b5eded78c1df74cf331c322873cbb2446ae9930847668d4' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-sim' '-' 'raw' '0x80010000'
build_program 'OVL5_MOVIE_EU_ARCADE' 'OVL5_MOVIE.bin' 'OVL5_MOVIE_EU_ARCADE_EXE' "${OVL5_MOVIE_EU_ARCADE_EXE:-}" 'config/gt2/OVL5_MOVIE.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_ARCADE' '3e0bc54ecca997d8e0e5034e61960a2885a64592742d05f394fb5d419f9bb142' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-arcade' '-' 'raw' '0x80010000'
build_program 'BOOT' 'BOOT.bin' 'BOOT_EXE' "${BOOT_EXE:-}" 'config/gt2/BOOT.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_SIM' '675e86dc1faa7dadaf04e0297bd0d6996e787556ed443d3c97272f27499a9a08' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-sim' '-' 'raw' '0x80010000'
build_program 'BOOT_US_ARCADE' 'BOOT.bin' 'BOOT_US_ARCADE_EXE' "${BOOT_US_ARCADE_EXE:-}" 'config/gt2/BOOT.LNK' 'src' 'include' 'VERSION_US VERSION_WEST DISC_ARCADE' '5692c19b43bf1faf5f816c7c2e487a42cfd47a19421df8e7fbb2854ad9978306' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'usa-arcade' '-' 'raw' '0x80010000'
build_program 'BOOT_JP_SIM' 'BOOT.bin' 'BOOT_JP_SIM_EXE' "${BOOT_JP_SIM_EXE:-}" 'config/gt2/BOOT.LNK' 'src' 'include' 'VERSION_JP DISC_SIM' 'b8272c97f4d5a40ebf143fdb24c2b7db427a5c3a86bf5205a570d844adb6fafe' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-sim' '-' 'raw' '0x80010000'
build_program 'BOOT_JP_ARCADE' 'BOOT.bin' 'BOOT_JP_ARCADE_EXE' "${BOOT_JP_ARCADE_EXE:-}" 'config/gt2/BOOT.LNK' 'src' 'include' 'VERSION_JP DISC_ARCADE' '86b1c1bc7bfd643cc6874d90199737366d41a3cf5ea5df7f08d9d6919beb3b91' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'japan-arcade' '-' 'raw' '0x80010000'
build_program 'BOOT_EU_SIM' 'BOOT.bin' 'BOOT_EU_SIM_EXE' "${BOOT_EU_SIM_EXE:-}" 'config/gt2/BOOT.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_SIM' '6e70de984e284c23b93e719377263a7fda87bb4484b505325dd26ced0b06a80a' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-sim' '-' 'raw' '0x80010000'
build_program 'BOOT_EU_ARCADE' 'BOOT.bin' 'BOOT_EU_ARCADE_EXE' "${BOOT_EU_ARCADE_EXE:-}" 'config/gt2/BOOT.LNK' 'src' 'include' 'VERSION_EU VERSION_WEST REGION_PAL DISC_ARCADE' 'd159b99bdd10915d15f2393596aea9f328a7151c6b2e0deea1b1c10a6aaf07a2' '' '-' "$T_LINK" "$T_LINK_OS" '' '0' 'europe-arcade' '-' 'raw' '0x80010000'

if [ "$VERIFIED" -eq 0 ]; then
    echo "error: no matching program selected ($WANT_BUILDS)" >&2
    exit 1
fi
echo "Verified $VERIFIED executable(s) cleanly."

if [ -n "$REPORT_DIR" ]; then
    if [ "$VERIFIED" -eq 47 ]; then
        for _repstem in 'SCUS_944.88' 'SCUS_944.55' 'SCPS_101.17' 'SCPS_101.16' 'SCES_123.80' 'SCES_023.80'; do
            _rep="$CONFIG_DIR/reports/${_repstem}.json"
            if [ -f "$_rep" ]; then
                mkdir -p "$REPORT_DIR"
                cp "$_rep" "$REPORT_DIR/${_repstem}.json"
                echo "  committed report: $REPORT_DIR/${_repstem}.json"
            fi
        done
    else
        echo "  committed reports not copied: only $VERIFIED of 47 executables verified"
    fi
fi
