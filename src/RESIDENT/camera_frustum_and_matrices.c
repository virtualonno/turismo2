#include "menu_draw.h"
#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include "clip_gouraud_polygon.h"
#include "key_box.h"
#include "matrix.h"
#include "runtime_hooks.h"
#include "gpu_ports.h"
#include "display_state.h"
#include "clip_input.h"
#include "clip_point.h"
#include "clip_buffer.h"

struct TimBlock {
    int size;
    RECT rect;
    u_short data[1];
};

struct TimHeader {
    u_long id;
    u_long pmode : 3;
    u_long cf : 1;
    u_long : 28;
};

int processTextureRect(RECT *, u_short *, int);
void gpu_dma_sync(void);

typedef short MatrixRow[3];

struct ViewSettings {
    short rotation[3][3];
    short pad;
    RECT view;
    short distance;
};
struct DrawArea {
    RECT rect;
    MATRIX transform;
    long eye[3];
    short horizontal[3][3], pad_horizontal, vertical[3][3];
    int center_x, center_y;
    short focal, width, height, half_focal;
    u_long *base, *cursor, *ot;
    int scale;
    struct ViewSettings view;
};


extern void TransposeMatrix3x3(short [3][3], MATRIX *);
MatrixRow *MultiplyRotationMatrices3x3(MatrixRow *dst, MatrixRow *left, MatrixRow *right);
extern void TransformLongVector3x3(long *, short [3][3], long *);
/* Initialize the packet cursor and ordering table, then build the camera transform and side planes with the requested clipping margin. */
void camera_setup_render_target(struct DrawArea *a, MATRIX *camera, u_long *base, int margin)
{
    short projection[3][3];
    struct ViewSettings *view = &a->view;
    int w = a->rect.w, h = a->rect.h;
    int sx = (w << 12) / a->view.view.w;
    int sy = (h << 12) / a->view.view.h;
    int x = a->view.view.x * sx >> 12;
    int y = a->view.view.y * sy >> 12;
    int d = a->view.distance;
    int tx, ty, tz, cy, hd;
    int s, c, scale, extent, vextent;
    a->cursor = base;
    a->ot = base + 4191;
    projection[0][1] = 0;
    projection[1][0] = 0;
    projection[2][0] = 0;
    projection[2][1] = 0;
    projection[2][2] = -4096;
    projection[0][0] = sx;
    projection[0][2] = x;
    projection[1][1] = -sy;
    projection[1][2] = -y;
    scale = (((w > h ? w : h) >> 1) << 12) / d;
    a->center_x = w << 15;
    cy = h << 15;
    a->focal = d;
    hd = a->focal >> 1;
    extent = (w >> 1) + margin;
    vextent = (h >> 1) + margin;
    a->width = w;
    a->height = h;
    a->center_y = cy;
    a->half_focal = hd;
    a->base = base;
    a->scale = scale;
    {
    int distance = d;
    if (extent < distance) { s = (extent << 12) / distance; c = 4096; }
    else { s = 4096; c = (distance << 12) / extent; }
    a->horizontal[0][0] = c; a->horizontal[0][1] = 0; a->horizontal[0][2] = s;
    a->horizontal[1][0] = -c; a->horizontal[1][1] = 0; a->horizontal[1][2] = s;
    a->horizontal[2][0] = 0; a->horizontal[2][1] = 0; a->horizontal[2][2] = 0;
    { int cv;
    if (vextent < distance) { s = (vextent << 12) / distance; cv = 4096; }
    else { s = 4096; cv = (distance << 12) / vextent; }
    a->vertical[0][0] = 0; a->vertical[0][1] = cv; a->vertical[0][2] = s;
    a->vertical[1][0] = 0; a->vertical[1][1] = -cv; a->vertical[1][2] = s;
    a->vertical[2][0] = 0; a->vertical[2][1] = 0; a->vertical[2][2] = 0;
    }
    }
    tx = camera->t[0]; ty = camera->t[1]; tz = camera->t[2];
    a->eye[0] = -tx; a->eye[1] = -ty; a->eye[2] = -tz;
    TransposeMatrix3x3(view->rotation, camera);
    MultiplyRotationMatrices3x3(a->transform.m, projection, view->rotation);
    TransformLongVector3x3(a->transform.t, a->transform.m, a->eye);
}

