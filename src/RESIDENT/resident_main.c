#include "gt2_config.h"
#include "overlay_dispatch.h"
#include "runtime_ctors.h"

extern void boot_initialize_game(void);

int resident_main(void)
{
    __main();
    boot_initialize_game();
    overlay_dispatch_entry();
#if GT2_DISC_ARCADE
    overlay_switch_to_default_entry(5);
#else
    overlay_switch_to_default_entry(1);
#endif
    return 0;
}
