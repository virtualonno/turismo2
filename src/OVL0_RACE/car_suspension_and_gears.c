/*
 * Per-wheel suspension spring/damper/anti-roll integration (scratchpad SPAD),
 * pitch/roll body dynamics, and automatic transmission shift logic.
 */
#include "psx_scratchpad.h"
#include "car_suspension_and_gears.h"
#include "angle_wrap.h"
#include "race_car_simulation.h"
#include "race_progress.h"

extern int fixed_mul_q12_low32_trunc(int a, int b);
extern int fixed_mul_q12_trunc(int a, int b);
extern int fixed_mul_q12_floor64(int, int);
extern int ComputeSquareRoot(unsigned x, int fraction);

struct SuspCar {
    char pad_00[1796];
    int inv_dt;
};

struct SuspWheel {
    char pad_00[8];
    int force_total;
    char pad_0c[4];
    short comp;
    short comp_vel;
    char pad_14[52];
    int spring_f;
    int damper_f;
};

struct SuspSpec {
    short bump_start;
    short min_comp;
    short max_comp;
    short pad_06;
    short ride_offset;
    short pad_0a;
    int k_spring;
    int neg_offset;
    int neg_base;
    int neg_scale;
    int pos_offset;
    int pos_base;
    int pos_scale;
    int arb_k;
    int k_bump;
    short pad_30;
    short preload;
};

/* Updates wheel compression and nonnegative preloaded load. Returns the spring and damper contribution before preload. */
static int update_wheel_suspension_force(struct SuspCar *car, struct SuspWheel *wheel, int comp, struct SuspSpec *spec, int wheel_idx)
{
    int clamped_comp;
    int spring_force;
    int compression_velocity;
    int avg_compression_velocity;
    int damper_force;
    int spring_damper_force;
    int preloaded_force;

    if (spec->max_comp < comp) {
        int pre;
        wheel->comp = spec->max_comp;
        wheel->force_total = 0;
        pre = spec->preload;
        wheel->damper_f = 0;
        wheel->spring_f = -pre;
        return -spec->preload;
    }
    if (comp < spec->min_comp) {
        clamped_comp = spec->min_comp;
    } else {
        clamped_comp = comp;
    }
    spring_force = -fixed_mul_q12_low32_trunc(clamped_comp, spec->k_spring);
    if (clamped_comp < spec->bump_start) {
        short bump_deflection = spec->bump_start - clamped_comp;
        spring_force += fixed_mul_q12_floor64((bump_deflection * bump_deflection) >> 12, spec->k_bump);
    }
    compression_velocity = fixed_mul_q12_trunc(car->inv_dt, comp - wheel->comp);
    avg_compression_velocity = (compression_velocity + wheel->comp_vel) / 2;
    wheel->comp_vel = compression_velocity;
    if (avg_compression_velocity < 0) {
        if (avg_compression_velocity < -4096) {
            avg_compression_velocity = -4096;
        }
        damper_force = spec->neg_base + fixed_mul_q12_trunc(spec->neg_scale, ComputeSquareRoot(-avg_compression_velocity - spec->neg_offset, 6));
    } else {
        if (avg_compression_velocity > 4096) {
            avg_compression_velocity = 4096;
        }
        damper_force = -spec->pos_base - fixed_mul_q12_trunc(spec->pos_scale, ComputeSquareRoot(avg_compression_velocity - spec->pos_offset, 6));
    }
    wheel->spring_f = spring_force;
    wheel->comp = clamped_comp;
    wheel->damper_f = damper_force;
    spring_damper_force = wheel->spring_f + damper_force;
    preloaded_force = spring_damper_force + spec->preload;
    wheel->force_total = preloaded_force;
    if (preloaded_force < 0) {
        wheel->force_total = 0;
    }
    return spring_damper_force;
}

/* Accepts a target height at or above the current height and clears vertical velocity, pitch, roll and their angular velocities. */
static unsigned int try_raise_limit_and_reset_state(unsigned int state_base, unsigned int limit_offset)
{
    unsigned int limit_addr;
    int candidate_limit;
    unsigned char below_limit;

    limit_addr = state_base + 1636;
    candidate_limit = *(int *)(void *)(1672 + state_base) + (int)limit_offset;
    below_limit = candidate_limit < *(int *)(void *)limit_addr;
    if (below_limit) {
        return 0;
    }
    *(int *)(void *)limit_addr = candidate_limit;
    *(unsigned short *)(void *)(state_base + 1618) = 0;
    *(unsigned short *)(void *)(state_base + 1616) = 0;
    *(unsigned short *)(void *)(state_base + 1606) = 0;
    *(unsigned short *)(void *)(state_base + 1604) = 0;
    *(unsigned int *)(void *)(state_base + 1584) = 0;
    return 1;
}

