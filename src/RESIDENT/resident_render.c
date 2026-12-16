/*
 * Resident 3D vehicle and wheel LOD renderer bridging C view transforms to
 * hand-written GTE polygon/model routines (model_render_gte.s, etc.).
 */
#include "gt2_config.h"
#include <memory.h>
#include <sys/types.h>
#include <libgte.h>
#include <libcd.h>
#include "input_stream.h"
#include "volume_directory.h"
#include "key_box.h"
#include <strings.h>
#include "car_gear_ratios.h"
#include "panel_label.h"
#include "clip_gouraud_polygon.h"
#include "spu_dma_transfer.h"
#include "vsync_list.h"
#include "checksum.h"
#include "display_state.h"
#include "matrix.h"
#include "resident_hooks.h"
#include "psx_scratchpad.h"


extern void render_packed_model_gte(void *model, void *matrix);
extern void render_visible_model_part(void *model, void *matrix);

extern void render_shaded_quad_strip_gte(void *context, const unsigned int *stream);

extern MATRIX *matrix_postmultiply_transform(MATRIX *m, MATRIX *rhs);
extern void SetupModelClipParameters(unsigned int context, unsigned int scale, unsigned int precision, unsigned int shift);

/* Transforms one vehicle wheel into scratchpad view space, selects its LOD
 * geometry stream, and emits GTE-projected textured quad strips for tire and rim. */
