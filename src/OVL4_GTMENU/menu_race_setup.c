#include "gtmenu_license_car_table.h"
#include "menu_name.h"

struct RaceSessionConfig;
extern unsigned char g_race_block_base;
void GTMenuPrepareLEventSession(const char *name)
{
    unsigned long size = 0x10bd8;
    void *buffer = (void *)(((unsigned long)&g_race_block_base + size) & ~3UL);
    GTMenuBuildLicenseTestSessionConfig(name);
    gtmenu_build_license_car_table(buffer);
}
