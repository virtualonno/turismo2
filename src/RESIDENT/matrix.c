#include "matrix.h"
#include "runtime_hooks.h"
#include <sys/types.h>
#include <libgte.h>

struct ModelLodThreshold { unsigned long distance_squared; long reserved; };
struct ModelLodThresholdTable { long count; struct ModelLodThreshold entries[1]; };

void model_lod_square_distance_thresholds(void *threshold_data)
{
    struct ModelLodThresholdTable *table = threshold_data;
    struct ModelLodThreshold *entry = table->entries;
    unsigned long threshold_distance;

    threshold_data = entry + table->count;
    for (;;) {
        if (entry == threshold_data)
            return;
        threshold_distance = entry->distance_squared >> 14;
        threshold_distance *= threshold_distance;
        entry->distance_squared = threshold_distance;
        entry++;
    }
}

void model_lod_set_distance_threshold(struct ModelLodThresholdTable *table, long index, long threshold_distance_q14)
{
    if (index < table->count) {
        long integer_distance = threshold_distance_q14 >> 14;
        table->entries[index].distance_squared = integer_distance * integer_distance;
    }
}

unsigned long model_lod_compute_scaled_distance_squared(struct ModelLodThresholdTable *table, long *position_q14, long distance_scale_q12)
{
    long x, y, z;
    unsigned long scaled_sum_of_squares;

    x = position_q14[0] >> 14;
    y = position_q14[1] >> 14;
    z = position_q14[2] >> 14;
    __asm__ volatile (".set noreorder\n\tmtc2 %0,$9\n\t.set reorder" : : "r"(x));
    __asm__ volatile (".set noreorder\n\tmtc2 %0,$10\n\t.set reorder" : : "r"(y));
    __asm__ volatile (".set noreorder\n\tmtc2 %0,$11\n\t.set reorder" : : "r"(z));
    __asm__ volatile ("cop2 0xa00428");
    __asm__ volatile ("mfc2 %0,$25" : "=r"(x));
    __asm__ volatile ("mfc2 %0,$26" : "=r"(y));
    __asm__ volatile ("mfc2 %0,$27" : "=r"(z));
    scaled_sum_of_squares = ((long long)(x + y + z) * distance_scale_q12) >> 12;
    return ((long long)scaled_sum_of_squares * distance_scale_q12) >> 12;
}

int model_lod_find_threshold_index(struct ModelLodThresholdTable *table, unsigned long distance_squared)
{
    struct ModelLodThresholdScanPair {
        long reserved;
        unsigned long threshold_distance_squared;
    } *base = (struct ModelLodThresholdScanPair *)table;
    struct ModelLodThresholdScanPair *threshold_cursor = base - 1;
    unsigned long next_threshold = table->entries[0].distance_squared;
    long remaining_thresholds = table->count;

    for (;;) {
        int below_threshold;
        unsigned long current_threshold = next_threshold;
        next_threshold = threshold_cursor[2].threshold_distance_squared;
        below_threshold = distance_squared < current_threshold;
        if (remaining_thresholds == 0)
            return -1;
        remaining_thresholds--;
        threshold_cursor++;
        if (below_threshold)
            return threshold_cursor - base;
    }
}

unsigned int dma_wait_gpu(void);

void gpu_dma_sync(void)
{
    gpu_wait_command_ready();
    dma_wait_gpu();
    gpu_wait_command_ready();
}

long *matrix_set_identity(long *m)
{
    m[0] = 4096;
    m[1] = 0;
    m[2] = 4096;
    m[3] = 0;
    m[4] = 4096;
    m[5] = 0;
    m[6] = 0;
    m[7] = 0;
    return m;
}

typedef short MatrixRow[3];
extern short gt_sin_tbl[5120];
MatrixRow *MultiplyRotationMatrices3x3(MatrixRow *dst, MatrixRow *left, MatrixRow *right);
short *BuildRotationMatrixXYZ(short *m, int y, int x, int z);

MATRIX *matrix_set_euler_rotation(MATRIX *m, int x, int y, int z)
{
    BuildRotationMatrixXYZ(m->m[0], x, y, z);
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
    return m;
}

MATRIX *matrix_copy(MATRIX *dst, const MATRIX *src)
{
    *dst = *src;
    return dst;
}

MATRIX *matrix_translate_local(MATRIX *m, long *local_translation);

MATRIX *matrix_postmultiply_transform(MATRIX *m, MATRIX *rhs)
{
    matrix_translate_local(m, rhs->t);
    MultiplyRotationMatrices3x3(m->m, m->m, rhs->m);
    return m;
}