static void render_vehicle_wheel(unsigned char *view, MATRIX *transform, short *pose, unsigned char *model, int wheel_lod, int wheel_index)
{
    struct quad {
        unsigned int tag, color, xy0;
        unsigned short uv0, clut;
        unsigned int xy1;
        unsigned short uv1, tpage;
        unsigned int xy2;
        unsigned short uv2, pad2;
        unsigned int xy3;
        unsigned short uv3, pad3;
    };
    struct draw_state {
        MATRIX transform;
        unsigned char pad[68];
        unsigned int *ot;
    };
    struct scratch {
        struct draw_state state;
        struct quad *next, *limit;
        unsigned char pad[40];
        unsigned short shift, pad2;
        MATRIX matrix;
        unsigned char pad3[732];
        signed char mode;
        unsigned int texture;
    } *sp = PSX_SCRATCH(struct scratch);
    int axle_index, mirror_wheel, wheel_angle, mode;
    const unsigned int *wheel_geometry_stream;
    struct model_header {
        unsigned char pad[64];
        unsigned int texture;
        unsigned short z[2];
    };
    unsigned int *face_vertices_xy;
    unsigned int face_plane_z, vertex_xy0, vertex_xy1, vertex_xy2, vertex_xy3;
    unsigned int packed_texture_info, previous_packet_link, first_quad_link, second_quad_link;
    struct quad *face_quads;
    int first_projection_flags, second_projection_flags, depth, depth_shift;
    unsigned int *slot;

    if (sp->next > sp->limit)
        return;

    axle_index = (wheel_index >> 1) & 1;
    mirror_wheel = wheel_index & 1;
    wheel_geometry_stream = (unsigned int *)(model + (112 + axle_index * 520));
    if (wheel_lod == 1)
        wheel_geometry_stream = (unsigned int *)(model + (1152 + axle_index * 280));
    if (wheel_lod == 2)
        wheel_geometry_stream = (unsigned int *)(model + (1712 + axle_index * 220));

    wheel_angle = pose[4];
    if (mirror_wheel)
        wheel_angle += 2048;
    matrix_set_euler_rotation(&sp->matrix, wheel_angle, pose[5], pose[6]);
    sp->matrix.t[0] = pose[0] << 4;
    sp->matrix.t[1] = pose[1] << 4;
    sp->matrix.t[2] = pose[2] << 4;
    sp->state = *(struct draw_state *)(view + 8);
    matrix_postmultiply_transform(&sp->state.transform, transform);
    matrix_postmultiply_transform(&sp->state.transform, &sp->matrix);
    if (mirror_wheel) {
        sp->state.transform.m[0][2] = -sp->state.transform.m[0][2];
        sp->state.transform.m[1][2] = -sp->state.transform.m[1][2];
        sp->state.transform.m[2][2] = -sp->state.transform.m[2][2];
    }
    SetupModelClipParameters((unsigned int)sp, 4096, 16, 12);
    mode = sp->mode;
    if (mirror_wheel) {
        if (mode == 0)
            sp->mode = -1;
        else
            sp->mode = 0;
    }
    render_shaded_quad_strip_gte(sp, wheel_geometry_stream);
    sp->mode = mode;
    face_vertices_xy = (unsigned int *)(axle_index ? model + 92 : model + 72);
    face_quads = sp->next;
    face_plane_z = ((struct model_header *)model)->z[axle_index];
    vertex_xy0 = face_vertices_xy[0];
    vertex_xy1 = face_vertices_xy[1];
    vertex_xy2 = face_vertices_xy[2];
    vertex_xy3 = face_vertices_xy[3];
    __asm__ volatile (".set push\n\t.set noreorder\n\tmtc2 %0, $1\n\t.set pop" : : "r"(face_plane_z));
    __asm__ volatile (".set push\n\t.set noreorder\n\tmtc2 %0, $3\n\t.set pop" : : "r"(face_plane_z));
    __asm__ volatile (".set push\n\t.set noreorder\n\tmtc2 %0, $5\n\t.set pop" : : "r"(face_plane_z));
    __asm__ volatile (".set push\n\t.set noreorder\n\tmtc2 %0, $0\n\t.set pop" : : "r"(vertex_xy0));
    __asm__ volatile (".set push\n\t.set noreorder\n\tmtc2 %0, $2\n\t.set pop" : : "r"(vertex_xy1));
    __asm__ volatile (".set push\n\t.set noreorder\n\tmtc2 %0, $4\n\t.set pop" : : "r"(vertex_xy2));
    __asm__ volatile (".set push\n\t.set noreorder\n\tc2 0x280030\n\t.set pop" : : : "memory");

    packed_texture_info = ((struct model_header *)model)->texture + sp->texture;
    face_quads[0].tag = 0x09000000;
    face_quads[0].color = 0x2c808080;
    face_quads[0].clut = packed_texture_info >> 16;
    face_quads[0].tpage = packed_texture_info;
    face_quads[0].uv0 = 0x002f;
    face_quads[0].uv1 = 0;
    face_quads[0].uv2 = 0x1717;
    face_quads[0].uv3 = 0x2f00;
    __asm__ volatile ("cfc2 %0, $31" : "=r"(first_projection_flags));
    __asm__ volatile ("swc2 $12, %0" : "=m"(face_quads[0].xy1));
    __asm__ volatile ("swc2 $13, %0" : "=m"(face_quads[0].xy0));
    __asm__ volatile ("swc2 $13, %0" : "=m"(face_quads[1].xy0));
    __asm__ volatile ("swc2 $14, %0" : "=m"(face_quads[1].xy1));
    __asm__ volatile ("mtc2 %0, $0" : : "r"(vertex_xy3));
    __asm__ volatile ("mtc2 %0, $2" : : "r"(0));
    __asm__ volatile ("c2 0x280030" : : : "memory");
    depth_shift = sp->shift;
    face_quads[1].tag = 0x09000000;
    face_quads[1].color = 0x2c808080;
    face_quads[1].tpage = packed_texture_info;
    face_quads[1].clut = packed_texture_info >> 16;
    face_quads[1].uv0 = 0x002f;
    face_quads[1].uv1 = 0x2f2f;
    face_quads[1].uv2 = 0x1717;
    face_quads[1].uv3 = 0x2f00;
    __asm__ volatile ("swc2 $12, %0" : "=m"(face_quads[0].xy3));
    __asm__ volatile ("swc2 $12, %0" : "=m"(face_quads[1].xy3));
    __asm__ volatile ("swc2 $13, %0" : "=m"(face_quads[0].xy2));
    __asm__ volatile ("swc2 $13, %0" : "=m"(face_quads[1].xy2));
    __asm__ volatile ("cfc2 %0, $31" : "=r"(second_projection_flags));
    __asm__ volatile ("mfc2 %0, $18" : "=r"(depth));
    if ((first_projection_flags | second_projection_flags) < 0)
        return;
    depth <<= depth_shift;
    depth >>= 13;
    if (depth >= 4096)
        depth = 4095;
    slot = sp->state.ot + depth - 1;
    first_quad_link = (unsigned int)face_quads << 8;
    __asm__ volatile ("lwl %0, 2+%1" : "=r"(previous_packet_link) : "o"(*slot));
    __asm__ volatile ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])slot) : "r"(first_quad_link));
    __asm__ volatile ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])face_quads) : "r"(previous_packet_link));
    second_quad_link = (unsigned int)(face_quads + 1) << 8;
    __asm__ volatile ("lwl %0, 2+%1" : "=r"(previous_packet_link) : "o"(*slot));
    __asm__ volatile ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])slot) : "r"(second_quad_link));
    __asm__ volatile ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])(face_quads + 1)) : "r"(previous_packet_link));
    sp->next = face_quads + 2;
}