/* Queue the draw area and drawing offset with the supplied vertical displacement and inclusive rectangle extents. */
void camera_set_draw_area_and_offset(struct DrawArea *region, int offset)
{
    RECT r;
    int x = region->rect.x;
    int y = region->rect.y;
    int w = region->rect.w;
    int h = region->rect.h;
    r.x = x;
    r.y = y + offset;
    r.w = w - 1;
    r.h = h - 1;
    ot_set_draw_area_and_offset(region->ot, &r);
}

/* Allocate a colored menu rectangle covering the draw area's full local width and height. */
void camera_fill_draw_area(struct DrawArea *area, unsigned int color)
{
    KeyRect *r = menu_alloc_clip(area->ot, color);
    int w = area->rect.w;
    int h = area->rect.h;
    r->x = 0;
    r->y = 0;
    r->w = w;
    r->h = h;
}

struct Frustum {
    MATRIX transform;
    long eye[3];
    u_long horizontal[5], vertical[5];
    int center_x, center_y;
    u_short focal, width, height, near_z;
    char reserved[20];
    long scaled_t[3];
    u_long scaled_m[5];
    short tshift, mshift;
    SVECTOR corners[8 + 1];  /* Eight box corners and the RTPS lookahead. */
};

static unsigned int ComputeFrustumPointClipMasks(struct Frustum *area, SVECTOR *points, int count)
{
    unsigned int any, all, screen_all, common;
    int near_z, width, height;

    /* RTPS runs one point ahead, including a final lookahead load. */
    __asm__ volatile ("lwc2 $0, %0\n\tlwc2 $1, %1" : : "o"(points->vx), "o"(points->vz), "m"(*points));
    any = 0;
    __asm__ volatile ("cop2 0x180001");
    all = ~0U;
    screen_all = ~0U;
    do {
        near_z = area->near_z;
        width = area->width;
        height = area->height;
    } while (0);
    for (;;) {
        int flag, x, y, z, xy, left, right, top, bottom;
        unsigned int mask, screen;
        u_long next_xy, next_z;
        int sx, sy;

        common = all | screen_all;
        if (!count) break;
        next_xy = *(u_long *)&points[1].vx;
        next_z = *(u_long *)&points[1].vz;
        __asm__ volatile ("cfc2 %0, $31" : "=r"(flag));
        __asm__ volatile ("mfc2 %0, $9" : "=r"(x));
        __asm__ volatile ("mfc2 %0, $10" : "=r"(y));
        __asm__ volatile ("mfc2 %0, $11" : "=r"(z));
        __asm__ volatile ("mfc2 %0, $14" : "=r"(xy));

        /* Test IR against the horizontal planes, then reuse it in V1
           for the vertical planes while V0 receives the next point. */
        __asm__ volatile ("cop2 0x4be012");
        --count;
        ++points;
        __asm__ volatile (".set noreorder\n\tmtc2 %0, $2\n\t.set reorder" : : "r"((x & 0xffff) | ((unsigned int)y << 16)));
        __asm__ volatile (".set noreorder\n\tmtc2 %0, $3\n\t.set reorder" : : "r"(z));
        __asm__ volatile (".set noreorder\n\tmtc2 %0, $0\n\t.set reorder" : : "r"(next_xy));
        __asm__ volatile (".set noreorder\n\tmtc2 %0, $1\n\t.set reorder" : : "r"(next_z));
        __asm__ volatile ("mfc2 %0, $9" : "=r"(left));
        __asm__ volatile ("mfc2 %0, $10" : "=r"(right));
        __asm__ volatile ("cop2 0x4ce012");

        mask = (unsigned int)(z - near_z) >> 31;
        mask |= (left >> 31) & 2;
        mask |= (right >> 31) & 4;
        if (flag < 0) mask |= 32;
        __asm__ volatile ("mfc2 %0, $9" : "=r"(top));
        __asm__ volatile ("mfc2 %0, $10" : "=r"(bottom));
        __asm__ volatile ("cop2 0x180001");

        sx = (unsigned int)xy << 16;
        sx >>= 16;
        sy = xy >> 16;
        screen = 0;
        screen |= (sx >> 31) & 2;
        if (sx >= width) screen |= 4;
        mask |= (top >> 31) & 8;
        if (sy < 0) screen |= 8;
        if (sy >= height) screen |= 16;
        mask |= (bottom >> 31) & 16;
        /* An overflowed projection cannot reject the set by screen bounds. */
        if (flag < 0) screen = 0;
        any |= mask;
        all &= mask;
        screen_all &= screen;
    }
    return common | (any << 16);
}

