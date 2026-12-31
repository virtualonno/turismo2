#ifndef SAVE_BLOCK_H
#define SAVE_BLOCK_H

extern int g_cardTransferProgress;

void card_init_game_save_header(unsigned char *buffer);
unsigned int card_has_save_block(unsigned char *header, int port);
unsigned int card_start_block_read(unsigned char *unused, int port, unsigned char *buffer);
unsigned int GetCardTransferTotal(unsigned char *unused);
int card_poll_operation_status(void);
int card_validate_read_block(unsigned char *unused, unsigned char *data);
void card_restore_game_save(unsigned char *unused, unsigned char *data);
#endif