unsigned short g_course_map_base_file_index;
extern unsigned long *g_prim_buf_ptr;
extern unsigned int *g_prim_buf_end;
extern unsigned long model_lod_compute_scaled_distance_squared(void *, long *, long);
extern int model_lod_find_threshold_index(void *, unsigned long);
extern void *MultiplyRotationMatrices3x3(void *, void *, void *);
extern unsigned int TestModelBoundsClip(void *, SVECTOR *, SVECTOR *);
extern void render_transformed_vehicle_model(unsigned char *, unsigned char *, void **);

/* Selects the vehicle body LOD, clips its bounds, and renders visible geometry and eligible wheels. Returns the selected LOD or -1 if no distance threshold matches. */
int render_vehicle_model_lod(unsigned char *view, unsigned char *vehicle, int flag)
{
    struct draw_state {
        MATRIX transform;
        unsigned char pad[68];
        unsigned int *ot;
    };
    struct scratch {
        struct draw_state state;
        unsigned long *next;
        unsigned int *limit;
        unsigned int data[2];
        unsigned char pad[800];
        signed char mode, lit;
        unsigned int texture, shade, tri, quad;
        unsigned short clut, page;
        unsigned int material;
    } *sp = PSX_SCRATCH(struct scratch);
    struct level_entry { int threshold; unsigned char *model; };
    struct levels { int count; struct level_entry entries[1]; };
    struct materials { int pad[2]; unsigned int values[4]; };
    struct level_entry *lod_entry;
    struct { short m[3][3]; unsigned char pad[6]; unsigned char *model; } rotation;
    unsigned char *model, *vehicle_model_data, *table;
    unsigned long lod_distance_squared;
    int body_lod, variant, shade, grayscale_intensity, clut, texture_page, wheel_lod;
    unsigned int bounds_clip_flags;
    MATRIX *transform;

    sp->state = *(struct draw_state *)(view + 8);
    transform = (MATRIX *)(vehicle + 16);
    matrix_postmultiply_transform(&sp->state.transform, transform);
    lod_distance_squared = 0;
    vehicle_model_data = *(unsigned char **)(vehicle + 12);
    body_lod = vehicle[0];
    variant = vehicle[1];
    shade = vehicle[2];
    grayscale_intensity = vehicle[4];
    clut = *(unsigned short *)(vehicle + 6);
    texture_page = *(unsigned short *)(vehicle + 8);
    table = vehicle_model_data + 2152;
    sp->mode = flag ? -1 : 0;
    sp->texture = variant << 24;
    sp->shade = shade << 16;
    sp->tri = grayscale_intensity | grayscale_intensity << 8 | grayscale_intensity << 16 | 0x26000000;
    sp->quad = grayscale_intensity | grayscale_intensity << 8 | grayscale_intensity << 16 | 0x2e000000;
    sp->clut = clut;
    sp->page = texture_page | 32;
    sp->lit = grayscale_intensity ? -1 : 0;
    if (body_lod == 0) {
        lod_distance_squared = model_lod_compute_scaled_distance_squared(table, sp->state.transform.t, *(long *)(view + 120));
        body_lod = model_lod_find_threshold_index(table, lod_distance_squared);
        if (body_lod == -1)
            return -1;
    } else {
        body_lod--;
    }
    MultiplyRotationMatrices3x3(rotation.m, view + 124, vehicle + 16);
    lod_entry = &((struct levels *)table)->entries[body_lod];
    model = lod_entry->model;
    SetupModelClipParameters((unsigned int)sp, *(unsigned short *)(model + 78), *(unsigned short *)(model + 76), 12);
    sp->data[0] = *(unsigned int *)(model + 20);
    sp->data[1] = *(unsigned int *)(model + 24);
    bounds_clip_flags = TestModelBoundsClip(sp, (SVECTOR *)(model + 60), (SVECTOR *)(model + 68));
    rotation.model = model;
    if (!(bounds_clip_flags & 31)) {
        sp->next = g_prim_buf_ptr;
        sp->limit = g_prim_buf_end - 2048;
        rotation.m[0][0] >>= 3;
        rotation.m[0][1] >>= 3;
        rotation.m[0][2] >>= 3;
        rotation.m[1][0] = -(rotation.m[1][0] >> 3);
        rotation.m[1][1] = -(rotation.m[1][1] >> 3);
        rotation.m[1][2] = -(rotation.m[1][2] >> 3);
        rotation.m[2][0] >>= 3;
        rotation.m[2][1] >>= 3;
        rotation.m[2][2] >>= 3;
        if (!((bounds_clip_flags >> 16) & 63))
            render_packed_model_gte((void *)model, (void *)rotation.m);
        else
            render_visible_model_part((void *)rotation.model, (void *)rotation.m);
        if (lod_distance_squared < 9216 && variant < 3) {
            wheel_lod = 2;
            if (lod_distance_squared < 2304) wheel_lod = 1;
            if (lod_distance_squared < 576) wheel_lod = 0;
            sp->material = ((struct materials *)vehicle_model_data)->values[variant];
            render_vehicle_wheel(view, transform, (short *)(vehicle + 48), vehicle_model_data, wheel_lod, 0);
            render_vehicle_wheel(view, transform, (short *)(vehicle + 64), vehicle_model_data, wheel_lod, 1);
            render_vehicle_wheel(view, transform, (short *)(vehicle + 80), vehicle_model_data, wheel_lod, 2);
            render_vehicle_wheel(view, transform, (short *)(vehicle + 96), vehicle_model_data, wheel_lod, 3);
        }
        if (vehicle[3] && (body_lod < 2 || variant == 3))
            render_transformed_vehicle_model(view, vehicle, (void **)vehicle_model_data);
        g_prim_buf_ptr = sp->next;
    }
    return body_lod;
}

