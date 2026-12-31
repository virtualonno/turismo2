#ifndef TITLE_CONTEXT_H
#define TITLE_CONTEXT_H

struct TitleTextCtx {
    unsigned int font_and_flags[4];
    unsigned int *ot;
    unsigned int color;
    unsigned char reserved[4];
    unsigned char flag;
    unsigned char tail[3];
};

/* The resident disc loader stages GT2.OVL at the start of overlay BSS
 * (see overlay_dispatch.c). The first directory entry is an offset/size
 * pair. After the loader clears the area the title uses the size word
 * for its texture context; no title access to the offset is known. */
struct TitleOverlayHead {
    unsigned int offset;
    union {
        unsigned int size;
        struct TextureState *textures;
    } work;
};

#ifndef __cplusplus
extern struct TitleOverlayHead g_title_overlay_head;
extern unsigned char g_title_ctx_state[];
struct BaseMenu;
extern struct BaseMenu *g_title_menu_ptr;
extern unsigned char *g_title_font_end;
#endif

#endif
