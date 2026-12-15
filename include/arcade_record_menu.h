#ifndef ARCADE_RECORD_MENU_H
#define ARCADE_RECORD_MENU_H

struct RecordViewConfig;

void *arcade_record_menu_configure(struct RecordViewConfig *config);
void arcade_record_menu_init(void);
int arcade_record_menu_update(unsigned int *input);
void arcade_record_menu_draw(unsigned long *ot);

#endif
