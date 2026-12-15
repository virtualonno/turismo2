#ifndef GLOBAL_TEXT_H
#define GLOBAL_TEXT_H

#include "gt2_config.h"

/*
 * Localized global UI text table populated by OVL1_TITLE from title_global_text
 * (7 language entries; 1961 B standard, 1976 B US Arcade, 1909 B JP Arcade).
 */
struct GlobalText {
#if GT2_US_ARCADE
    char lb_ft[7];
#else
    char lb_ft[6];
#endif
    char hp[3];
#if GT2_NTSC_ARCADE
    char text_1000rpm[10];
#else
    char text_1000rpm[8];
#endif
#if GT2_NTSC_ARCADE
    char dlb[6]; /* "%dlb" */
#else
    char dlb[5]; /* "%dlb" */
#endif
#if GT2_NTSC_ARCADE
    char dhp[6]; /* "%dhp" */
#else
    char dhp[5]; /* "%dhp" */
#endif
    char select_number_of_blocks[31];
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char not_enough_empty_blocks[34];
#else
    char not_enough_empty_blocks[31];
#endif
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
#if GT2_NTSC_ARCADE
    char overwrite_file[24];
#else
    char overwrite_file[23];
#endif
    char saving[19]; /* "Saving..." */
    char saving_complete[24];
    char try_saving_again[30];
    char saving_data_failed[25];
    char game_file_already_exists[45];
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char no_game_file_found[37];
#else
    char no_game_file_found[40];
#endif
    char loading_failed[23];
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char failed_to_create_game_file[35];
#else
    char failed_to_create_game_file[42];
#endif
    char no_replay_files_found[34];
    char no_replay_data_in_file[43];
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char failed_to_create_replay_file[40];
#else
    char failed_to_create_replay_file[47];
#endif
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
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char need_d_sector[24]; /* "need %d sector" */
#else
    char need_d_sector[23]; /* "need %d sector" */
#endif
    char press_l1_r1_for_delete_mode[32]; /* "Press L1 + R1 for Delete Mode" */
    char edit_replay_data_file[34];
    char ok[3];
    char cancel[10];
    char memory_card_slot[24];
    char slot1[13];
    char slot2[13];
    char no_memory_card_detected_2[29];
#if GT2_NTSC_ARCADE
    char change_slot[24];
#else
    char change_slot[18];
#endif
#if GT2_NTSC_ARCADE
    char load[11];
#else
    char load[10];
#endif
    char save[14];
    char start[10];
    char do_you_want_to_format_2[23];
    char yes[4];
    char no[5];
    char error[10];
#if GT2_NTSC_ARCADE
    char data_error[22];
#else
    char data_error[21];
#endif
    char do_you_want_to_overwrite[26];
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char d_sector[11]; /* "%d sector" */
#else
    char d_sector[15]; /* "%d sector" */
#endif
    char new_file[20];
    char exit[12];
    char ok_2[7];
    char exit_2[8];
    char retry[11];
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char ghost[9];
#else
    char ghost[16];
#endif
    char race[8];
    char time_trial[17];
    char license[13];
    char text_2p[4];
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char max_32_files[23];
#else
    char max_32_files[17];
#endif
    char data_is_too_large[25];
    char cr[4];
#if GT2_US_ARCADE
    char changes_are_not_saved[37];
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    char changes_are_not_saved[31];
#else
    char changes_are_not_saved[36];
#endif
    char cancel_2[21];
    char play[13];
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char cannot_play_ghost[27];
#else
    char cannot_play_ghost[42];
#endif
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char test_run[9];
#else
    char test_run[18];
#endif
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char championship[13];
#else
    char championship[14];
#endif
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char text_0_400m[7];
#else
    char text_0_400m[10];
#endif
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char text_0_1000m[8];
#else
    char text_0_1000m[11];
#endif
#if GT2_EARLY_JP_ARCADE_LAYOUT
    char max_speed[10];
#else
    char max_speed[21];
#endif
    char s_d[5]; /* "S-%d" */
    char ia_d[6]; /* "IA-%d" */
    char ib_d[6]; /* "IB-%d" */
    char ic_d[6]; /* "IC-%d" */
    char a_d[5]; /* "A-%d" */
    char b_d[5]; /* "B-%d" */
};

extern struct GlobalText g_global_text_table;

#endif /* GLOBAL_TEXT_H */