void matrix_set_translation_xyz(struct Frustum *ctx, unsigned int highest_bit, unsigned int precision, unsigned int shift)
{
    int tshift = (int)precision - (int)shift;
    int mshift = (int)highest_bit - (int)precision - 2;
    u_long evenGteWord, oddGteWord;
    int h, ofy, ofx;
    /* Keep the first load of each packed register group ordered with the COP2 writes. */
    const volatile struct Frustum *projection = ctx;

    if (mshift < 0)
        mshift = 0;
    {
        long tx, ty, tz;
        /* kept: stops the compiler from hoisting the Y and Z loads above the shift-field stores */
        do {
            tshift += mshift;
            ctx->tshift = tshift;
            ctx->mshift = mshift;
            tx = ctx->transform.t[0];
        } while (0);
        ty = ctx->transform.t[1];
        tz = ctx->transform.t[2];
        do {
            tx >>= tshift;
        } while (0);
        ty >>= tshift;
        tz >>= tshift;
        ctx->scaled_t[0] = tx;
        ctx->scaled_t[1] = ty;
        ctx->scaled_t[2] = tz;
    }
    matrix3x3_shift_right((short *)ctx->scaled_m, &ctx->transform.m[0][0], mshift);

    ofx = projection->center_x;
    ofy = projection->center_y;
    h = ctx->focal;
    __asm__ volatile ("ctc2 %2, $24\n\tctc2 %1, $25\n\tctc2 %0, $26" : : "r"(h), "r"(ofy), "r"(ofx));

    oddGteWord = projection->scaled_t[0]; evenGteWord = ctx->scaled_t[1];
    __asm__ volatile ("ctc2 %0, $5" : : "r"(oddGteWord));
    oddGteWord = ctx->scaled_t[2];
    __asm__ volatile ("ctc2 %0, $6" : : "r"(evenGteWord));
    __asm__ volatile ("ctc2 %0, $7" : : "r"(oddGteWord));

    evenGteWord = projection->scaled_m[0]; oddGteWord = ctx->scaled_m[1];
    __asm__ volatile ("ctc2 %0, $0" : : "r"(evenGteWord));
    evenGteWord = ctx->scaled_m[2];
    __asm__ volatile ("ctc2 %0, $1" : : "r"(oddGteWord));
    oddGteWord = ctx->scaled_m[3];
    __asm__ volatile ("ctc2 %0, $2" : : "r"(evenGteWord));
    evenGteWord = ctx->scaled_m[4];
    __asm__ volatile ("ctc2 %0, $3" : : "r"(oddGteWord));
    __asm__ volatile ("ctc2 %0, $4" : : "r"(evenGteWord));

    evenGteWord = projection->horizontal[0]; oddGteWord = ctx->horizontal[1];
    __asm__ volatile ("ctc2 %0, $8" : : "r"(evenGteWord));
    evenGteWord = ctx->horizontal[2];
    __asm__ volatile ("ctc2 %0, $9" : : "r"(oddGteWord));
    oddGteWord = ctx->horizontal[3];
    __asm__ volatile ("ctc2 %0, $10" : : "r"(evenGteWord));
    evenGteWord = ctx->horizontal[4];
    __asm__ volatile ("ctc2 %0, $11" : : "r"(oddGteWord));
    __asm__ volatile ("ctc2 %0, $12" : : "r"(evenGteWord));

    evenGteWord = projection->vertical[0]; oddGteWord = ctx->vertical[1];
    __asm__ volatile ("ctc2 %0, $16" : : "r"(evenGteWord));
    evenGteWord = ctx->vertical[2];
    __asm__ volatile ("ctc2 %0, $17" : : "r"(oddGteWord));
    oddGteWord = ctx->vertical[3];
    __asm__ volatile ("ctc2 %0, $18" : : "r"(evenGteWord));
    evenGteWord = ctx->vertical[4];
    __asm__ volatile ("ctc2 %0, $19" : : "r"(oddGteWord));
    __asm__ volatile ("ctc2 %0, $20" : : "r"(evenGteWord));

    __asm__ volatile ("ctc2 %0, $27" : : "r"(4096));
    __asm__ volatile ("ctc2 %0, $28" : : "r"(0));
}

