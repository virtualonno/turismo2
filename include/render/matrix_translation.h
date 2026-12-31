#ifndef MATRIX_TRANSLATION_H
#define MATRIX_TRANSLATION_H

#ifdef __cplusplus
extern "C" {
#endif

struct Frustum;
void matrix_set_translation_xyz(struct Frustum *ctx, unsigned int highest_bit, unsigned int precision, unsigned int shift);

#ifdef __cplusplus
}
#endif

#endif
