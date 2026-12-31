/*
 * Resident 3D vehicle and wheel LOD renderer bridging C view transforms to
 * hand-written GTE polygon/model routines (model_render_gte.s, etc.).
 */
#include "gt2_config.h"
#include <memory.h>
#include <sys/types.h>
#include <libgte.h>
#include <libcd.h>
#include "race/input_stream.h"
#include "cd/volume_directory.h"
#include "menu/key_box.h"
#include <strings.h>
#include "car/car_gear_ratios.h"
#include "menu/panel_label.h"
#include "render/clip_gouraud_polygon.h"
#include "audio/spu_dma_transfer.h"
#include "runtime/vsync_list.h"
#include "gt2_crt.h"
#include "render/display_state.h"
#include "render/matrix.h"
#include "runtime/resident_hooks.h"
#include "psx_scratchpad.h"
#include "gte_inline.h"
#include "psx_intrinsics.h"
#include "render/resident_render.h"
#include "../resident_internal.h"

struct VehicleRenderView {
    unsigned int view_header[2];
    struct draw_state state;
    unsigned int view_tail[2];
    long lod_scale;
    MatrixRow light_matrix;
};

struct VehicleRenderObject {
    unsigned char body_lod;
    unsigned char variant;
    unsigned char shade;
    unsigned char extra_pass_flag;
    unsigned char grayscale_intensity;
    unsigned char render_flags;
    unsigned short clut;
    unsigned short texture_page;
    unsigned short align_0a;
    unsigned char *model_data;
    MATRIX transform;
};

struct VehicleLodModelHeader {
    unsigned int header_words[5];
    unsigned int data[2];
    unsigned int geometry_words[8];
    SVECTOR bounds_min;
    SVECTOR bounds_max;
    unsigned short clip_near;
    unsigned short clip_far;
};

/* Transforms one vehicle wheel into scratchpad view space, selects its LOD
 * geometry stream, and emits GTE-projected textured quad strips for tire and rim. */