struct GearWheel {
    char pad_00[8];
    int force_total;
    char pad_0c[30];
    short field_2a;
    char pad_2c[24];
    short slip;
    char pad_46[34];
};

struct GearTireAxle {
    char pad_00[212];
    short peak_slip_up;
    short peak_slip_down;
};

struct CarGearConfig {
    unsigned char drivetrain;
    char pad_01;
    unsigned char num_gears;
    char pad_03[33];
    unsigned short min_rpm;
    unsigned short shift_rpm;
    unsigned short shift_down[8];
    char pad_38[28];
    int speed_factor[8];
};

struct RaceCarMotion {
    char pad_00[264];
    unsigned short rev_limit;
    char pad_10a[30];
    struct GearTireAxle tire[2];
    char pad_2d8[152];
    struct CarGearConfig trans;
    char pad_3e4[124];
    struct GearWheel wheel[4];
    char pad_600[16];
    short throttle_pedal;
    char pad_612[6];
    unsigned char gear;
    unsigned char clutch_state;
    char pad_61a[2];
    unsigned char shift_lock;
    char pad_61d[37];
    unsigned char transmission;
    char pad_643[97];
    int fwd_speed;
    char pad_6a8[4];
    short rpm;
    char pad_6ae[90];
    short throttle;
    char pad_70a[124];
    unsigned char drive_mode;
    char pad_787[7];
    unsigned short timer;
};

extern int fixed_mul_q16_low32_trunc(int a, int b);
extern int fixed_mul_q16_trunc_shift(int a, int b, int shift);
extern int rotation_atan2_i32(int x, int y);
extern int *g_race_course_lines __attribute__((section(".sbss")));

struct SuspCourseSeg {
    int angle;
    char pad_04[36];
};

struct SuspCourseLine {
    char pad_00[40];
    struct SuspCourseSeg segs[1];
};

struct SuspCarWheel {
    int ground_height;
    int pad_04;
    int force_total;
    int pad_0c;
    short comp;
    short comp_vel;
    char pad_14[20];
    short offset_z;
    char pad_2a[24];
    short ripple_height;
    int pad_44;
    int spring_f;
    int damper_f;
    char pad_50[24];
};

struct SuspCarCfg {
    char pad_00[16];
    short wheelbase;
    short mean_track;
    short rear_weight_ratio;
    char pad_16[8];
    short cg_track_ratio;
    short cg_wheelbase_ratio;
    char pad_22[10];
    short inv_sprung_mass;
    char pad_2e[62];
    int pitch_lever_inv_inertia_f;
    int pitch_lever_inv_inertia_r;
    int roll_lever_inv_inertia_f;
    int roll_lever_inv_inertia_r;
    char pad_7c[176];
    struct SuspSpec susp[2];
    char pad_194[592];
    short tire_radius[2];
    char pad_3e8[120];
};

struct SuspCarPhys {
    struct SuspCarCfg cfg;
    struct SuspCarWheel w[4];
    char pad_600[40];
    int vel[3];
    char pad_634[16];
    short pitch;
    short roll;
    short yaw;
    char pad_64a[6];
    short pitch_vel;
    short roll_vel;
    char pad_654[16];
    int pos_z;
    short axis_x[4];
    short axis_y[4];
    short axis_z[4];
    char pad_680[12];
    short body_axis_x[4];
    short body_axis_y[4];
    short body_axis_z[4];
    char pad_6a4[13];
    signed char airborne;
    signed char pit_entry_index;
    char pad_6b3[75];
    short dt;
    char pad_700[25];
    unsigned char ground_mask;
    char pad_71a[2];
    int downforce_f;
    int downforce_r;
    int pad_724;
    int lat_accel;
    int collision_lon_force;
    int pad_730;
    int lon_force_total;
    char pad_738[78];
    unsigned char state;
    char pad_787[7];
    unsigned short timer;
    char pad_790[900];
};

struct SuspCarSlot {
    char pad_00[44];
    struct SuspCarPhys phys;
};

