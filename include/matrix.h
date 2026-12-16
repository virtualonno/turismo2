#ifndef MATRIX_H
#define MATRIX_H

#include <sys/types.h>
#include <libgte.h>

MATRIX *matrix_set_euler_rotation(MATRIX *m, int x, int y, int z);
long matrix_translation_highest_bit_with_margin(const MATRIX *m, long margin);

struct ModelLodThresholdTable;
extern MATRIX *matrix_copy(MATRIX *dst, const MATRIX *src);
extern MATRIX *matrix_scale_local_axes(MATRIX *m, int x, int y, int z);
extern unsigned long model_lod_compute_scaled_distance_squared(struct ModelLodThresholdTable *table, long *position_q14, long distance_scale_q12);
extern int model_lod_find_threshold_index(struct ModelLodThresholdTable *table, unsigned long distance_squared);

#endif