static void render_vehicle_wheel(unsigned char *view, MATRIX *transform, short *pose, unsigned char *model, int wheel_lod, int wheel_index)
{
    VehicleWheelScratch *sp = PSX_SCRATCH(VehicleWheelScratch);
    int axle_index, mirror_wheel, wheel_angle, mode;
    const unsigned int *wheel_geometry_stream;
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
    sp->state = ((struct VehicleRenderView *)view)->state;
    matrix_postmultiply_transform((MATRIX *)&sp->state.transform, (MATRIX *)transform);
    matrix_postmultiply_transform((MATRIX *)&sp->state.transform, &sp->matrix);
    if (mirror_wheel) {
        sp->state.transform.m[0][2] = -sp->state.transform.m[0][2];
        sp->state.transform.m[1][2] = -sp->state.transform.m[1][2];
        sp->state.transform.m[2][2] = -sp->state.transform.m[2][2];
    }
    SetupModelClipParameters((struct Frustum *)sp, 4096, 16, 12);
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
    GTE_SET_VZ0_NR(face_plane_z);
    GTE_SET_VZ1_NR(face_plane_z);
    GTE_SET_VZ2_NR(face_plane_z);
    GTE_SET_VXY0_NR(vertex_xy0);
    GTE_SET_VXY1_NR(vertex_xy1);
    GTE_SET_VXY2_NR(vertex_xy2);
    GTE_RTPT_B_NR_MEM();

    packed_texture_info = ((struct model_header *)model)->texture + sp->texture;
    face_quads[0].tag = 0x09000000;
    face_quads[0].color = 0x2c808080;
    face_quads[0].clut = packed_texture_info >> 16;
    face_quads[0].tpage = packed_texture_info;
    face_quads[0].uv0 = 0x002f;
    face_quads[0].uv1 = 0;
    face_quads[0].uv2 = 0x1717;
    face_quads[0].uv3 = 0x2f00;
    GTE_GET_FLAG(first_projection_flags);
    GTE_STORE_SXY0(face_quads[0].xy1);
    GTE_STORE_SXY1(face_quads[0].xy0);
    GTE_STORE_SXY1(face_quads[1].xy0);
    GTE_STORE_SXY2(face_quads[1].xy1);
    GTE_SET_VXY0(vertex_xy3);
    GTE_SET_VXY1(0);
    GTE_RTPT_B_MEM();
    depth_shift = sp->shift;
    face_quads[1].tag = 0x09000000;
    face_quads[1].color = 0x2c808080;
    face_quads[1].tpage = packed_texture_info;
    face_quads[1].clut = packed_texture_info >> 16;
    face_quads[1].uv0 = 0x002f;
    face_quads[1].uv1 = 0x2f2f;
    face_quads[1].uv2 = 0x1717;
    face_quads[1].uv3 = 0x2f00;
    GTE_STORE_SXY0(face_quads[0].xy3);
    GTE_STORE_SXY0(face_quads[1].xy3);
    GTE_STORE_SXY1(face_quads[0].xy2);
    GTE_STORE_SXY1(face_quads[1].xy2);
    GTE_GET_FLAG(second_projection_flags);
    GTE_GET_SZ2(depth);
    if ((first_projection_flags | second_projection_flags) < 0)
        return;
    depth <<= depth_shift;
    depth >>= 13;
    if (depth >= 4096)
        depth = 4095;
    slot = sp->state.ot + depth - 1;
    first_quad_link = (unsigned int)face_quads << 8;
    PSX_OT_GET_TAG_OV(previous_packet_link, slot);
    PSX_OT_SET_TAG_OV(slot, first_quad_link);
    PSX_OT_SET_TAG_OV(face_quads, previous_packet_link);
    second_quad_link = (unsigned int)(face_quads + 1) << 8;
    PSX_OT_GET_TAG_OV(previous_packet_link, slot);
    PSX_OT_SET_TAG_OV(slot, second_quad_link);
    PSX_OT_SET_TAG_OV(face_quads + 1, previous_packet_link);
    sp->next = face_quads + 2;
}

unsigned short g_course_map_base_file_index;


/* Selects the vehicle body LOD, clips its bounds, and renders visible geometry and eligible wheels. Returns the selected LOD or -1 if no distance threshold matches. */
int render_vehicle_model_lod(unsigned char *view, unsigned char *vehicle, int flag)
{
    VehicleModelScratch *sp = PSX_SCRATCH(VehicleModelScratch);
    struct level_entry *lod_entry;
    struct ModelRotationState { short m[3][3]; unsigned char rotation_reserved[6]; unsigned char *model; } rotation;
    unsigned char *model, *vehicle_model_data, *table;
    unsigned long lod_distance_squared;
    int body_lod, variant, shade, grayscale_intensity, clut, texture_page, wheel_lod;
    unsigned int bounds_clip_flags;
    MATRIX *transform;

    sp->state = ((struct VehicleRenderView *)view)->state;
    transform = (MATRIX *)(vehicle + 16);
    matrix_postmultiply_transform((MATRIX *)&sp->state.transform, (MATRIX *)transform);
    lod_distance_squared = 0;
    vehicle_model_data = ((struct VehicleRenderObject *)vehicle)->model_data;
    body_lod = vehicle[0];
    variant = vehicle[1];
    shade = vehicle[2];
    grayscale_intensity = vehicle[4];
    clut = ((struct VehicleRenderObject *)vehicle)->clut;
    texture_page = ((struct VehicleRenderObject *)vehicle)->texture_page;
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
        lod_distance_squared = model_lod_compute_scaled_distance_squared(table, sp->state.transform.t, ((struct VehicleRenderView *)view)->lod_scale);
        body_lod = model_lod_find_threshold_index(table, lod_distance_squared);
        if (body_lod == -1)
            return -1;
    } else {
        body_lod--;
    }
    MultiplyRotationMatrices3x3((MatrixRow *)rotation.m, (MatrixRow *)(view + 124), (MatrixRow *)(vehicle + 16));
    lod_entry = &((VehicleLodTable *)table)->entries[body_lod];
    model = lod_entry->model;
    SetupModelClipParameters((struct Frustum *)sp, ((struct VehicleLodModelHeader *)model)->clip_far, ((struct VehicleLodModelHeader *)model)->clip_near, 12);
    sp->data[0] = ((struct VehicleLodModelHeader *)model)->data[0];
    sp->data[1] = ((struct VehicleLodModelHeader *)model)->data[1];
    bounds_clip_flags = TestModelBoundsClip((struct Frustum *)sp, (SVECTOR *)(model + 60), (SVECTOR *)(model + 68));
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
            render_packed_model_gte(model, rotation.m);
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