void gpu_dma_sync(void);
extern int processTextureRect(void *, void *, int);

/* Transfers a four-row CLUT bank starting at page row 224 plus four rows per bank, then waits for GPU DMA. */
void transfer_texture_page_clut_bank(unsigned int clut_data, unsigned int texture_page, unsigned int clut_bank_index)
{
    struct { unsigned short f0; unsigned short f2; unsigned short f4; unsigned short f6; } clut_rect;

    clut_rect.f0 = (texture_page & 15) << 6;
    clut_rect.f2 = (texture_page << 4 & 256) + (clut_bank_index << 2) + 224;
    clut_rect.f4 = 64;
    clut_rect.f6 = 4;
    processTextureRect(&clut_rect, clut_data, 0);
    gpu_dma_sync();
}

/* Transfers the 64-word by 224-row pixel area at the texture page origin and waits for GPU DMA. */
void transfer_texture_page_pixels(unsigned int pixel_data, unsigned int texture_page)
{
    struct { unsigned short f0; unsigned short f2; unsigned short f4; unsigned short f6; } pixel_rect;

    pixel_rect.f0 = (texture_page & 15) << 6;
    pixel_rect.f2 = texture_page << 4 & 256;
    pixel_rect.f4 = 64;
    pixel_rect.f6 = 224;
    processTextureRect(&pixel_rect, pixel_data, 0);
    gpu_dma_sync();
}

