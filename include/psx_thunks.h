#ifndef PSX_THUNKS_H
#define PSX_THUNKS_H

/* Place each entry immediately before its C body. The last instruction
 * falls through with the arguments in their new ABI registers. Only
 * the body needs a return address or a stack frame. */

/* The assembler spells a0..a3 as $4..$7. Forward right to left so that
 * the state address can occupy a0 without losing any incoming arguments. */
#define PSX_PASS_A2_IN_A3 "\tmove $7, $6\n"
#define PSX_PASS_A1_IN_A2 "\tmove $6, $5\n"
#define PSX_PASS_A0_IN_A1 "\tmove $5, $4\n"
#define PSX_SECTOR_TO_BYTES_A1 "\tsll $5, $5, 11\n"
#define PSX_NEGATE_A0 "\tsub $4, $0, $4\n"
#define PSX_FONT_IN_A0 "\tlui $4, %hi(activeFormatFont)\n\tlw $4, %lo(activeFormatFont)($4)\n\tnop\n"
#define PSX_RACE_ROW_REVEAL_TASK_IN_A0 "\tla $4, g_race_row_reveal_task\n"
#define PSX_CD_STREAM_STATE_IN_A0 "\tla $4, g_cd_stream_state\n"
#define PSX_CARD_OP_STATE_IN_A0 "\tla $4, g_card_op_state\n"
#define PSX_CARD_MANAGER_STATE_IN_A0 "\tla $4, g_card_manager_state\n"
#define PSX_DISPLAY_VSYNC_STATE_IN_A0 "\tla $4, g_display_vsync_state\n"
#define PSX_OVERLAY_ARCHIVE_TABLE_IN_A0 "\tla $4, g_overlay_archive_table\n"
#define PSX_PAD_PORTS_STATE_IN_A0 "\tla $4, g_pad_ports_state\n"
#define PSX_SPU_HARDWARE_CONTEXT_IN_A0 "\tla $4, g_spu_hardware_context\n"

#define PSX_ENTRY_race_init_row_reveal_task() \
    __asm__(".text\n.align 2\n.globl race_init_row_reveal_task\nrace_init_row_reveal_task:\n" \
            PSX_RACE_ROW_REVEAL_TASK_IN_A0)
#define PSX_ENTRY_race_remove_row_reveal_task() \
    __asm__(".text\n.align 2\n.globl race_remove_row_reveal_task\nrace_remove_row_reveal_task:\n" \
            PSX_RACE_ROW_REVEAL_TASK_IN_A0)

#define PSX_ENTRY_race_update_row_reveal_task() \
    __asm__(".text\n.align 2\n.globl race_update_row_reveal_task\nrace_update_row_reveal_task:\n" \
            PSX_RACE_ROW_REVEAL_TASK_IN_A0)