struct UnsignedTextureRect {
    unsigned short x;
    unsigned short y;
    unsigned short w;
    unsigned short h;
};

/* Transfers a four-row CLUT bank starting at page row 224 plus four rows per bank, then waits for GPU DMA. */
void transfer_texture_page_clut_bank(unsigned int clut_data, unsigned int texture_page, unsigned int clut_bank_index)
{
    struct UnsignedTextureRect clut_rect;

    clut_rect.x = (texture_page & 15) << 6;
    clut_rect.y = (texture_page << 4 & 256) + (clut_bank_index << 2) + 224;
    clut_rect.w = 64;
    clut_rect.h = 4;
    processTextureRect(&clut_rect, (unsigned short *)clut_data, 0);
    gpu_dma_sync();
}

/* Transfers the 64-word by 224-row pixel area at the texture page origin and waits for GPU DMA. */
void transfer_texture_page_pixels(unsigned int pixel_data, unsigned int texture_page)
{
    struct UnsignedTextureRect pixel_rect;

    pixel_rect.x = (texture_page & 15) << 6;
    pixel_rect.y = texture_page << 4 & 256;
    pixel_rect.w = 64;
    pixel_rect.h = 224;
    processTextureRect(&pixel_rect, (unsigned short *)pixel_data, 0);
    gpu_dma_sync();
}

struct TimBlockHeader {
    unsigned int size;
    unsigned short x;
    unsigned short y;
};


/* Rewrites the TIM pixel and CLUT positions in place, uploads pixels, and optionally uploads the CLUT at page row 224. Returns the last transfer result. */
unsigned int place_tim_on_texture_page(unsigned int tim_address, unsigned int texture_page, unsigned int upload_clut)
{
    struct TimBlockHeader *clut, *pixel;
    unsigned int x;
    unsigned int y;
    unsigned int transfer_result;

    clut = (struct TimBlockHeader *)(tim_address + 8);
    x = (texture_page & 15) << 6;
    y = (texture_page << 4) & 256;
    pixel = (struct TimBlockHeader *)((unsigned char *)clut + clut->size);
    clut->x = x;
    clut->y = y + 224;
    pixel->x = x;
    pixel->y = y;
    transfer_result = (unsigned int)tim_upload_pixels_to_rect((struct TimHeader *)tim_address, 0);
    if (upload_clut != 0) {
        transfer_result = (unsigned int)tim_upload_clut_to_rect((struct TimHeader *)tim_address, 0);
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
    GTE_SET_RGBC(zero);
    GTE_SET_RFC((target_rgb << 4) & 0xff0);
    GTE_SET_GFC((target_rgb >> 4) & 0xff0);
    GTE_SET_BFC((target_rgb >> 12) & 0xff0);
    palette_end = dst + 256;
    do {
        unsigned int mask = *preserve_mask_ptr;
        mask_group_end = dst + 16;
        do {
            unsigned int palette_color = *src++;
            if ((mask & 1) == 0) {
                unsigned int original_color = palette_color;
                GTE_SET_IR0_IRGB_INTPL_N3_NR(blend_weight, original_color);
                GTE_GET_ORGB(palette_color);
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
