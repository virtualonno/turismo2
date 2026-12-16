#ifndef BOOT_HARDWARE_H
#define BOOT_HARDWARE_H

void boot_init_tick_counter(void);


void boot_vsync_callback(void);
void boot_wait_for_vsync_count_four(void);

extern void boot_init_hardware(void);

#endif
