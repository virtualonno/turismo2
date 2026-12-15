#ifndef MATRIX_H
#define MATRIX_H

#include <sys/types.h>
#include <libgte.h>

MATRIX *matrix_set_euler_rotation(MATRIX *m, int x, int y, int z);
long matrix_translation_highest_bit_with_margin(const MATRIX *m, long margin);

#endif
