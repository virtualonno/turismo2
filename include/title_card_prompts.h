#ifndef TITLE_CARD_PROMPTS_H
#define TITLE_CARD_PROMPTS_H

int title_load_confirm_block_read(int phase);
int title_load_mode_prompt(int phase);
int title_load_continue_prompt(int phase);
int title_load_delay_before_slot_selection(int msg);
int title_load_check_card_and_save(int phase);
int title_load_card_status_retry_prompt(int phase);
int title_load_save_not_found_prompt(int phase);

#endif