struct SpadSuspCar {
    int inv_scale;
    int susp_len[4];
    int spring_f[4];
    int damper_f[4];
};

struct SpadSusp {
    int dt;
    struct SpadSuspCar car[6];
};

#define SPAD (PSX_SCRATCH(struct SpadSusp))

/* Integrates wheel and body suspension forces across the car slots, then corrects excessive compression and downward velocity. */
void update_car_suspensions(struct SuspCarSlot *cars, int count)
{
    int i;
    union {
        int lim[4];
        short d[4];
    } work;
    int mode;

    /* Loop 1 */
    for (i = 0;; i++) {
        struct SuspCarPhys *car;
        struct SuspCarCfg *cfg;
        if (i >= count) {
            break;
        }
        car = &cars[i].phys;
        cfg = &car->cfg;
        if (car->state != 7) {
            int inv_s;
            int k, j;
            int mask;
            int bit;
            int pz;

            SPAD->car[i].inv_scale = (car->body_axis_z[2] << 12) / car->axis_z[2];
            inv_s = SPAD->car[i].inv_scale;
            {
                int rh0 = cfg->tire_radius[0];
                work.lim[0] = work.lim[1] = cfg->susp[0].ride_offset - rh0;
            }
            {
                int rh1 = cfg->tire_radius[1];
                work.lim[2] = work.lim[3] = cfg->susp[1].ride_offset - rh1;
            }
            pz = car->pos_z;
            for (k = 0;; k++) {
                struct SuspCarWheel *w;
                int d;
                if (k >= 4) {
                    break;
                }
                w = &car->w[k];
                d = pz + w->offset_z - w->ground_height - w->ripple_height;
                SPAD->car[i].susp_len[k] = fixed_mul_q12_low32_trunc(d, inv_s) + work.lim[k];
            }
            mask = 0;
            bit = 1;
            for (j = 0;; j++) {
                int len;
                if (j >= 4) {
                    break;
                }
                len = SPAD->car[i].susp_len[j];
                if (len < cfg->susp[j >> 1].min_comp) {
                    mask |= bit;
                }
                bit <<= 1;
            }
            car->ground_mask = mask;
        }
    }

    /* Loop 2 */
    for (i = 0;; i++) {
        struct SuspCarPhys *car;
        struct SuspCarCfg *cfg;
        if (i >= count) {
            break;
        }
        car = &cars[i].phys;
        cfg = &car->cfg;
        if (car->state != 7) {
            int k;
            for (k = 0;; k++) {
                struct SuspCarWheel *w;
                int len;
                if (k >= 4) {
                    break;
                }
                w = &car->w[k];
                len = SPAD->car[i].susp_len[k];
                update_wheel_suspension_force((struct SuspCar *)car, (struct SuspWheel *)w, len, &cfg->susp[k >> 1], k);
            }
        }
    }

    /* Loop 3 */
    for (i = 0;; i++) {
        struct SuspCarPhys *car;
        struct SuspCarCfg *cfg;
        if (i >= count) {
            break;
        }
        car = &cars[i].phys;
        cfg = &car->cfg;
        if (car->state != 7) {
            struct SuspSpec *sf = &cars[i].phys.cfg.susp[0];
            int diff_f = cars[i].phys.w[0].comp - cars[i].phys.w[1].comp;
            int diff_r;
            int arb_f, arb_r;
            int lat_f, lon_f;
            struct SuspSpec *sr;
            int k;

            if (diff_f >= 0) {
                arb_f = fixed_mul_q12_floor64(sf->arb_k, (diff_f * diff_f) >> 12);
            } else {
                arb_f = -fixed_mul_q12_floor64(sf->arb_k, (diff_f * diff_f) >> 12);
            }
            sr = &cfg->susp[1];
            diff_r = car->w[2].comp - car->w[3].comp;
            if (diff_r >= 0) {
                arb_r = fixed_mul_q12_floor64(sr->arb_k, (diff_r * diff_r) >> 12);
            } else {
                arb_r = -fixed_mul_q12_floor64(sr->arb_k, (diff_r * diff_r) >> 12);
            }
            lat_f = fixed_mul_q12_low32_trunc(cfg->cg_track_ratio, -car->lat_accel);
            {
                int col_lon = car->collision_lon_force;
                lon_f = fixed_mul_q12_low32_trunc(cfg->cg_wheelbase_ratio, car->lon_force_total - col_lon);
            }

            SPAD->car[i].spring_f[0] = car->w[0].spring_f - arb_f - (car->downforce_f / 2) + lon_f + lat_f;
            SPAD->car[i].spring_f[1] = car->w[1].spring_f + arb_f - (car->downforce_f / 2) + lon_f - lat_f;
            SPAD->car[i].spring_f[2] = car->w[2].spring_f - arb_r - (car->downforce_r / 2) - lon_f + lat_f;
            SPAD->car[i].spring_f[3] = car->w[3].spring_f + arb_r - (car->downforce_r / 2) - lon_f - lat_f;
            for (k = 0;; k++) {
                int idx;
                if (k >= 4) {
                    break;
                }
                idx = k;
                SPAD->car[i].damper_f[idx] = car->w[idx].damper_f;
            }
        }
    }

    /* Loop 4 */
    for (i = 0;; i++) {
        struct SuspCarPhys *car;
        struct SuspCarCfg *cfg;
        if (i >= count) {
            break;
        }
        car = &cars[i].phys;
        cfg = &car->cfg;
        if (car->state != 7) {
            if (car->timer >= 2) {
                int h = race_evaluate_car_timer_envelope(car->timer, &mode);
                if (try_raise_limit_and_reset_state((unsigned int)car, (unsigned int)h) != 0) {
                    if (mode == 2) {
                        int target = ((struct SuspCourseLine *)g_race_course_lines[6])->segs[car->pit_entry_index].angle;
                        int dy = angle_delta(target, car->yaw);
                        if (dy != 0) {
                            int step = (SPAD->dt * 341) >> 16;
                            if (step < dy) {
                                car->yaw += step;
                            } else if (dy < -step) {
                                car->yaw -= step;
                            } else {
                                car->yaw = target;
                            }
                        }
                    }
                    build_orientation_axes_q12(car->axis_x, car->axis_y, car->axis_z, car->pitch, car->roll, car->yaw);
                    continue;
                }
            }
            {
                int nv;
                int dv_s, dv_d, old_vz;
                int sum_f;

                SPAD->dt = car->dt;

                car->pitch_vel += fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_low32_trunc(SPAD->car[i].spring_f[0] + SPAD->car[i].spring_f[1], cfg->pitch_lever_inv_inertia_f) -
                    fixed_mul_q12_low32_trunc(SPAD->car[i].spring_f[2] + SPAD->car[i].spring_f[3], cfg->pitch_lever_inv_inertia_r),
                    SPAD->dt);

                nv = car->pitch_vel + fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_low32_trunc(SPAD->car[i].damper_f[0] + SPAD->car[i].damper_f[1], cfg->pitch_lever_inv_inertia_f) -
                    fixed_mul_q12_low32_trunc(SPAD->car[i].damper_f[2] + SPAD->car[i].damper_f[3], cfg->pitch_lever_inv_inertia_r),
                    SPAD->dt);
                if ((car->pitch_vel > 0 && nv < 0) || (car->pitch_vel < 0 && nv > 0)) {
                    car->pitch_vel = 0;
                } else {
                    if (nv > 16383) {
                        nv = 16383;
                    } else if (nv < -16384) {
                        nv = -16384;
                    }
                    car->pitch_vel = nv;
                }
                car->pitch += fixed_mul_q16_trunc_shift(SPAD->dt, car->pitch_vel, 4);
                if (car->pitch < -512) {
                    car->pitch = -512;
                    car->pitch_vel = 0;
                } else if (car->pitch > 512) {
                    car->pitch = 512;
                    car->pitch_vel = 0;
                }

                car->roll_vel += fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_low32_trunc(SPAD->car[i].spring_f[0] - SPAD->car[i].spring_f[1], cfg->roll_lever_inv_inertia_f) +
                    fixed_mul_q12_low32_trunc(SPAD->car[i].spring_f[2] - SPAD->car[i].spring_f[3], cfg->roll_lever_inv_inertia_r),
                    SPAD->dt);

                /* Retail GT1/GT2 quirk: roll damper uses pitch_lever_inv_inertia_{f,r} instead of roll. */
                nv = car->roll_vel + fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_low32_trunc(SPAD->car[i].damper_f[0] - SPAD->car[i].damper_f[1], cfg->pitch_lever_inv_inertia_f) +
                    fixed_mul_q12_low32_trunc(SPAD->car[i].damper_f[2] - SPAD->car[i].damper_f[3], cfg->pitch_lever_inv_inertia_r),
                    SPAD->dt);
                if ((car->roll_vel > 0 && nv < 0) || (car->roll_vel < 0 && nv > 0)) {
                    car->roll_vel = 0;
                } else {
                    if (nv > 16383) {
                        nv = 16383;
                    } else if (nv < -16384) {
                        nv = -16384;
                    }
                    car->roll_vel = nv;
                }
                car->roll += fixed_mul_q16_trunc_shift(SPAD->dt, car->roll_vel, 4);
                if (car->roll < -512) {
                    car->roll = -512;
                    car->roll_vel = 0;
                } else if (car->roll > 512) {
                    car->roll = 512;
                    car->roll_vel = 0;
                }

                sum_f = car->w[0].force_total + car->w[1].force_total + car->w[2].force_total + car->w[3].force_total;
                if (car->airborne == 0) {
                    if (sum_f == 0) {
                        car->airborne = 1;
                    }
                } else {
                    if (sum_f != 0) {
                        car->airborne = 0;
                    }
                }

                build_orientation_axes_q12(car->axis_x, car->axis_y, car->axis_z, car->pitch, car->roll, car->yaw);

                dv_s = fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_trunc(SPAD->car[i].spring_f[0] + SPAD->car[i].spring_f[1] + SPAD->car[i].spring_f[2] + SPAD->car[i].spring_f[3], cfg->inv_sprung_mass),
                    SPAD->dt);
                {
                    int k1;
                    for (k1 = 0; k1 < 3; k1++) {
                        car->vel[k1] += fixed_mul_q12_low32_trunc(car->axis_z[k1], dv_s);
                    }
                }
                old_vz = (car->vel[2] -= (SPAD->dt * 40141) >> 16);

                dv_d = fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_trunc(SPAD->car[i].damper_f[0] + SPAD->car[i].damper_f[1] + SPAD->car[i].damper_f[2] + SPAD->car[i].damper_f[3], cfg->inv_sprung_mass),
                    SPAD->dt);
                {
                    int k2;
                    for (k2 = 0; k2 < 3; k2++) {
                        car->vel[k2] += fixed_mul_q12_low32_trunc(car->axis_z[k2], dv_d);
                    }
                }
                if ((car->vel[2] ^ old_vz) < 0) {
                    car->vel[2] = 0;
                }
            }
        }
    }

    /* Loop 5 */
    for (i = 0;; i++) {
        struct SuspCarPhys *car;
        struct SuspCarCfg *cfg;
        if (i >= count) {
            break;
        }
        car = &cars[i].phys;
        cfg = &car->cfg;
        if (car->state != 7 && car->ground_mask != 0) {
            int inv_s;
            unsigned char mask;
            int bit;
            int pz;
            int dot1, dot2, vz_lim;

            race_compute_wheel_vertical_offsets(car);
            inv_s = SPAD->car[i].inv_scale;
            {
                int rh0 = cfg->tire_radius[0];
                work.lim[0] = work.lim[1] = cfg->susp[0].ride_offset - rh0;
            }
            {
                int rh1 = cfg->tire_radius[1];
                work.lim[2] = work.lim[3] = cfg->susp[1].ride_offset - rh1;
            }
            pz = car->pos_z;
            {
                int k1;
                for (k1 = 0;; k1++) {
                    struct SuspCarWheel *w;
                    int d;
                    if (k1 >= 4) {
                        break;
                    }
                    w = &car->w[k1];
                    d = pz + w->offset_z - w->ground_height - w->ripple_height;
                    SPAD->car[i].susp_len[k1] = fixed_mul_q12_low32_trunc(d, inv_s) + work.lim[k1];
                }
            }
            mask = car->ground_mask << 4;
            bit = 1;
            {
                int k2;
                for (k2 = 0;; k2++) {
                    int len;
                    if (k2 >= 4) {
                        break;
                    }
                    len = SPAD->car[i].susp_len[k2];
                    if (len < cfg->susp[k2 >> 1].min_comp) {
                        mask |= bit;
                    }
                    bit <<= 1;
                }
            }
            car->ground_mask = mask;
            if ((mask & 0xf) != 0) {
                short avg_f, avg_r;
                short side_l, side_r;
                short dz = 0;
                int k3;

                for (k3 = 0;; k3++) {
                    short diff;
                    if (k3 >= 4) {
                        break;
                    }
                    diff = cfg->susp[k3 >> 1].min_comp - SPAD->car[i].susp_len[k3];
                    work.d[k3] = diff;
                    if (diff < 0) {
                        work.d[k3] = 0;
                    }
                }
                avg_f = (work.d[0] + work.d[1]) / 2;
                avg_r = (work.d[2] + work.d[3]) / 2;
                side_l = work.d[0] + fixed_mul_q12_low32_trunc(work.d[2] - work.d[0], cfg->rear_weight_ratio);
                side_r = work.d[1] + fixed_mul_q12_low32_trunc(work.d[3] - work.d[1], cfg->rear_weight_ratio);

                if (side_l != 0 || side_r != 0) {
                    if (side_l > side_r) {
                        car->roll += rotation_atan2_i32(side_l - side_r, cfg->mean_track);
                        dz = side_r / 2;
                    } else if (side_l < side_r) {
                        car->roll += rotation_atan2_i32(side_l - side_r, cfg->mean_track);
                        dz = side_l / 2;
                    } else {
                        dz = side_l / 2;
                    }
                }
                if (avg_f != 0 || avg_r != 0) {
                    short dz2;
                    if (avg_f > avg_r) {
                        car->pitch += rotation_atan2_i32(avg_f - avg_r, cfg->wheelbase);
                        dz2 = avg_r / 2;
                    } else if (avg_f < avg_r) {
                        car->pitch += rotation_atan2_i32(avg_f - avg_r, cfg->wheelbase);
                        dz2 = avg_f / 2;
                    } else {
                        dz2 = avg_f / 2;
                    }
                    dz += dz2;
                }
                car->pos_z += dz;
            }
            {
                int k4;
                dot2 = 0;
                dot1 = 0;
                for (k4 = 0;; k4++) {
                    int v;
                    if (k4 >= 3) {
                        break;
                    }
                    v = car->vel[k4];
                    dot1 += fixed_mul_q12_floor64(car->body_axis_x[k4], v);
                    dot2 += (car->body_axis_y[k4] * v) >> 12;
                }
            }
            vz_lim = fixed_mul_q12_low32_trunc(dot1, car->body_axis_x[2]) + fixed_mul_q12_low32_trunc(dot2, car->body_axis_y[2]);
            if (vz_lim > 0) {
                vz_lim = 0;
            }
            if (car->vel[2] < vz_lim) {
                car->vel[2] = vz_lim;
            }
        }
    }
}
#undef SPAD