long *TransformLongVector3x3Add(long *, MATRIX *, long *, long *);

MATRIX *matrix_translate_local(MATRIX *m, long *local_translation)
{
    TransformLongVector3x3Add(m->t, m, local_translation, m->t);
    return m;
}

MATRIX *matrix_rotate_local_euler(MATRIX *m, int x, int y, int z)
{
    short rot[3][3];

    BuildRotationMatrixXYZ(rot[0], x, y, z);
    MultiplyRotationMatrices3x3(m->m, m->m, rot);
    return m;
}

MATRIX *matrix_rotate_local_x(MATRIX *m, int angle)
{
    short rot[3][3];
    int c, s;

    c = gt_sin_tbl[(angle & 0xfff) + 1024];
    s = gt_sin_tbl[angle & 0xfff];
    rot[0][0] = 4096;
    rot[0][1] = 0;
    rot[0][2] = 0;
    rot[1][0] = 0;
    rot[1][1] = c;
    rot[1][2] = -s;
    rot[2][0] = 0;
    rot[2][1] = s;
    rot[2][2] = c;
    MultiplyRotationMatrices3x3(m->m, m->m, rot);
    return m;
}

MATRIX *matrix_rotate_local_y(MATRIX *m, int angle)
{
    short rot[3][3];
    int c, s;

    c = gt_sin_tbl[(angle & 0xfff) + 1024];
    s = gt_sin_tbl[angle & 0xfff];
    rot[0][0] = c;
    rot[0][1] = 0;
    rot[0][2] = s;
    rot[1][0] = 0;
    rot[1][1] = 4096;
    rot[1][2] = 0;
    rot[2][0] = -s;
    rot[2][1] = 0;
    rot[2][2] = c;
    MultiplyRotationMatrices3x3(m->m, m->m, rot);
    return m;
}

MATRIX *matrix_rotate_local_z(MATRIX *m, int angle)
{
    short rot[3][3];
    int c, s;

    c = gt_sin_tbl[(angle & 0xfff) + 1024];
    s = gt_sin_tbl[angle & 0xfff];
    rot[0][0] = c;
    rot[0][1] = -s;
    rot[0][2] = 0;
    rot[1][0] = s;
    rot[1][1] = c;
    rot[1][2] = 0;
    rot[2][0] = 0;
    rot[2][1] = 0;
    rot[2][2] = 4096;
    MultiplyRotationMatrices3x3(m->m, m->m, rot);
    return m;
}

MATRIX *matrix_scale_local_axes(MATRIX *m, int x, int y, int z)
{
    short scale[3][3];

    if (x == y && y == z && z == 4096)
        return m;
    scale[0][0] = x;
    scale[0][1] = 0;
    scale[0][2] = 0;
    scale[1][0] = 0;
    scale[1][1] = y;
    scale[1][2] = 0;
    scale[2][0] = 0;
    scale[2][1] = 0;
    scale[2][2] = z;
    MultiplyRotationMatrices3x3(m->m, m->m, scale);
    return m;
}

long matrix_translation_highest_bit_with_margin(const MATRIX *m, long margin)
{
    long x = m->t[0], y = m->t[1], z = m->t[2];
    long combined_magnitude_bits, leading_sign_bits, top_bit_index;
    if (x < 0) x = -x;
    combined_magnitude_bits = x + margin;
    if (y < 0) y = -y;
    combined_magnitude_bits |= y + margin;
    if (z < 0) z = -z;
    combined_magnitude_bits |= z + margin;
    /* Allow the GTE leading-sign count to settle before reading LZCR. */
    __asm__ volatile ("mtc2 %0,$30" : : "r"(combined_magnitude_bits));
    top_bit_index = 31;
    __asm__ volatile ("nop\n\tmfc2 %0,$31" : "=r"(leading_sign_bits));
    return top_bit_index - leading_sign_bits;
}

struct ProjectionBounds {
    char pad[144];
    short center_x, center_y, width, height, distance;
};

void projection_set_bounds(struct ProjectionBounds *bounds, int left, int right, int bottom, int top, int distance)
{
    int normalized_center_x = (((left + right) >> 1) << 12) / distance;
    int normalized_center_y = (((top + bottom) >> 1) << 12) / distance;
    bounds->width = right - left;
    bounds->height = bottom - top;
    bounds->distance = distance;
    bounds->center_x = normalized_center_x;
    bounds->center_y = normalized_center_y;
}