#define PSX_ENTRY_gtmenu_texture_stream_sector_callback() \
    __asm__(".text\n.align 2\n.globl gtmenu_texture_stream_sector_callback\ngtmenu_texture_stream_sector_callback:\n" \
            PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_sync_callback() \
    __asm__(".text\n.align 2\ncd_stream_sync_callback:\n" \
            PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_ready_callback() \
    __asm__(".text\n.align 2\ncd_stream_ready_callback:\n" \
            PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_ring_sector_callback() \
    __asm__(".text\n.align 2\n.globl cd_stream_ring_sector_callback\ncd_stream_ring_sector_callback:\n" \
            PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_font_texture_stream_callback() \
    __asm__(".text\n.align 2\nfont_texture_stream_callback:\n" \
            PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_sound_bank_stream_sector_callback() \
    __asm__(".text\n.align 2\n.globl sound_bank_stream_sector_callback\nsound_bank_stream_sector_callback:\n" \
            PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_buffer_sector_callback() \
    __asm__(".text\n.align 2\n.globl cd_stream_buffer_sector_callback\ncd_stream_buffer_sector_callback:\n" \
            PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_CD_STREAM_STATE_IN_A0)

#define PSX_ENTRY_card_poll_operation_status() \
    __asm__(".text\n.align 2\n.globl card_poll_operation_status\ncard_poll_operation_status:\n" \
            PSX_CARD_OP_STATE_IN_A0)

#define PSX_ENTRY_cardHandleSectorTransferResult() \
    __asm__(".text\n.align 2\n.globl cardHandleSectorTransferResult\ncardHandleSectorTransferResult:\n" \
            PSX_PASS_A2_IN_A3 PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_CARD_OP_STATE_IN_A0)
#define PSX_ENTRY_card_create_file_step() \
    __asm__(".text\n.align 2\n.globl card_create_file_step\ncard_create_file_step:\n" \
            PSX_PASS_A2_IN_A3 PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_CARD_OP_STATE_IN_A0)
#define PSX_ENTRY_card_format_slot_step() \
    __asm__(".text\n.align 2\n.globl card_format_slot_step\ncard_format_slot_step:\n" \
            PSX_PASS_A2_IN_A3 PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_CARD_OP_STATE_IN_A0)

#define PSX_ENTRY_card_manager_vsync_update() \
    __asm__(".text\n.align 2\n.globl card_manager_vsync_update\ncard_manager_vsync_update:\n" \
            PSX_CARD_MANAGER_STATE_IN_A0)
#define PSX_ENTRY_card_manager_init() \
    __asm__(".text\n.align 2\n.globl card_manager_init\ncard_manager_init:\n" \
            PSX_CARD_MANAGER_STATE_IN_A0)
#define PSX_ENTRY_card_manager_shutdown() \
    __asm__(".text\n.align 2\n.globl card_manager_shutdown\ncard_manager_shutdown:\n" \
            PSX_CARD_MANAGER_STATE_IN_A0)

#define PSX_ENTRY_cd_stream_init_driver() \
    __asm__(".text\n.align 2\n.globl cd_stream_init_driver\ncd_stream_init_driver:\n" \
            PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_wait_idle() \
    __asm__(".text\n.align 2\n.globl cd_stream_wait_idle\ncd_stream_wait_idle:\n" \
            PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_poll_completion() \
    __asm__(".text\n.align 2\n.globl cd_stream_poll_completion\ncd_stream_poll_completion:\n" \
            PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_vsync_update() \
    __asm__(".text\n.align 2\ncd_stream_vsync_update:\n" \
            PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_reset() \
    __asm__(".text\n.align 2\n.globl cd_stream_reset\ncd_stream_reset:\n" \
            PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_reset_ring() \
    __asm__(".text\n.align 2\n.globl cd_stream_reset_ring\ncd_stream_reset_ring:\n" \
            PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_get_sector_address() \
    __asm__(".text\n.align 2\n.globl cd_stream_get_sector_address\ncd_stream_get_sector_address:\n" \
            PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_pop_sector() \
    __asm__(".text\n.align 2\n.globl cd_stream_pop_sector\ncd_stream_pop_sector:\n" \
            PSX_CD_STREAM_STATE_IN_A0)
#define PSX_ENTRY_cd_stream_wait_for_sector() \
    __asm__(".text\n.align 2\n.globl cd_stream_wait_for_sector\ncd_stream_wait_for_sector:\n" \
            PSX_CD_STREAM_STATE_IN_A0)

#define PSX_ENTRY_cd_stream_cmd() \
    __asm__(".text\n.align 2\n.globl cd_stream_cmd\ncd_stream_cmd:\n" \
            PSX_PASS_A0_IN_A1 PSX_CD_STREAM_STATE_IN_A0)

#define PSX_ENTRY_cd_stream_seek_sector() \
    __asm__(".text\n.align 2\n.globl cd_stream_seek_sector\ncd_stream_seek_sector:\n" \
            PSX_SECTOR_TO_BYTES_A1)
#define PSX_ENTRY_cd_stream_inflate_sector_with_buffers() \
    __asm__(".text\n.align 2\n.globl cd_stream_inflate_sector_with_buffers\ncd_stream_inflate_sector_with_buffers:\n" \
            PSX_SECTOR_TO_BYTES_A1)
#define PSX_ENTRY_cd_stream_inflate_sector() \
    __asm__(".text\n.align 2\n.globl cd_stream_inflate_sector\ncd_stream_inflate_sector:\n" \
            PSX_SECTOR_TO_BYTES_A1)
#define PSX_ENTRY_resident_read_volume_data() \
    __asm__(".text\n.align 2\n.globl resident_read_volume_data\nresident_read_volume_data:\n" \
            PSX_SECTOR_TO_BYTES_A1)
#define PSX_ENTRY_resident_inflate_volume_data() \
    __asm__(".text\n.align 2\n.globl resident_inflate_volume_data\nresident_inflate_volume_data:\n" \
            PSX_SECTOR_TO_BYTES_A1)

#define PSX_ENTRY_disp_init() \
    __asm__(".text\n.align 2\n.globl disp_init\ndisp_init:\n" \
            PSX_DISPLAY_VSYNC_STATE_IN_A0)
#define PSX_ENTRY_disp_sync_interlace() \
    __asm__(".text\n.align 2\n.globl disp_sync_interlace\ndisp_sync_interlace:\n" \
            PSX_DISPLAY_VSYNC_STATE_IN_A0)
#define PSX_ENTRY_disp_vsync_callback() \
    __asm__(".text\n.align 2\n.globl disp_vsync_callback\ndisp_vsync_callback:\n" \
            PSX_DISPLAY_VSYNC_STATE_IN_A0)
#define PSX_ENTRY_disp_gpu_dma_complete() \
    __asm__(".text\n.align 2\n.globl disp_gpu_dma_complete\ndisp_gpu_dma_complete:\n" \
            PSX_DISPLAY_VSYNC_STATE_IN_A0)

#define PSX_ENTRY_disp_set_video_mode() \
    __asm__(".text\n.align 2\n.globl disp_set_video_mode\ndisp_set_video_mode:\n" \
            PSX_PASS_A0_IN_A1 PSX_DISPLAY_VSYNC_STATE_IN_A0)
#define PSX_ENTRY_disp_wait_vsync() \
    __asm__(".text\n.align 2\n.globl disp_wait_vsync\ndisp_wait_vsync:\n" \
            PSX_PASS_A0_IN_A1 PSX_DISPLAY_VSYNC_STATE_IN_A0)

#define PSX_ENTRY_disp_set_h_range() \
    __asm__(".text\n.align 2\n.globl disp_set_h_range\ndisp_set_h_range:\n" \
            PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_DISPLAY_VSYNC_STATE_IN_A0)
#define PSX_ENTRY_disp_set_v_range() \
    __asm__(".text\n.align 2\n.globl disp_set_v_range\ndisp_set_v_range:\n" \
            PSX_PASS_A1_IN_A2 PSX_PASS_A0_IN_A1 PSX_DISPLAY_VSYNC_STATE_IN_A0)

#define PSX_ENTRY_font_vprintf_put_char() \
    __asm__(".text\n.align 2\n.globl font_vprintf_put_char\nfont_vprintf_put_char:\n" \
            PSX_PASS_A0_IN_A1 PSX_FONT_IN_A0)

#define PSX_ENTRY_overlay_load_by_index() \
    __asm__(".text\n.align 2\noverlay_load_by_index:\n" \
            PSX_PASS_A0_IN_A1 PSX_OVERLAY_ARCHIVE_TABLE_IN_A0)

#define PSX_ENTRY_pad_ports_start() \
    __asm__(".text\n.align 2\n.globl pad_ports_start\npad_ports_start:\n" \
            PSX_PAD_PORTS_STATE_IN_A0)
#define PSX_ENTRY_pad_ports_vsync_callback() \
    __asm__(".text\n.align 2\n.globl pad_ports_vsync_callback\npad_ports_vsync_callback:\n" \
            PSX_PAD_PORTS_STATE_IN_A0)

#define PSX_ENTRY_stream_volume_sound_bank_by_index() \
    __asm__(".text\n.align 2\n.globl stream_volume_sound_bank_by_index\nstream_volume_sound_bank_by_index:\n" \
            PSX_NEGATE_A0)

#define PSX_ENTRY_spu_dma_complete() \
    __asm__(".text\n.align 2\n.globl spu_dma_complete\nspu_dma_complete:\n" \
            PSX_SPU_HARDWARE_CONTEXT_IN_A0)
#define PSX_ENTRY_spu_init_hardware() \
    __asm__(".text\n.align 2\n.globl spu_init_hardware\nspu_init_hardware:\n" \
            PSX_SPU_HARDWARE_CONTEXT_IN_A0)

#endif
