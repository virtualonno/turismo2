#ifndef ARCADE_IMAGE_H
#define ARCADE_IMAGE_H

struct ArcadeImageRect { short x, y, w, h; };
struct ArcadeImageBlock { int size; struct ArcadeImageRect rect; };
extern void tim_upload_clut_to_rect(void *, struct ArcadeImageRect *);
extern void tim_upload_pixels_to_rect(void *, struct ArcadeImageRect *);
#endif