/* Returns reverse for negative speed or selects a forward gear using the shift RPM plus a 500 RPM margin. */
int select_gear_for_speed(struct RaceCarMotion *car, int speed)
{
    struct CarGearConfig *trans = &car->trans;
    int gear;

    if (speed < 0) {
        return 0;
    }
    if (trans->num_gears < 3) {
        return 1;
    }
    for (gear = 1;; gear++) {
        long long shift_revs_per_second_q24;
        int gear_speed_threshold;
        if (gear >= trans->num_gears) {
            break;
        }
        shift_revs_per_second_q24 = (long long)(((trans->shift_rpm + 500) << 12) / 60) << 12;
        gear_speed_threshold = shift_revs_per_second_q24 / (long long)trans->speed_factor[gear];
        if (speed < gear_speed_threshold) {
            return gear;
        }
    }
    return trans->num_gears;
}

/* Applies reverse and signed manual shift requests, returning -1 when no gear change is requested or permitted. */
static __inline__ int manual_shift(struct RaceCarMotion *car, signed char *ctrl)
{
    int gear = car->gear;
    struct RaceCarMotion *cfg = car;

    if (ctrl[0] != 0) {
        return -(gear == 0);
    }
    if (gear == 0 && car->throttle_pedal != 0) {
        int g = select_gear_for_speed(car, car->fwd_speed);
        if (g == 0) {
            return 1;
        }
        return g;
    }
    if (car->shift_lock != 0) {
        car->shift_lock--;
        if (car->shift_lock != 0) {
            return -1;
        }
        if (ctrl[1] != 0) {
            car->shift_lock = 1;
        }
        return -1;
    }
    if (ctrl[1] > 0 && gear < cfg->trans.num_gears) {
        car->shift_lock = 1;
        return car->gear + 1;
    }
    if (ctrl[1] < 0 && gear >= 2) {
        car->shift_lock = 1;
        return car->gear - 1;
    }
    return -1;
}