/* Account for the scaled model extent when choosing the precision of the GTE clipping transform. */
void SetupModelClipParameters(unsigned int context, unsigned int scale, unsigned int precision, unsigned int shift)
{
    struct Frustum *frustum = (struct Frustum *)context;
    unsigned int result;

    result = matrix_translation_highest_bit_with_margin(&frustum->transform, scale << (precision - shift));
    matrix_set_translation_xyz(frustum, result, precision, shift);
}

/* Test all eight bounding-box corners and return common rejection bits in the low half and accumulated frustum flags in the high half. */
unsigned int TestModelBoundsClip(struct Frustum *frustum, SVECTOR *min, SVECTOR *max)
{
    int x0 = min->vx, y0 = min->vy, z0 = min->vz;
    int x1 = max->vx, y1 = max->vy, z1 = max->vz;

    frustum->corners[0].vx = x0; frustum->corners[0].vy = y0; frustum->corners[0].vz = z0;
    frustum->corners[1].vx = x1; frustum->corners[1].vy = y0; frustum->corners[1].vz = z0;
    frustum->corners[2].vx = x0; frustum->corners[2].vy = y1; frustum->corners[2].vz = z0;
    frustum->corners[3].vx = x1; frustum->corners[3].vy = y1; frustum->corners[3].vz = z0;
    frustum->corners[4].vx = x0; frustum->corners[4].vy = y0; frustum->corners[4].vz = z1;
    frustum->corners[5].vx = x1; frustum->corners[5].vy = y0; frustum->corners[5].vz = z1;
    frustum->corners[6].vx = x0; frustum->corners[6].vy = y1; frustum->corners[6].vz = z1;
    frustum->corners[7].vx = x1; frustum->corners[7].vy = y1; frustum->corners[7].vz = z1;
    return ComputeFrustumPointClipMasks(frustum, frustum->corners, 8);
}

MatrixRow *MultiplyRotationMatrices3x3(MatrixRow *dst, MatrixRow *left, MatrixRow *right)
{
    volatile u_long *rot = (u_long *)left;
    u_long *m = (u_long *)right;
    u_long m00_01, m02_10, m11_12, m20_21, m22;
    int x0, y0, z0, x1, y1, z1, x2, y2, z2;
    u_long rot0, rot1, xy, low, high;

    /* The GTE rotation matrix occupies five packed words. */
    rot0 = rot[0]; rot1 = rot[1];
    __asm__ volatile ("ctc2 %0, $0" : : "r"(rot0));
    rot0 = rot[2];
    __asm__ volatile ("ctc2 %0, $1" : : "r"(rot1));
    rot1 = rot[3];
    __asm__ volatile ("ctc2 %0, $2" : : "r"(rot0));
    rot0 = rot[4];
    __asm__ volatile ("ctc2 %0, $3" : : "r"(rot1));
    __asm__ volatile ("ctc2 %0, $4" : : "r"(rot0));

    /* Unpack the columns of the right matrix into V0, V1 and V2. */
    m00_01 = m[0];
    m02_10 = m[1];
    low = m00_01 & 0xffff;
    do {
        m20_21 = m[3];
    } while (0);
    high = m02_10 & 0xffff0000;
    xy = low | high;
    __asm__ volatile (".set noreorder\n\tmtc2 %0, $0\n\t.set reorder" : : "r"(xy));
    __asm__ volatile (".set noreorder\n\tmtc2 %0, $1\n\t.set reorder" : : "r"(m20_21));
    m11_12 = m[2];
    __asm__ volatile ("cop2 0x486012");

    m00_01 >>= 16;
    __asm__ volatile (".set noreorder\n\tmtc2 %0, $3\n\t.set reorder" : : "r"(m20_21 >> 16));
    high = m11_12 << 16;
    xy = m00_01 | high;
    __asm__ volatile (".set noreorder\n\tmtc2 %0, $2\n\t.set reorder" : : "r"(xy));
    __asm__ volatile ("mfc2 %0, $9" : "=r"(x0));
    __asm__ volatile ("mfc2 %0, $10" : "=r"(y0));
    __asm__ volatile ("mfc2 %0, $11" : "=r"(z0));
    do {
        __asm__ volatile ("cop2 0x48e012");
    } while (0);
    m22 = m[4];

    low = m02_10 & 0xffff;
    high = m11_12 & 0xffff0000;
    xy = low | high;
    dst[0][0] = x0; dst[1][0] = y0; dst[2][0] = z0;
    __asm__ volatile (".set noreorder\n\tmtc2 %0, $4\n\t.set reorder" : : "r"(xy));
    __asm__ volatile (".set noreorder\n\tmtc2 %0, $5\n\t.set reorder" : : "r"(m22));
    __asm__ volatile ("mfc2 %0, $9" : "=r"(x1));
    __asm__ volatile ("mfc2 %0, $10" : "=r"(y1));
    __asm__ volatile ("mfc2 %0, $11" : "=r"(z1));
    __asm__ volatile ("cop2 0x496012");
    dst[0][1] = x1; dst[1][1] = y1; dst[2][1] = z1;

    __asm__ volatile ("mfc2 %0, $9" : "=r"(x2));
    __asm__ volatile ("mfc2 %0, $10" : "=r"(y2));
    __asm__ volatile ("mfc2 %0, $11" : "=r"(z2));
    dst[0][2] = x2; dst[1][2] = y2; dst[2][2] = z2;
    return dst;
}

