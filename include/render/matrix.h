#ifndef MATRIX_H
#define MATRIX_H

#include <sys/types.h>
#include <libgte.h>

MATRIX *matrix_set_euler_rotation(MATRIX *m, int x, int y, int z);
long matrix_translation_highest_bit_with_margin(const MATRIX *m, long margin);

struct ModelLodThresholdTable;
extern short *BuildRotationMatrixXYZ(short *m, int y, int x, int z);
extern MATRIX *matrix_copy(MATRIX *dst, const MATRIX *src);
extern MATRIX *matrix_scale_local_axes(MATRIX *m, int x, int y, int z);
extern long *matrix_set_identity(long *m);
extern MATRIX *matrix_postmultiply_transform(MATRIX *m, MATRIX *rhs);
struct GtePackedRotationMatrix;
extern unsigned int matrix_rotate_svector_to_vector(unsigned int destinationVector, volatile struct GtePackedRotationMatrix *rotationMatrix, unsigned int sourceVector);
extern void model_lod_square_distance_thresholds(struct ModelLodThresholdTable *data);
extern unsigned long model_lod_compute_scaled_distance_squared(struct ModelLodThresholdTable *table, long *position_q14, long distance_scale_q12);
extern int model_lod_find_threshold_index(struct ModelLodThresholdTable *table, unsigned long distance_squared);

#endif
