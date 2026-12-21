#ifndef PSX_SCRATCHPAD_H
#define PSX_SCRATCHPAD_H

/* The R3000's 1 KiB of on-chip RAM is reused between passes. These are
 * alternative views at the same address, not consecutive allocations. */
#define PSX_SCRATCHPAD_BASE 0x1f800000UL
#define PSX_SCRATCH(type) ((type *)PSX_SCRATCHPAD_BASE)
#define PSX_SCRATCH_AT(type, offset) ((type *)(PSX_SCRATCHPAD_BASE + (offset)))

struct DriveSlip {
    int input, drive, brake, result;
    signed char reference;
    unsigned char reserved_reference;
    signed char direction;
    unsigned char reserved_direction;
    short ratio, force, x, z;
};

/* A cursor advanced by the wheel stride from the base still has the
 * leading word between the cursor and the start of the wheel data. */
struct ScratchWheelView {
    int preceding_word;
    struct DriveSlip wheel;
};

struct DriveScratchCar {
    struct DriveSlip wheels[4];
    int torque[2];
    int previous_speed, target_speed, inverse_mass, resistance, scale;
    short yaw_deficit, lateral_slip;
};

/* The simulation writes a single Q16 time step ahead of six 144-byte
 * records. The four control bytes per driver begin just after car six. */
struct DriveScratch {
    int dt;
    struct DriveScratchCar cars[6];
    signed char flags[6][4];
};
#define DRIVE_SCRATCH PSX_SCRATCH(struct DriveScratch)

struct WallProbe {
    int x0, z0, y0;
    int x1, z1, y1;
    union {
        int fraction_q12;
        short time;
    } hit;
    short hit_normal_x, hit_normal_z;
    short lx0, lz0, lz1, lx1;
    short neg_dz, dx;
};

struct ContactScratch {
    int dt;
    struct WallProbe probes[4];
    int delta[6][4];
};
#define CONTACT_SCRATCH PSX_SCRATCH(struct ContactScratch)
#define WALL_PROBES ((struct WallProbe *)(PSX_SCRATCHPAD_BASE + sizeof(CONTACT_SCRATCH->dt)))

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
#define SUSP_SCRATCH PSX_SCRATCH(struct SpadSusp)

struct WheelSurfaceQuery {
    unsigned char surface;
    unsigned char detail;
    unsigned char flags;
    unsigned char _unk_0x03[1];
    unsigned short track_node;
    unsigned char _unk_0x06[2];
    int pos[3];
    int height;
};

struct WheelSurfaceScratch {
    int preceding_word;
    struct WheelSurfaceQuery queries[6][4];
};
#define SURFACE_SCRATCH PSX_SCRATCH(struct WheelSurfaceScratch)

struct CourseObjectTranslation {
    int translation_xyz[3];
};

struct CourseViewScratch {
    short rotation[10];
    struct CourseObjectTranslation translation;
    int origin[3];
    unsigned int light_matrix[5];
    int projection[9];
    unsigned char *ordering_table;
};

struct CourseRenderScratch {
    struct CourseViewScratch view;
    void *primitive;
    unsigned int *primitive_limit;
    unsigned int clip_state[10];
    unsigned short object_depth_shift, sector_depth_shift;
    union {
        struct {
            short rotation[10];
            struct CourseObjectTranslation translation;
        } matrix;
        short corners[8][4];
    } object;
    unsigned char geometry_workspace[0x398 - 0xdc];
    unsigned int near_limit, far_limit;
    unsigned int tree_textures;
    unsigned char texture_workspace[0x3f0 - 0x3a4];
    struct TreeBillboardYawComponent { short value; } yaw_sine, yaw_cosine;
};
#define COURSE_SCRATCH PSX_SCRATCH(struct CourseRenderScratch)
/* Compute the absolute address before dereferencing: these accesses use
 * independent base loads, unlike those through the live GTE work pointer. */
#define COURSE_OFFSET(member) ((unsigned long)&((struct CourseRenderScratch *)0)->member)
#define COURSE_MEMBER(member) \
    (*(__typeof__(COURSE_SCRATCH->member) *)(PSX_SCRATCHPAD_BASE + COURSE_OFFSET(member)))

#endif
