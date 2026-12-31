#include "title/title_key_helpers.h"

void title_selection_sound_transition_draw(void)
{
}

int title_encode_binding_key(int key)
{
    if (key == 9)
        return 0x81;
    if (key == 10)
        return 0x82;
    if (key == 4)
        return 0x83;
    return key;
}
