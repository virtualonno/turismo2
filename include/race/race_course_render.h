#ifndef RACE_COURSE_RENDER_H
#define RACE_COURSE_RENDER_H

#include <sys/types.h>
#include <libgte.h>

extern unsigned int race_render_course_sectors(unsigned int view_context, unsigned int course_context, unsigned int use_alternate_geometry);
extern void race_render_visible_course_objects(unsigned int view_context, unsigned int course_context, unsigned int visible_group_mask);

extern void race_render_unclipped_object_part(unsigned char *part);
extern void race_render_clipped_object_part(unsigned char *part);
extern void race_render_unclipped_sector_part(unsigned char *part);
extern void race_render_clipped_sector_part(unsigned char *part);
extern void SetupModelClipParameters(struct Frustum *context, unsigned int scale, unsigned int precision, unsigned int shift);
extern unsigned int TestModelBoundsClip(struct Frustum *frustum, SVECTOR *min, SVECTOR *max);
struct Frustum;
struct CameraMatrix;
extern void matrix_to_rot(short *rot, struct CameraMatrix *matrix);

extern short gt_sin_tbl[];
extern unsigned long *g_prim_buf_ptr;
extern unsigned int *g_prim_buf_end;
extern unsigned char g_race_render_options[];

#endif