typedef struct {
    unsigned char pad_0x0[4];
    unsigned short vram_x;
    unsigned short vram_y;
} TimBlockPositionHeader;
extern void *tim_upload_clut_to_rect(void *, void *);
extern void *tim_upload_pixels_to_rect(void *, void *);

/* Rewrites the TIM pixel and CLUT positions in place, uploads pixels, and optionally uploads the CLUT at page row 224. Returns the last transfer result. */
unsigned int place_tim_on_texture_page(unsigned int tim_address, unsigned int texture_page, unsigned int upload_clut)
{
    struct {
        unsigned int size;
        unsigned short x;
        unsigned short y;
    } *clut, *pixel;
    unsigned int x;
    unsigned int y;
    unsigned int transfer_result;

    clut = (void *)(tim_address + 8);
    x = (texture_page & 15) << 6;
    y = (texture_page << 4) & 256;
    pixel = (void *)((unsigned char *)clut + clut->size);
    clut->x = x;
    clut->y = y + 224;
    pixel->x = x;
    pixel->y = y;
    transfer_result = (unsigned int)tim_upload_pixels_to_rect((void *)tim_address, 0);
    if (upload_clut != 0) {
        transfer_result = (unsigned int)tim_upload_clut_to_rect((void *)tim_address, 0);
    }
    return transfer_result;
}

/* Blends 256 palette entries toward the target RGB using the GTE. Set bits in the mask following the source palette preserve the corresponding entries. */
void blend_masked_clut_256(unsigned short *dst, unsigned short *src, unsigned int target_rgb, unsigned int blend_weight)
{
    unsigned short *preserve_mask_ptr;
    unsigned short *palette_end;
    unsigned short *mask_group_end;
    unsigned int zero;

    preserve_mask_ptr = src + 256;
    zero = 0;
    __asm__ volatile ("mtc2 %0, $6" : : "r"(zero));
    __asm__ volatile ("ctc2 %0, $21" : : "r"((target_rgb << 4) & 0xff0));
    __asm__ volatile ("ctc2 %0, $22" : : "r"((target_rgb >> 4) & 0xff0));
    __asm__ volatile ("ctc2 %0, $23" : : "r"((target_rgb >> 12) & 0xff0));
    palette_end = dst + 256;
    do {
        unsigned int mask = *preserve_mask_ptr;
        mask_group_end = dst + 16;
        do {
            unsigned int palette_color = *src++;
            if ((mask & 1) == 0) {
                unsigned int original_color = palette_color;
                __asm__ volatile (
                    ".set noreorder\n\t"
                    "mtc2 %0, $8\n\t"
                    "mtc2 %1, $28\n\t"
                    "nop\n\tnop\n\tnop\n\t"
                    "cop2 0x980011\n\t"
                    ".set reorder"
                    : : "r"(blend_weight), "r"(original_color)
                );
                __asm__ volatile ("mfc2 %0, $29" : "=r"(palette_color));
                if (original_color != 0 && palette_color == 0) {
                    palette_color = 0x8000;
                } else {
                    palette_color |= original_color & 0x8000;
                }
            }
            *dst++ = palette_color;
            mask >>= 1;
        } while (dst != mask_group_end);
        preserve_mask_ptr++;
    } while (dst != palette_end);
}
