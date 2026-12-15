#include "angle_wrap.h"

extern short gt_sin_tbl[5120];
extern short gt_cos_tbl[];
extern int fixed_mul_q12_low32_trunc(int a, int b);

void build_orientation_axes_q12(void *right_p, void *fwd_p, void *up_p, int pitch, int roll, int yaw)
{
    short *right = (short *)right_p;
    short *fwd = (short *)fwd_p;
    short *up = (short *)up_p;
    int sp = gt_sin_tbl[pitch & 0xfff];
    int cp = gt_cos_tbl[pitch & 0xfff];
    int sr = gt_sin_tbl[roll & 0xfff];
    int cr = gt_cos_tbl[roll & 0xfff];
    int sy = gt_sin_tbl[yaw & 0xfff];
    int cy = gt_cos_tbl[yaw & 0xfff];
    int cy_sr = fixed_mul_q12_low32_trunc(cy, sr);
    int sy_sr = fixed_mul_q12_low32_trunc(sy, sr);

    fwd[0] = fixed_mul_q12_low32_trunc(cy, cr);
    fwd[1] = fixed_mul_q12_low32_trunc(sy, cr);
    fwd[2] = -sr;
    right[0] = (cy_sr * sp + (-sy) * cp) / 4096;
    right[1] = (sy_sr * sp + cy * cp) / 4096;
    right[2] = fixed_mul_q12_low32_trunc(cr, sp);
    up[0] = (cy_sr * cp + sy * sp) / 4096;
    up[1] = (sy_sr * cp + (-cy) * sp) / 4096;
    up[2] = fixed_mul_q12_low32_trunc(cr, cp);
}

int angle_wrap_signed(int a)
{
    if (a < -2048) {
        while (a < -2048) {
            a += 4096;
        }
    } else {
        while (a >= 2048) {
            a -= 4096;
        }
    }
    return a;
}

int angle_delta(int a, int b)
{
    int d = angle_wrap_signed(a) - angle_wrap_signed(b);

    if (d >= 2048) {
        d -= 4096;
    } else if (d < -2048) {
        d += 4096;
    }
    return d;
}