/* Transfer a VRAM rectangle in either direction, handling the remainder directly and returning the number of 16-word DMA blocks started. */
int processTextureRect(RECT *rect, u_short *data, int read)
{
    int words;
    int busy = 1;
    unsigned char *flags = &g_display_vsync_state.unk36;
    flags[0] = busy;
    gpu_dma_sync();
    flags[1] = busy;
    {
        struct DmaChReg *dma = PSX_DMA_CHANNELS;
        struct GpuPorts *gpu = PSX_GPU_PORTS;
        int x, y, w, h, pixels, rem;
        u_long cmd = 0xa0000000;
        u_long mode = 0x04000002;
        u_long control = 0x01000201;
        do {
            x = rect->x;
            y = rect->y;
            w = rect->w;
            h = rect->h;
        } while (0);
        pixels = w * h;
        if (read) {
            do { cmd = 0xc0000000; } while (0);
            mode = 0x04000003;
            control = 0x01000200;
        }
        gpu->status = 0x04000000;
        gpu->data = 0x01000000;
        gpu->data = cmd;
        gpu->data = x | (y << 16);
        do {
            gpu->data = w | (h << 16);
        } while (0);
        words = (pixels + 1) >> 1;
        rem = words & 15;
        words >>= 4;
        if (rem) {
            u_long *p = (u_long *)data;
            if (!read) {
                do { gpu->data = *p++; } while (--rem);
            } else {
                do { *p++ = gpu->data; } while (--rem);
            }
            data = (u_short *)p;
        }
        if (words) {
            rem = (words << 16) | 16;
            gpu->status = mode;
            do {
                dma[DMA_GPU].madr = (u_long)data;
                dma[DMA_GPU].bcr = rem;
                dma[DMA_GPU].chcr = control;
            } while (0);
        } else {
            g_display_vsync_state.busy = 0;
        }
    }
    g_display_vsync_state.unk36 = 0;
    return words;
}

/* Upload one TIM block to the override rectangle or its embedded destination, wait for completion and return the following block. */
struct TimBlock *gpu_upload_tim_block_to_rect(struct TimBlock *blk, RECT *rect)
{
    if (rect == 0)
        rect = &blk->rect;
    processTextureRect(rect, blk->data, 0);
    gpu_dma_sync();
    return (struct TimBlock *)((char *)blk + blk->size);
}

/* Upload the optional TIM palette and return the pixel block whether or not a palette was present. */
struct TimBlock *tim_upload_clut_to_rect(struct TimHeader *tim, RECT *rect)
{
    unsigned char noclut = !tim->cf;
    if (noclut)
        return (struct TimBlock *)(tim + 1);
    return gpu_upload_tim_block_to_rect((struct TimBlock *)(tim + 1), rect);
}

