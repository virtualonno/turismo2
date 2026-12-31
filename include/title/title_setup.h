#ifndef TITLE_SETUP_H
#define TITLE_SETUP_H

#include "render/texture_state.h"

struct TitleSetup {
    signed char *data;
    struct TextureState *textures;
    void *state;
    void *fonts[3];
    int size;
};


extern short g_title_hook_menu_list[26];
extern struct TitleSetup g_title_menu_handler_data;
extern struct TitlePageData g_title_setup_page_data;
#endif
