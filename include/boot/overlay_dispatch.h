#ifndef OVERLAY_DISPATCH_H
#define OVERLAY_DISPATCH_H

extern char boot_load_gt2_overlay[];

void boot_initialize_game(void);
void overlay_load_by_index(int);
void overlay_dispatch_entry(void);
void overlay_switch_to_default_entry(int mode);

#endif