/* Selects the next transmission gear for automatic and manual shift modes,
 * enforcing shift-lock timers, reverse transitions, and redline thresholds. */
int determine_next_gear(struct RaceCarMotion *car, signed char *control_flags_arg)
{
    signed char *control_flags = (signed char *)control_flags_arg;
    int transmission_mode;

    if (car->timer != 0) {
        if (car->gear == 1) {
            return -1;
        }
        return 1;
    }
    if (car->drive_mode != 0) {
        transmission_mode = 0;
    } else {
        transmission_mode = car->transmission;
    }
    switch (transmission_mode) {
    case 0: {
        int gear = car->gear;
        struct RaceCarMotion *cfg = car;
        struct CarGearConfig *trans = &car->trans;
        int front_axle_driven;
        int rear_axle_driven;
        int downshift_rpm;
        int upshift_rpm;

        if (car->shift_lock != 0) {
            car->shift_lock--;
            return -1;
        }
        if (control_flags[0] != 0) {
            return -(gear == 0);
        }
        if (car->fwd_speed >= 1139 && gear == 0) {
            return 1;
        }
        if (car->throttle != 0) {
            if (car->fwd_speed < 1138) {
                return (gear == 1) ? -1 : 1;
            }
        } else if (car->fwd_speed < -1138) {
            if (gear != 0) {
                return 0;
            }
            goto check_clutch;
        }
        if (gear > 0 && gear < trans->num_gears) {
            long long limit_revs_per_second_q24 = (long long)(((cfg->rev_limit + 500) << 12) / 60) << 12;
            int gear_speed_limit = limit_revs_per_second_q24 / (long long)trans->speed_factor[gear];
            if (gear_speed_limit < car->fwd_speed) {
                return gear + 1;
            }
        }
    check_clutch:
        if (car->clutch_state != 1) {
            return -1;
        }
        if (gear == 0) {
            return -1;
        }
        if (gear == 1) {
            downshift_rpm = -20000;
            upshift_rpm = trans->shift_rpm;
        } else {
            upshift_rpm = (gear < trans->num_gears) ? trans->shift_rpm : 20000;
            downshift_rpm = trans->shift_down[gear - 2];
            if (car->throttle > 3072) {
                int min_downshift_rpm = (unsigned short)(trans->min_rpm + 500);
                downshift_rpm -= 500;
                if (downshift_rpm < min_downshift_rpm) {
                    downshift_rpm = min_downshift_rpm;
                }
            }
        }
        front_axle_driven = 0;
        rear_axle_driven = 0;
        switch (trans->drivetrain) {
        case 1:
        case 2:
            front_axle_driven = 1;
            rear_axle_driven = 0;
            break;
        case 0:
        case 4:
        case 5:
            front_axle_driven = 0;
            rear_axle_driven = 1;
            break;
        case 3:
        case 6:
            front_axle_driven = 1;
            rear_axle_driven = 1;
            break;
        }
        if (car->rpm < downshift_rpm) {
            int next_gear = car->gear - 1;
            int w;
            for (w = 0;; w++) {
                int peak;
                if (w >= 4) {
                    break;
                }
                if (!front_axle_driven && w < 2) {
                    continue;
                }
                if (!rear_axle_driven && w >= 2) {
                    break;
                }
                if (car->wheel[w].force_total == 0) {
                    return -1;
                }
                peak = cfg->tire[w >> 1].peak_slip_down;
                if (peak < car->wheel[w].slip) {
                    return -1;
                }
            }
            return next_gear;
        }
        if (upshift_rpm < car->rpm) {
            int next_gear = car->gear + 1;
            int w;
            for (w = 0;; w++) {
                short limit;
                if (w >= 4) {
                    break;
                }
                if (!front_axle_driven && w < 2) {
                    continue;
                }
                if (!rear_axle_driven && w >= 2) {
                    break;
                }
                if (car->wheel[w].force_total == 0) {
                    return -1;
                }
                limit = -((car->wheel[w].field_2a * (-cfg->tire[w >> 1].peak_slip_up)) >> 12);
                if (car->wheel[w].slip < limit) {
                    return -1;
                }
            }
            return next_gear;
        }
        return -1;
    }
    case 1:
        return manual_shift(car, control_flags);
    }
    return -1;
}
