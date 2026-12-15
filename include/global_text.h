#ifndef GLOBAL_TEXT_H
#define GLOBAL_TEXT_H

#include "gt2_config.h"
#include "gt2_text_layout.h"

/*
 * Localized global UI text table populated by OVL1_TITLE from title_global_text
 * (7 language entries; 1961 B standard, 1976 B US Arcade, 1909 B JP Arcade).
 */
struct GlobalText {
    char lb_ft[GT2_TEXT_LB_FT_LEN];
    char hp[3];
    char text_1000rpm[GT2_TEXT_TEXT_1000RPM_LEN];
    char dlb[GT2_TEXT_DLB_LEN]; /* "%dlb" */
    char dhp[GT2_TEXT_DHP_LEN]; /* "%dhp" */
    char select_number_of_blocks[31];
    char not_enough_empty_blocks[GT2_TEXT_NOT_ENOUGH_EMPTY_BLOCKS_LEN];
    char select_a_slot[29];
    char checking_slot[30]; /* "Checking Slot..." */
    char please_do_not_remove_memory_card[43];
    char no_memory_card_detected[29];
    char failed_to_read_memory_card[41];
    char memory_card_is_not_formatted[33];
    char do_you_want_to_format[24];
    char formatting[25]; /* "Formatting..." */
    char formatting_failed[29];
    char checking_replay_file[35];
    char creating_file[25]; /* "Creating File..." */
    char creating_file_failed[32];
    char start_loading[21];
    char loading[19]; /* "Loading..." */
    char loading_complete[23];
    char loading_data_failed[29];
    char start_saving[21];
    char overwrite_file[GT2_TEXT_OVERWRITE_FILE_LEN];
    char saving[19]; /* "Saving..." */
    char saving_complete[24];
    char try_saving_again[30];
    char saving_data_failed[25];
    char game_file_already_exists[45];
    char no_game_file_found[GT2_TEXT_NO_GAME_FILE_FOUND_LEN];
    char loading_failed[23];
    char failed_to_create_game_file[GT2_TEXT_FAILED_TO_CREATE_GAME_FILE_LEN];
    char no_replay_files_found[34];
    char no_replay_data_in_file[43];
    char failed_to_create_replay_file[GT2_TEXT_FAILED_TO_CREATE_REPLAY_FILE_LEN];
    char loading_failed_2[23];
    char no_matching_data_found[39];
    char rename_title[23];
    char save_changes[25];
    char create_new_file[22];
    char overwrite_file_2[21];
    char delete_file[16];
    char save_replay[20];
    char memory_card_1[17];
    char memory_card_2[17];
    char total_d_replay[25]; /* "total %d replay" */
    char d_d_sector_free[23]; /* "%d/%d sector free" */
    char need_d_sector[GT2_TEXT_NEED_D_SECTOR_LEN]; /* "need %d sector" */
    char press_l1_r1_for_delete_mode[32]; /* "Press L1 + R1 for Delete Mode" */
    char edit_replay_data_file[34];
    char ok[3];
    char cancel[10];
    char memory_card_slot[24];
    char slot1[13];
    char slot2[13];
    char no_memory_card_detected_2[29];
    char change_slot[GT2_TEXT_CHANGE_SLOT_LEN];
    char load[GT2_TEXT_LOAD_LEN];
    char save[14];
    char start[10];
    char do_you_want_to_format_2[23];
    char yes[4];
    char no[5];
    char error[10];
    char data_error[GT2_TEXT_DATA_ERROR_LEN];
    char do_you_want_to_overwrite[26];
    char d_sector[GT2_TEXT_D_SECTOR_LEN]; /* "%d sector" */
    char new_file[20];
    char exit[12];
    char ok_2[7];
    char exit_2[8];
    char retry[11];
    char ghost[GT2_TEXT_GHOST_LEN];
    char race[8];
    char time_trial[17];
    char license[13];
    char text_2p[4];
    char max_32_files[GT2_TEXT_MAX_32_FILES_LEN];
    char data_is_too_large[25];
    char cr[4];
    char changes_are_not_saved[GT2_TEXT_CHANGES_ARE_NOT_SAVED_LEN];
    char cancel_2[21];
    char play[13];
    char cannot_play_ghost[GT2_TEXT_CANNOT_PLAY_GHOST_LEN];
    char test_run[GT2_TEXT_TEST_RUN_LEN];
    char championship[GT2_TEXT_CHAMPIONSHIP_LEN];
    char text_0_400m[GT2_TEXT_TEXT_0_400M_LEN];
    char text_0_1000m[GT2_TEXT_TEXT_0_1000M_LEN];
    char max_speed[GT2_TEXT_MAX_SPEED_LEN];
    char s_d[5]; /* "S-%d" */
    char ia_d[6]; /* "IA-%d" */
    char ib_d[6]; /* "IB-%d" */
    char ic_d[6]; /* "IC-%d" */
    char a_d[5]; /* "A-%d" */
    char b_d[5]; /* "B-%d" */
};

extern struct GlobalText g_global_text_table;

#endif /* GLOBAL_TEXT_H */
