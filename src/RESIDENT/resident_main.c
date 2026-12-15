#include "gt2_config.h"
#include "gt2_race_config.h"
#include "overlay_dispatch.h"
#include "runtime_ctors.h"

extern void boot_initialize_game(void);

int resident_main(void)
{
    __main();
    boot_initialize_game();
    overlay_dispatch_entry();
    overlay_switch_to_default_entry(GT2_RACE_DEFAULT_RETURN);
    return 0;
}
