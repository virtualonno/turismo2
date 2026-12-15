#ifndef ANGLE_WRAP_H
#define ANGLE_WRAP_H

void build_orientation_axes_q12(void *right_p, void *fwd_p, void *up_p, int pitch, int roll, int yaw);
int angle_wrap_signed(int a);
int angle_delta(int a, int b);

#endif
