#include "gtmenu/gtmenu_license_car_table.h"
#include "menu/menu_name.h"
#include "gtmenu_hooks_internal.h"

void GTMenuPrepareLEventSession(const char *name)
{
    unsigned long size = 0x10bd8;
    unsigned char *buffer = (unsigned char *)(((unsigned long)g_race_block_base + size) & ~3UL);
    GTMenuBuildLicenseTestSessionConfig(name);
    gtmenu_build_license_car_table(buffer);
}
