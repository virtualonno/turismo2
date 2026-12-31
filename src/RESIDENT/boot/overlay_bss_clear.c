#include <memory.h>
#include "boot/overlay_bss_clear.h"
#include "../resident_internal.h"

int g_movie_base_lba;
unsigned char g_overlay_transition_state[32];

void overlay_clear_edata_to_fbss(void)
{
    memset(_edata, 0, _fbss - _edata);
}
