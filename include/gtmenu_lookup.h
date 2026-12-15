#ifndef GTMENU_LOOKUP_H
#define GTMENU_LOOKUP_H
#include "gt2_config.h"
#include "gt2_text_layout.h"

typedef struct {
    unsigned short key;
    unsigned short pad[3];
} GtMenuLookupEntry;

#define GTMENU_GLYPH_LOOKUP_A_ENTRY_COUNT GT2_GLYPH_A_COUNT

extern short g_gtmenu_lookup_a[256];
extern short g_gtmenu_lookup_b[256];
extern GtMenuLookupEntry g_gtmenu_table_a[GTMENU_GLYPH_LOOKUP_A_ENTRY_COUNT];
extern GtMenuLookupEntry g_gtmenu_table_b[24];

void gtmenu_init_lookup_tables(void);


int gtmenu_draw_garage_text_run(void *ot, int string, int x, int y, unsigned int color);
int gtmenu_draw_buffer_text(void *ot, const char *string, int x, int y, unsigned int color);
int gtmenu_measure_wtext(const unsigned short *s);
int gtmenu_draw_wtext_left(void *context, int text, int x, int y, unsigned int color, int alternate);
int gtmenu_draw_wtext_right(void *context, const unsigned short *text, int x, int y, unsigned int color, int alternate);
int gtmenu_draw_text_left(void *context, const char *text, int x, int y, unsigned int color, int alternate);
int gtmenu_draw_text_right(void *context, const char *text, int x, int y, unsigned int color, int alternate);
#endif
