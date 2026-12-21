#ifndef RACE_COURSE_RENDER_H
#define RACE_COURSE_RENDER_H

extern unsigned int race_render_course_sectors(unsigned int view_context, unsigned int course_context, unsigned int use_alternate_geometry);
extern void race_render_visible_course_objects(unsigned int view_context, unsigned int course_context, unsigned int visible_group_mask);

extern void race_render_unclipped_object_part(unsigned char *part);
extern void race_render_clipped_object_part(unsigned char *part);
extern void race_render_unclipped_sector_part(unsigned char *part);
extern void race_render_clipped_sector_part(unsigned char *part);
extern int SetupModelClipParameters(unsigned char *scratch, int scale, int threshold, int shift);
extern unsigned int TestModelBoundsClip(unsigned char *scratch, unsigned char *min_bounds, unsigned char *max_bounds);
extern void matrix_to_rot(short *rot, short *matrix);

extern short gt_sin_tbl[];
extern unsigned long *g_prim_buf_ptr;
extern unsigned int *g_prim_buf_end;
extern unsigned char g_race_render_options[];

#endif