/* Skip the optional palette, upload the TIM pixel block and return the address immediately following it. */
struct TimBlock *tim_upload_pixels_to_rect(struct TimHeader *tim, RECT *rect)
{
    struct TimBlock *blk = (struct TimBlock *)(tim + 1);
    if (tim->cf)
        blk = (struct TimBlock *)((char *)blk + blk->size);
    return gpu_upload_tim_block_to_rect(blk, rect);
}

/* Upload the optional CLUT followed by the image, using separate destination overrides for each block. */
struct TimBlock *upload_tim_to_vram(struct TimHeader *tim, RECT *clut, RECT *image)
{
    return gpu_upload_tim_block_to_rect(tim_upload_clut_to_rect(tim, clut), image);
}


void ClipAndSubmitGouraudPolygon(struct ClipBuffer *buf, int n)
{
    struct ClipInput *src;
    struct ClipPoint *end, *p;
    struct ClipPoint *last, *cur, *next, *b, *a, *ringHead, *r;
    int any, all, plane, bit, count;
    int near_z;
    unsigned int *packet, *tail, *cur_pkt, *start, *ot, link, tri, quad;
    unsigned long start_shifted;
    /* kept: prevents GCC from scheduling pointer arithmetic ahead of saved-register stores */
    do {
        src = buf->input;
    } while (0);
    p = buf->points;
    end = p + n;
    any = 0; all = -1;
    near_z = buf->near_z;
    buf->head = p;
    do {
        int x, y, z, shift, k, d0, d1, d2, d3, d4, mask;
        p->xy = src->xy;
        p->color.word = src->color;
        x = src->pos.vx; y = src->pos.vy; z = src->pos.vz;
        /* GTE leading-sign count scales the vector before the second projection. */
        __asm__ volatile ("mtc2 %0, $30" : : "r"((int)src->pos.pad));
        __asm__ volatile (".set noreorder\n\tlwc2 $0, %1\n\tlwc2 $1, %2\n\tmfc2 %0, $31\n\t.set reorder" : "=r"(shift) : "o"(*(u_long *)&src->pos.vx), "o"(*(u_long *)&src->pos.vz));
        __asm__ volatile ("cop2 0x180001");
        k = 19;
        shift = k - shift;
        if (shift >= 0) {
            x >>= shift; y >>= shift; z >>= shift;
        } else {
            k = -shift;
            x = (unsigned int)x << k; y = (unsigned int)y << k; z = (unsigned int)z << k;
        }
        p->pos.vx = x; p->pos.vy = y; p->pos.vz = z;
        __asm__ volatile (".set noreorder\n\tlwc2 $0, %1\n\tlwc2 $1, %2\n\tcfc2 %0, $31\n\t.set reorder" : "=r"(mask) : "o"(p->pos.vx), "o"(p->pos.vz), "m"(p->pos));
        __asm__ volatile ("cop2 0x180001");
        if (mask < 0) __asm__ volatile ("swc2 $14, %0" : "=m"(p->xy));
        /* The two matrix products give the four side-plane distances. */
        __asm__ volatile ("cop2 0x4a6012");
        __asm__ volatile ("mfc2 %0, $9" : "=r"(d1));
        __asm__ volatile ("mfc2 %0, $10" : "=r"(d2));
        __asm__ volatile ("cop2 0x4c6012");
        __asm__ volatile ("mfc2 %0, $9" : "=r"(d3));
        __asm__ volatile ("mfc2 %0, $10" : "=r"(d4));
        d0 = z - near_z;
        mask = d0 < 0;
        p->dist[0] = d0;
        p->dist[1] = d1;
        if (d1 < 0) mask |= 2;
        p->dist[2] = d2;
        if (d2 < 0) mask |= 4;
        p->dist[3] = d3;
        if (d3 < 0) mask |= 8;
        p->dist[4] = d4;
        if (d4 < 0) mask |= 16;
        p->flags = mask;
        p[1].prev = p; p++; p[-1].next = p;
        any |= mask; all &= mask;
        ++src;
    } while (p != end);
    buf->free = end;
    if (!all) {
    ringHead = buf->head;
    --end;
    ringHead->prev = end;
    end->next = ringHead;
    end = &buf->points[13];
    do { p[1].prev = p; p++; p[-1].next = p; } while (p != end);
    ringHead = buf->free;
    ringHead->prev = end;
    end->next = ringHead;
    do { plane = 0; } while (0);
    for (; ; ++plane) {
        int active;
        struct ClipPoint *first;
        if (!any) break;
        bit = 1 << plane; active = any & bit; any -= active;
        if (!active) continue;
        cur = buf->head; first = cur;
        last = 0; count = 0;
        do {
            int outside, crossing;
            struct ClipPoint **dst;
            next = cur->next;
            outside = cur->flags & bit;
            crossing = outside ^ (next->flags & bit);
            if (!outside) {
                cur->prev = last;
                dst = &last->next;
                if (!last) dst = &buf->head;
                *dst = cur;
                last = cur; ++count;
            }
            if (crossing) {
                int f, g, da, denom, m, t;
                int x, y, z, shift, d0, d1, d2, d3, d4, mask;
                int red, green, blue;
                a = cur; b = next;
                if (outside) { a = next; b = cur; }
                da = a->dist[plane];
                denom = da - b->dist[plane];
                f = (da << 12) / denom;
                r = buf->free; ++count; buf->free = r->next;
                g = 4096 - f;
                r->prev = last;
                dst = &last->next;
                if (!last) dst = &buf->head;
                *dst = r;
                last = r;
                /* Blend the endpoint positions in the GTE accumulators. */
                x = a->pos.vx;
                y = a->pos.vy;
                z = a->pos.vz;
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $8\n\t.set reorder" : : "r"(g));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $9\n\t.set reorder" : : "r"(x));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $10\n\t.set reorder" : : "r"(y));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $11\n\t.set reorder" : : "r"(z));
                __asm__ volatile (".set noreorder\n\tnop\n\tnop\n\tcop2 0x190003d\n\t.set reorder");
                x = b->pos.vx;
                y = b->pos.vy;
                z = b->pos.vz;
                { int positionBlendFlags; __asm__ volatile ("cfc2 %0, $31" : "=r"(positionBlendFlags)); }
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $8\n\t.set reorder" : : "r"(f));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $9\n\t.set reorder" : : "r"(x));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $10\n\t.set reorder" : : "r"(y));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $11\n\t.set reorder" : : "r"(z));
                __asm__ volatile (".set noreorder\n\tnop\n\tnop\n\tcop2 0x1a0003e\n\t.set reorder");
                __asm__ volatile ("mfc2 %0, $25" : "=r"(x));
                __asm__ volatile ("mfc2 %0, $26" : "=r"(y));
                __asm__ volatile ("mfc2 %0, $27" : "=r"(z));
                m = x; if (x < 0) m = -x;
                t = y; if (y < 0) t = -y; m |= t;
                t = z; if (z < 0) t = -z; m |= t;
                __asm__ volatile ("mtc2 %0, $30" : : "r"(m));
                __asm__ volatile ("nop\n\tnop\n\tmfc2 %0, $31" : "=r"(shift));
                shift = 19 - shift;
                if (shift >= 0) {
                    x >>= shift; y >>= shift; z >>= shift;
                } else {
                    x = (unsigned int)x << -shift; y = (unsigned int)y << -shift; z = (unsigned int)z << -shift;
                }
                r->pos.vx = x; r->pos.vy = y; r->pos.vz = z;
                /* Blend the vertex colors at the same intersection. */
                red = a->color.rgb[0];
                green = a->color.rgb[1];
                blue = a->color.rgb[2];
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $8\n\t.set reorder" : : "r"(g));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $9\n\t.set reorder" : : "r"(red));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $10\n\t.set reorder" : : "r"(green));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $11\n\t.set reorder" : : "r"(blue));
                __asm__ volatile (".set noreorder\n\tnop\n\tnop\n\tcop2 0x198003d\n\t.set reorder");
                red = b->color.rgb[0];
                green = b->color.rgb[1];
                blue = b->color.rgb[2];
                { int colorBlendFlags; __asm__ volatile ("cfc2 %0, $31" : "=r"(colorBlendFlags)); }
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $8\n\t.set reorder" : : "r"(f));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $9\n\t.set reorder" : : "r"(red));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $10\n\t.set reorder" : : "r"(green));
                __asm__ volatile (".set noreorder\n\tmtc2 %0, $11\n\t.set reorder" : : "r"(blue));
                __asm__ volatile (".set noreorder\n\tnop\n\tnop\n\tcop2 0x1a8003e\n\t.set reorder");
                __asm__ volatile ("mfc2 %0, $9" : "=r"(red));
                __asm__ volatile ("mfc2 %0, $10" : "=r"(green));
                __asm__ volatile ("mfc2 %0, $11" : "=r"(blue));
                r->color.rgb[0] = red;
                r->color.rgb[1] = green;
                r->color.rgb[2] = blue;
                __asm__ volatile ("lwc2 $0, %0\n\tlwc2 $1, %1" : : "o"(*(u_long *)&r->pos.vx), "o"(*(u_long *)&r->pos.vz));
                __asm__ volatile ("nop\n\tcop2 0x180001");
                __asm__ volatile ("swc2 $14, %0" : "=m"(r->xy));
                /* The two matrix products give the four side-plane distances. */
                __asm__ volatile ("cop2 0x4a6012");
                __asm__ volatile ("mfc2 %0, $9\n\tmfc2 %1, $10" : "=r"(d1), "=r"(d2));
                __asm__ volatile ("cop2 0x4c6012");
                __asm__ volatile ("mfc2 %0, $9\n\tmfc2 %1, $10" : "=r"(d3), "=r"(d4));
                d0 = z - buf->near_z;
                mask = d0 < 0;
                r->dist[1] = d1;
                r->dist[0] = d0;
                if (d1 < 0) mask |= 2;
                r->dist[2] = d2;
                if (d2 < 0) mask |= 4;
                r->dist[3] = d3;
                if (d3 < 0) mask |= 8;
                r->dist[4] = d4;
                if (d4 < 0) mask |= 16;
                r->flags = mask;
            }
            cur = next;
        } while (cur != first);
        cur = buf->head;
        last->next = cur;
        if (!last) return;
        cur->prev = last;
        if (count < 3) return;
    }
    {
        struct ClipPoint *p0 = buf->head;
        struct ClipPoint *reverseVertex, *b4, *c4;
        tail = buf->cursor;
        cur_pkt = tail;
        tri = buf->color & ~(8U << 24);
        quad = tri | (8U << 24);
        tri >>= 24;
        quad >>= 24;
        reverseVertex = p0->prev; b4 = p0->next; c4 = reverseVertex->prev;
        packet = tail;
        while (b4 != reverseVertex) {
            tail = cur_pkt;
            if (b4 == c4) {
                packet[0] = 6U << 24;
                packet[2] = p0->xy;
                packet[4] = reverseVertex->xy;
                packet[6] = b4->xy;
                packet[1] = p0->color.word;
                packet[3] = reverseVertex->color.word;
                packet[5] = b4->color.word;
                ((unsigned char *)packet)[7] = tri;
                packet += 7; break;
            }
            tail[0] = (unsigned int)(unsigned long)(tail + 9) + 0x88000000U;
            tail[2] = p0->xy;
            tail[4] = reverseVertex->xy;
            tail[6] = b4->xy;
            tail[8] = c4->xy;
            tail[1] = p0->color.word;
            tail[3] = reverseVertex->color.word;
            tail[5] = b4->color.word;
            tail[7] = c4->color.word;
            ((unsigned char *)tail)[7] = quad;
            cur_pkt = tail + 9;
            p0 = b4; b4 = b4->next; reverseVertex = c4; c4 = reverseVertex->prev;
            packet = cur_pkt;
        }
    }
    start = buf->cursor;
    buf->cursor = packet;
    ot = buf->ot;
    start_shifted = (unsigned long)start << 8;
    /* Link the packet chain through the low 24 bits of the GPU tags. */
    __asm__ volatile ("lwl %0, 2(%1)" : "=r"(link) : "r"(ot), "m"(*ot));
    __asm__ volatile ("swl %1, 2(%2)" : "=m"(*ot) : "r"(start_shifted), "r"(ot));
    __asm__ volatile ("swl %1, 2(%2)" : "=m"(*tail) : "r"(link), "r"(tail));
    }
}
