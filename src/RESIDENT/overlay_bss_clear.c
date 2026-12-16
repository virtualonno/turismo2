#include <memory.h>
#include "overlay_bss_clear.h"

int g_movie_base_lba;
unsigned char g_overlay_transition_state[32];

extern char _edata[];
extern char _fbss[];

void overlay_clear_edata_to_fbss(void)
{
    memset(_edata, 0, _fbss - _edata);
}
