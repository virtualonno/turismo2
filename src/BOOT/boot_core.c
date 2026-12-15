#include "boot_core.h"

extern unsigned char g_five_character_decode_table[];
extern unsigned char g_car_code_ascii_lookup[];

void boot_build_case_insensitive_char_map(void)
{
    int i = 0;
    unsigned char *p = g_five_character_decode_table;
    unsigned char c;

    while ((c = *p) != 0) {
        g_car_code_ascii_lookup[c - 32] = i;
        if (c >= 'a' && c <= 'z')
            g_car_code_ascii_lookup[c - 64] = i;
        p++;
        i++;
    }
}

void boot_resource_init_noop(void)
{
}
