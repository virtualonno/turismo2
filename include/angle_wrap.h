#ifndef ANGLE_WRAP_H
#define ANGLE_WRAP_H

extern short gt_sin_tbl[];
extern short gt_cos_tbl[];
extern int fixed_mul_q12_low32_trunc(int a, int b);

void build_orientation_axes_q12(short *right, short *fwd, short *up, int pitch, int roll, int yaw);
int angle_wrap_signed(int a);
int angle_delta(int a, int b);

#endif
