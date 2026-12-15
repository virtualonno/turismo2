#ifndef SAVE_BLOCK_H
#define SAVE_BLOCK_H

extern int g_cardTransferProgress;

void card_init_game_save_header(void *buffer);
unsigned int card_has_save_block(void *header, int port);
unsigned int card_start_block_read(void *header, int port, void *buffer);
unsigned int GetCardTransferTotal(void *header);
int card_poll_operation_status(void);
int card_validate_read_block(void *header, unsigned char *buffer);
void card_restore_game_save(void *header, unsigned char *data);
#endif
