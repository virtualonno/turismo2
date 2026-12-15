#ifndef MENU_DRAW_H
#define MENU_DRAW_H

#ifdef __cplusplus
extern "C" {
#endif

/* The GPU tile's four coordinate halfwords follow its link and color words. */
void *menu_alloc_clip(void *ordering_table, unsigned int rgb);
int drawSpacedText(void *font, char *text, int x, int y, int spacing);

#ifdef __cplusplus
}
#endif

#endif
