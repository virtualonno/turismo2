#include "psx_scratchpad.h"
#include "race/camera_path.h"
#include "race/race_entries.h"
#include "race/race_prim.h"
#include "race/race_state_hooks.h"
#include "offsets.h"
#include "gte_inline.h"
#include "psx_intrinsics.h"
#include "render/matrix.h"
#include "race/race_course_render.h"
#include "render/matrix_translation.h"


struct CourseObjectLodEntry {
    int key;
    unsigned char *part;
};

struct CourseObjectModel {
    int header;
    struct CourseObjectLodEntry lods[1];
};

struct DepthShiftWord {
    int packed;
};

struct CoursePrimPtrSlot {
    unsigned long *value;
};

struct CoursePrimLimitSlot {
    unsigned int *value;
};

struct CourseObjectModelTable {
    int count;
    struct CourseObjectModel *models[1];
};

struct CourseObjectInstance {
    short rot_x, rot_y, rot_z;
    short model_index;
    short scale_x, scale_y, scale_z;
    short lod_scale;
    struct CourseObjectTranslation translation;
};

struct CourseObjectListHeader {
    unsigned int count;
    struct CourseObjectInstance instances[1];
};

struct CourseViewContext {
    unsigned int header[2];
    struct CourseViewScratch scratch;
    int clip_params[2];
    int lod_distance_scale;
    int transform_params[9];
    int current_sector_index;
    short camera_matrix[9];
};

struct CourseLightRecord {
    unsigned int xy;
    unsigned int z_and_scale;
    unsigned int light_params[2];
    unsigned int color;
};

struct CoursePartGeometry {
    unsigned int mesh_streams[9];
    unsigned char *trees;
    struct CourseLightRecord *lights;
    unsigned short prim_counts[10];
    unsigned short tree_count;
    unsigned short light_count;
    SVECTOR bounds_min;
    SVECTOR bounds_max;
    short clip_precision;
};

struct ObjectTreeBillboardRecord {
    int pos_xy;
    int pos_z;
    unsigned int dimensions;
    unsigned int color_code;
    unsigned int uv0_clut;
    unsigned int uv1_tpage;
    unsigned int uv23_pair;
};

struct SectorTreeBillboardRecord {
    unsigned int pos_xy;
    unsigned int y_and_texture;
    unsigned int dimensions;
    unsigned int color_code;
};

struct TreeTextureEntry {
    unsigned int uv0_clut;
    unsigned int uv1_tpage;
    unsigned int uv23_pair;
};

struct BillboardQuadPacket {
    unsigned int tag;
    unsigned int color_code;
    unsigned int xy0;
    unsigned int uv0_clut;
    unsigned int xy1;
    unsigned int uv1_tpage;
    unsigned int xy2;
    unsigned int uv2;
    unsigned int xy3;
    unsigned int uv3;
};

struct CourseSectorHeader {
    unsigned int header_words[3];
    unsigned int visible_group_mask;
    unsigned int sector_meta[8];
    int center_pos[3];
    int center_bounds_ext[2];
    unsigned int main_bbox_words[10];
    unsigned int alt_bbox_words[10];
    unsigned char *alt_part;
    unsigned int sector_extra[2];
    unsigned short *visibility_list;
};

struct CourseDataHeader {
    unsigned int header_words[2];
    unsigned int tree_textures;
    struct CourseSectorHeader *sectors[1];
};

struct CourseContextHeader {
    unsigned int header_words[4];
    struct CourseDataHeader *course;
    unsigned int state_words[65];
    unsigned int object_lists[33];
};

struct PolyGT4 {
    unsigned int tag;
    unsigned int rgb0;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    unsigned int rgb1;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    unsigned int rgb2;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short vertex2_reserved;
    unsigned int rgb3;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short vertex3_reserved;
};

/* Publish the new packet cursor before reloading the GTE light matrix
 * that the billboard pass borrowed for the yaw rotation. */
static inline void race_finish_tree_batch(volatile struct CourseRenderScratch *spad, unsigned char *prim)
{
    unsigned int light_matrix_word0, light_matrix_word1;
    unsigned int light_matrix_word2, light_matrix_word3, light_matrix_word4;

    spad->primitive = prim;
    light_matrix_word0 = spad->view.light_matrix[0];
    light_matrix_word1 = spad->view.light_matrix[1];
    GTE_SET_LIGHT_WORD(0, light_matrix_word0);
    light_matrix_word2 = spad->view.light_matrix[2];
    GTE_SET_LIGHT_WORD(1, light_matrix_word1);
    light_matrix_word3 = spad->view.light_matrix[3];
    GTE_SET_LIGHT_WORD(2, light_matrix_word2);
    light_matrix_word4 = spad->view.light_matrix[4];
    GTE_SET_LIGHT_WORD(3, light_matrix_word3);
    GTE_SET_LIGHT_WORD(4, light_matrix_word4);
}

/* Builds each trackside object transform in scratchpad RAM, selects its LOD
 * mesh by scaled squared distance, and submits clipped or unclipped geometry. */
static void race_render_course_object_list(unsigned int view_context, unsigned int object_list)
{
    unsigned int object_index;
    char *course_base = (char *)&g_race_context;
    short *sines = gt_sin_tbl;
    unsigned char *scratch = PSX_SCRATCH(unsigned char);

    for (object_index = 0;; object_index++) {
        unsigned char *object_matrix;
        unsigned char *object_instance;
        int object_lod_scale;
        int rotation_angle_z;
        struct CourseObjectModel *object_model;
        int lod_index;
        unsigned char *part;
        unsigned int clip_flags;

        if (object_index >= ((struct CourseObjectListHeader *)object_list)->count)
            break;

        object_matrix = (unsigned char *)&COURSE_MEMBER(object.matrix);
        object_instance = (unsigned char *)object_list + (object_index * 28 + 4);

        COURSE_MEMBER(object.matrix.translation) = ((struct CourseObjectInstance *)object_instance)->translation;
        rotation_angle_z = ((struct CourseObjectInstance *)object_instance)->rot_z;
        BuildRotationMatrixXYZ(&COURSE_MEMBER(object.matrix), -((struct CourseObjectInstance *)object_instance)->rot_y, ((struct CourseObjectInstance *)object_instance)->rot_x, rotation_angle_z);
        matrix_scale_local_axes(&COURSE_MEMBER(object.matrix), ((struct CourseObjectInstance *)object_instance)->scale_x, ((struct CourseObjectInstance *)object_instance)->scale_y, -((struct CourseObjectInstance *)object_instance)->scale_z);

        object_lod_scale = ((struct CourseObjectInstance *)object_instance)->lod_scale;
        {
            unsigned char *course_table_base = course_base;
            course_table_base += 0xb534;
            object_model = ((struct CourseObjectModelTable *)(((CourseState *)course_table_base)->object_model_table))->models[((struct CourseObjectInstance *)object_instance)->model_index];
        }
        COURSE_MEMBER(view) = ((struct CourseViewContext *)view_context)->scratch;
        matrix_postmultiply_transform((MATRIX *)COURSE_SCRATCH, (MATRIX *)object_matrix);

        lod_index = model_lod_find_threshold_index((struct ModelLodThresholdTable *)object_model, model_lod_compute_scaled_distance_squared((struct ModelLodThresholdTable *)object_model, (long *)((unsigned int)scratch | sizeof(COURSE_SCRATCH->view.rotation)), (((struct CourseViewContext *)view_context)->lod_distance_scale << 12) / object_lod_scale));
        if (lod_index == -1)
            continue;

        {
            int lod_entry_offset = lod_index * sizeof(struct CourseObjectLodEntry) + sizeof(object_model->header);
            struct CourseObjectLodEntry *selected_lod = (struct CourseObjectLodEntry *)((unsigned char *)object_model + lod_entry_offset);

            part = selected_lod->part;
        }
        SetupModelClipParameters((struct Frustum *)scratch, 4096, ((struct CoursePartGeometry *)part)->clip_precision, 12);
        clip_flags = TestModelBoundsClip((struct Frustum *)scratch, &((struct CoursePartGeometry *)part)->bounds_min, &((struct CoursePartGeometry *)part)->bounds_max);
        if ((clip_flags & 0x1f) != 0)
            continue;

        PSX_SCRATCH_AT(struct CoursePrimPtrSlot, COURSE_OFFSET(primitive))->value = g_prim_buf_ptr;
        PSX_SCRATCH_AT(struct CoursePrimLimitSlot, COURSE_OFFSET(primitive_limit))->value = g_prim_buf_end - 2048;

        {
            unsigned short tree_count = ((struct CoursePartGeometry *)part)->tree_count;
            unsigned char *tree_record = ((struct CoursePartGeometry *)part)->trees;
            struct CourseRenderScratch *spad = COURSE_SCRATCH;
            if (tree_count != 0) {
                unsigned int tree_billboard_word;
                unsigned int tree_record_bytes_or_yaw_sine = (tree_count * 7) << 2;
                unsigned char *tree_records_end = tree_record + tree_record_bytes_or_yaw_sine;
                unsigned int packed_negative_yaw_sine;
                unsigned char *prim = spad->primitive;

                tree_record_bytes_or_yaw_sine = (unsigned short)spad->yaw_sine.value;
                tree_billboard_word = (unsigned short)spad->yaw_cosine.value;
                packed_negative_yaw_sine = -(tree_record_bytes_or_yaw_sine << 16);
                GTE_SET_LIGHT_WORD(0, tree_billboard_word);
                GTE_SET_LIGHT_WORD(1, packed_negative_yaw_sine);
                GTE_SET_LIGHT_WORD(2, 0);
                GTE_SET_LIGHT_WORD(3, 0);
                GTE_SET_LIGHT_WORD(4, 0);

                do {
                    unsigned int tree_dimensions = ((struct ObjectTreeBillboardRecord *)tree_record)->dimensions;
                    int pos = ((struct ObjectTreeBillboardRecord *)tree_record)->pos_xy;
                    int tree_z_or_depth_shift = ((struct ObjectTreeBillboardRecord *)tree_record)->pos_z;
                    int tree_half_width_x, tree_half_width_z;
                    int tree_base_y, tree_top_y;
                    int tree_right_x;
                    int fourth_vertex_flags, tree_packet_word_or_flags;
                    int tree_depth1_or_ot_index, tree_depth2, tree_depth3, tree_depth4;
                    unsigned char *ot_base;

                    tree_billboard_word = tree_dimensions & 0xffff;
                    tree_dimensions >>= 16;
                    GTE_SET_IR1(tree_billboard_word);
                    GTE_LLIR();
                    tree_base_y = pos >> 16;
                    tree_top_y = tree_base_y + tree_dimensions;
                    spad->object.corners[0][1] = tree_top_y;
                    spad->object.corners[1][1] = tree_top_y;
                    spad->object.corners[2][1] = tree_base_y;
                    spad->object.corners[3][1] = tree_base_y;

                    do {
                        GTE_GET_IR1(tree_half_width_x);
                        GTE_GET_IR2(tree_half_width_z);

                        rotation_angle_z = pos - tree_half_width_x;
                        tree_depth1_or_ot_index = tree_z_or_depth_shift + tree_half_width_z;
                        tree_right_x = pos + tree_half_width_x;
                        pos = tree_z_or_depth_shift - tree_half_width_z;
                        spad->object.corners[0][0] = rotation_angle_z;
                        spad->object.corners[1][0] = tree_right_x;
                        spad->object.corners[2][0] = rotation_angle_z;
                        spad->object.corners[3][0] = tree_right_x;

                        GTE_SET_VZ0_VZ12_NR(pos, tree_depth1_or_ot_index);
                    } while (0);

                    GTE_LOAD_VXY0_OFF(spad, 164);
                    GTE_LOAD_VXY1_OFF(spad, 156);
                    GTE_LOAD_VXY2_OFF(spad, 172);
                    GTE_RTPT_B();

                    tree_billboard_word = ((struct ObjectTreeBillboardRecord *)tree_record)->uv0_clut;
                    rotation_angle_z = ((struct ObjectTreeBillboardRecord *)tree_record)->uv1_tpage;
                    tree_packet_word_or_flags = ((struct ObjectTreeBillboardRecord *)tree_record)->uv23_pair;
                    ((struct BillboardQuadPacket *)prim)->uv0_clut = tree_billboard_word;
                    ((struct BillboardQuadPacket *)prim)->uv1_tpage = rotation_angle_z;
                    ((struct BillboardQuadPacket *)prim)->uv2 = tree_packet_word_or_flags;
                    PSX_SWL_MEM(tree_packet_word_or_flags, prim[37]);

                    GTE_GET_FLAG(rotation_angle_z);
                    GTE_GET_SZ1(tree_depth1_or_ot_index);
                    GTE_GET_SZ2(tree_depth2);
                    GTE_GET_SZ3(tree_depth3);
                    GTE_LOAD_VXY0_STORE_SXY01_RTPS_NR(((struct BillboardQuadPacket *)prim)->xy1, ((struct BillboardQuadPacket *)prim)->xy0, spad, 180);

                    do {
                        ot_base = spad->view.ordering_table;
                        tree_packet_word_or_flags = 0x09000000;
                        tree_billboard_word = ((struct ObjectTreeBillboardRecord *)tree_record)->color_code;
                        ((struct BillboardQuadPacket *)prim)->tag = tree_packet_word_or_flags;
                        ((struct BillboardQuadPacket *)prim)->color_code = tree_billboard_word;
                        tree_z_or_depth_shift = ((struct DepthShiftWord *)&spad->object_depth_shift)->packed;
                    } while (0);
                    GTE_GET_FLAG(fourth_vertex_flags);
                    GTE_STORE_SXY1_NV(((struct BillboardQuadPacket *)prim)->xy2);
                    tree_packet_word_or_flags = rotation_angle_z | fourth_vertex_flags;
                    GTE_STORE_SXY2_NV(((struct BillboardQuadPacket *)prim)->xy3);

                    if (tree_packet_word_or_flags >= 0) {
                        unsigned char *ot_ptr;
                        GTE_GET_SZ3(tree_depth4);
                        tree_depth1_or_ot_index = (tree_depth1_or_ot_index + tree_depth2 + tree_depth3 + tree_depth4) >> 2;
                        tree_depth1_or_ot_index <<= tree_z_or_depth_shift;
                        tree_depth1_or_ot_index >>= 13;
                        if (tree_depth1_or_ot_index >= 4096)
                            tree_depth1_or_ot_index = 4095;
                        ot_ptr = ot_base + (tree_depth1_or_ot_index << 2);
                        do {
                            unsigned int addr = (unsigned int)prim << 8;
                            PSX_OT_GET_TAG(rotation_angle_z, ot_ptr);
                            PSX_OT_SET_TAG(ot_ptr, addr);
                            PSX_OT_SET_TAG(prim, rotation_angle_z);
                        } while (0);
                        prim += 40;
                    }
                    tree_record += 28;
                } while (tree_record != tree_records_end);

                race_finish_tree_batch(spad, prim);
            }
        }

        {
            unsigned short light_count = ((struct CoursePartGeometry *)part)->light_count;
            unsigned char *light_record = (unsigned char *)((struct CoursePartGeometry *)part)->lights;
            if (light_count != 0) {
                unsigned char *light_records_end = light_record + light_count * 20;
                struct PolyGT4 *prim = COURSE_MEMBER(primitive);
                int sin_val = sines[256];
                int cos_val = sines[1280];
                unsigned char *biased_light_ot_base = COURSE_MEMBER(view.ordering_table) - 32;
                int zero = 0;


                GTE_SET_DQB(zero);

                do {
                    int u_left = 128;
                    int depth_shift = COURSE_MEMBER(object_depth_shift);
                    /* kept: Volatile light-record load preserves register allocation and load order before the GTE transform. */
                    unsigned int packed_light_xy = PSX_VOLATILE_U32(light_record);
                    unsigned int packed_light_z_scale = ((struct CourseLightRecord *)light_record)->z_and_scale;
                    unsigned int light_color = ((struct CourseLightRecord *)light_record)->color;
                    int projection_flags_or_scale_shift;
                    int light_depth_index;

                    GTE_SET_DQA_V0_RTPS_N1_NR((int)packed_light_z_scale >> 16, packed_light_xy, packed_light_z_scale);
                    GTE_GET_FLAG(projection_flags_or_scale_shift);
                    GTE_GET_SZ3(light_depth_index);

                    if (projection_flags_or_scale_shift >= 0) {
                        int projected_light_scale;
                        unsigned int packed_screen_xy;
                        int screen_center_x;
                        int screen_center_y;
                        unsigned int light_center_color, light_edge_color, light_corner_color;
                        int scaled_light_sine, scaled_light_cosine;
                        int half_sine_extent, full_sine_extent, half_cosine_extent, full_cosine_extent;
                        int light_horizontal_edge_x, light_left_edge_y;
                        int light_lower_edge_y;
                        int light_left_edge_x, light_right_edge_x, light_right_edge_y;
                        int light_left_corner_x, light_right_corner_x;
                        int light_lower_left_corner_y, light_lower_right_corner_y;
                        unsigned char *ot_ptr;

                        GTE_GET_MAC0(projected_light_scale);
                        GTE_GET_SXY2(packed_screen_xy);

                        light_depth_index <<= depth_shift;
                        light_depth_index >>= 13;
                        screen_center_x = (short)packed_screen_xy;
                        screen_center_y = (int)packed_screen_xy >> 16;
                        if (light_depth_index >= 4096)
                            light_depth_index = 4095;

                        projection_flags_or_scale_shift = depth_shift - 10;
                        ot_ptr = biased_light_ot_base + (light_depth_index << 2);

                        if (projection_flags_or_scale_shift >= 0)
                            projected_light_scale >>= projection_flags_or_scale_shift;
                        else
                            projected_light_scale <<= -projection_flags_or_scale_shift;
                        projected_light_scale >>= 15;

                        light_center_color = (light_color & 0x00fefefe) >> 1;
                        light_edge_color = (light_center_color & 0x00fcfcfc) >> 2;
                        light_corner_color = (light_edge_color & 0x00f8f8f8) >> 3;
                        scaled_light_sine = sin_val * projected_light_scale;
                        light_center_color |= 0x3e000000;
                        light_edge_color |= 0x3e000000;
                        light_corner_color |= 0x3e000000;
                        scaled_light_cosine = cos_val * projected_light_scale;

                        prim[0].x2 = screen_center_x;
                        prim[1].x2 = screen_center_x;
                        prim[2].x2 = screen_center_x;
                        prim[3].x2 = screen_center_x;
                        prim[0].y2 = screen_center_y;
                        prim[1].y2 = screen_center_y;
                        prim[2].y2 = screen_center_y;
                        prim[3].y2 = screen_center_y;

                        half_sine_extent = scaled_light_sine >> 13;
                        full_sine_extent = scaled_light_sine >> 12;
                        light_horizontal_edge_x = screen_center_x - half_sine_extent;
                        prim[0].x0 = light_horizontal_edge_x;
                        prim[1].x0 = light_horizontal_edge_x;

                        half_cosine_extent = scaled_light_cosine >> 13;
                        full_cosine_extent = scaled_light_cosine >> 12;
                        light_left_edge_x = screen_center_x - half_cosine_extent;
                        light_right_edge_x = light_left_edge_x + full_cosine_extent;
                        light_left_corner_x = light_left_edge_x - half_sine_extent;
                        light_right_corner_x = light_right_edge_x - half_sine_extent;
                        prim[0].x1 = light_left_corner_x;
                        light_left_corner_x += full_sine_extent;
                        prim[1].x1 = light_right_corner_x;
                        light_right_corner_x += full_sine_extent;
                        prim[0].x3 = light_left_edge_x;
                        prim[1].x3 = light_right_edge_x;
                        prim[2].x1 = light_left_corner_x;
                        prim[2].x3 = light_left_edge_x;
                        prim[3].x1 = light_right_corner_x;
                        prim[3].x3 = light_right_edge_x;
                        light_horizontal_edge_x += full_sine_extent;
                        prim[2].x0 = light_horizontal_edge_x;
                        prim[3].x0 = light_horizontal_edge_x;

                        light_lower_edge_y = screen_center_y + half_cosine_extent;
                        light_left_edge_y = screen_center_y - half_sine_extent;
                        light_lower_left_corner_y = light_left_edge_y + half_cosine_extent;
                        light_right_edge_y = light_left_edge_y + full_sine_extent;
                        light_lower_right_corner_y = light_right_edge_y + half_cosine_extent;
                        prim[0].y0 = light_lower_edge_y;
                        prim[1].y0 = light_lower_edge_y;
                        prim[0].y1 = light_lower_left_corner_y;
                        prim[1].y1 = light_lower_right_corner_y;
                        prim[0].y3 = light_left_edge_y;
                        prim[1].y3 = light_right_edge_y;
                        prim[2].y0 = light_lower_edge_y - full_cosine_extent;
                        prim[2].y1 = light_lower_left_corner_y - full_cosine_extent;
                        prim[2].y3 = light_left_edge_y;
                        prim[3].y0 = light_lower_edge_y - full_cosine_extent;
                        prim[3].y1 = light_lower_right_corner_y - full_cosine_extent;
                        prim[3].y3 = light_right_edge_y;

                        /* Quad 0 */
                        prim->tag = 0x0c000000;
                        prim->rgb0 = light_edge_color;
                        prim->rgb1 = light_corner_color;
                        prim->rgb2 = light_center_color;
                        prim->rgb3 = light_edge_color;
                        prim->clut = 0x7f57;
                        prim->tpage = 41;
                        prim->u0 = 160; prim->v0 = 64;
                        prim->u1 = u_left; prim->v1 = 64;
                        prim->u2 = 160; prim->v2 = 96;
                        prim->u3 = u_left; prim->v3 = 96;
                        PSX_OT_LINK_BYTES(ot_ptr, prim);
                        prim++;

                        /* Quad 1 */
                        prim->tag = 0x0c000000;
                        prim->rgb0 = light_edge_color;
                        prim->rgb1 = light_corner_color;
                        prim->rgb2 = light_center_color;
                        prim->rgb3 = light_edge_color;
                        prim->clut = 0x7f57;
                        prim->tpage = 41;
                        prim->u0 = 160; prim->v0 = 64;
                        prim->u1 = 191; prim->v1 = 64;
                        prim->u2 = 160; prim->v2 = 96;
                        prim->u3 = 191; prim->v3 = 96;
                        PSX_OT_LINK_BYTES(ot_ptr, prim);
                        prim++;

                        /* Quad 2 */
                        prim->tag = 0x0c000000;
                        prim->rgb0 = light_edge_color;
                        prim->rgb1 = light_corner_color;
                        prim->rgb2 = light_center_color;
                        prim->rgb3 = light_edge_color;
                        prim->clut = 0x7f57;
                        prim->tpage = 41;
                        prim->u0 = 160; prim->v0 = 127;
                        prim->u1 = u_left; prim->v1 = 127;
                        prim->u2 = 160; prim->v2 = 96;
                        prim->u3 = u_left; prim->v3 = 96;
                        PSX_OT_LINK_BYTES(ot_ptr, prim);
                        prim++;

                        /* Quad 3 */
                        prim->tag = 0x0c000000;
                        prim->rgb0 = light_edge_color;
                        prim->rgb1 = light_corner_color;
                        prim->rgb2 = light_center_color;
                        prim->rgb3 = light_edge_color;
                        prim->clut = 0x7f57;
                        prim->tpage = 41;
                        prim->u0 = 160; prim->v0 = 127;
                        prim->u1 = 191; prim->v1 = 127;
                        prim->u2 = 160; prim->v2 = 96;
                        prim->u3 = 191; prim->v3 = 96;
                        PSX_OT_LINK_BYTES(ot_ptr, prim);
                        prim++;
                    }
                    light_record += 20;
                } while (light_record != light_records_end);

                COURSE_MEMBER(primitive) = prim;
            }
        }

        if (((clip_flags >> 16) & 0x3f) == 0)
            race_render_unclipped_object_part(part);
        else
            race_render_clipped_object_part(part);

        {
            unsigned int *next_primitive = COURSE_MEMBER(primitive);
            g_prim_buf_ptr = (unsigned long *)next_primitive;
        }
    }
}

void race_render_visible_course_objects(unsigned int view_context, unsigned int course_context, unsigned int visible_group_mask)
{
    int group_index = 0;
    unsigned int group_cursor = course_context;

    do {
        if ((visible_group_mask & 1) != 0) {
            race_render_course_object_list(view_context, ((struct CourseContextHeader *)group_cursor)->object_lists[0]);
        }
        group_cursor += 4;
        group_index += 1;
        visible_group_mask >>= 1;
    } while (group_index < 32);
    race_render_course_object_list(view_context, ((struct CourseContextHeader *)course_context)->object_lists[group_index]);
}

void race_relocate_course_offsets(struct Offsets *course_offsets, int load_base)
{
    int slot_index = 0;
    int *offset_slot;

    course_offsets->base += load_base;
loop:
    if (slot_index < 8) {
        offset_slot = (int *)(slot_index * 4 + (int)course_offsets);
        offset_slot++;
        *offset_slot += load_base;
        slot_index++;
        goto loop;
    }
    course_offsets->a += load_base;
    course_offsets->b += load_base;
}


struct SectorNode {
    struct SectorNode *next;
    unsigned char *sector;
    unsigned int view_distance;
    unsigned short visibility_mode;
    unsigned short clip_class;
};

struct RaceOffset;
struct BBox;
static void race_swap_matrix_yz_columns(short *matrix);
static void race_reset_gte_translation_and_far_color(struct CourseRenderScratch *render_scratch);
static unsigned int race_classify_bbox_clip(struct RaceOffset *view_scratch, struct BBox *box);
static unsigned int race_approx_offset_distance(const struct RaceOffset *view_offset, const int *position);

/* Projects course point-light sprites through GTE RTPS, scales each glow quad
 * by projected depth, and links translucent primitives into the ordering table. */
static inline void render_lights_inline(unsigned char *part)
{
    unsigned short light_count = ((struct CoursePartGeometry *)part)->light_count;
    unsigned char *light_record = (unsigned char *)((struct CoursePartGeometry *)part)->lights;
    if (light_count != 0) {
        unsigned char *light_records_end = light_record + light_count * 20;
        struct PolyGT4 *prim = COURSE_MEMBER(primitive);
        unsigned char *biased_light_ot_base = COURSE_MEMBER(view.ordering_table) - 32;
        int sin_val = gt_sin_tbl[256];
        int cos_val = gt_sin_tbl[1280];
        int zero = 0;

        GTE_SET_DQB(zero);

        do {
            unsigned int packed_light_xy = ((struct CourseLightRecord *)light_record)->xy;
            unsigned int packed_light_z_scale = ((struct CourseLightRecord *)light_record)->z_and_scale;
            unsigned int light_color = ((struct CourseLightRecord *)light_record)->color;
            unsigned short depth_shift = COURSE_MEMBER(sector_depth_shift);
            int projection_flags;
            int projected_depth;

            GTE_SET_DQA((int)packed_light_z_scale >> 16);
            GTE_SET_VXY0(packed_light_xy);
            GTE_SET_VZ0(packed_light_z_scale);
            GTE_RTPS_N1();
            GTE_GET_FLAG(projection_flags);
            GTE_GET_SZ3(projected_depth);

            if (projection_flags >= 0) {
                int projected_light_scale;
                unsigned int packed_screen_xy;
                int light_depth_index;
                short screen_center_x;
                int screen_center_y;
                unsigned int light_center_color, light_edge_color, light_corner_color;
                int scaled_light_sine, scaled_light_cosine;
                int half_sine_extent, full_sine_extent, half_cosine_extent, full_cosine_extent;
                int light_horizontal_edge_x, light_left_edge_y;
                int light_lower_edge_y;
                int light_left_edge_x, light_right_edge_x, light_right_edge_y;
                int light_lower_left_corner_x, light_lower_right_corner_x;
                int light_lower_left_corner_y, light_lower_right_corner_y;
                unsigned char *ot_ptr;

                GTE_GET_MAC0(projected_light_scale);
                GTE_GET_SXY2(packed_screen_xy);

                light_depth_index = projected_depth >> (depth_shift + 3);
                screen_center_x = (short)packed_screen_xy;
                screen_center_y = (int)packed_screen_xy >> 16;
                if (light_depth_index >= 4096)
                    light_depth_index = 4095;

                projected_light_scale = (projected_light_scale << depth_shift) >> 15;
                light_center_color = (light_color & 0x00fefefe) >> 1;
                light_edge_color = (light_center_color & 0x00fcfcfc) >> 2;
                light_corner_color = (light_edge_color & 0x00f8f8f8) >> 3;
                scaled_light_sine = sin_val * projected_light_scale;
                light_center_color |= 0x3e000000;
                light_edge_color |= 0x3e000000;
                light_corner_color |= 0x3e000000;
                scaled_light_cosine = cos_val * projected_light_scale;

                prim[0].x2 = screen_center_x;
                prim[1].x2 = screen_center_x;
                prim[2].x2 = screen_center_x;
                prim[3].x2 = screen_center_x;
                prim[0].y2 = screen_center_y;
                prim[1].y2 = screen_center_y;
                prim[2].y2 = screen_center_y;
                prim[3].y2 = screen_center_y;

                half_sine_extent = scaled_light_sine >> 13;
                full_sine_extent = scaled_light_sine >> 12;
                light_horizontal_edge_x = screen_center_x - half_sine_extent;
                prim[0].x0 = light_horizontal_edge_x;
                prim[1].x0 = light_horizontal_edge_x;
                prim[2].x0 = light_horizontal_edge_x + full_sine_extent;
                prim[3].x0 = light_horizontal_edge_x + full_sine_extent;

                half_cosine_extent = scaled_light_cosine >> 13;
                full_cosine_extent = scaled_light_cosine >> 12;
                light_left_edge_x = screen_center_x - half_cosine_extent;
                light_lower_left_corner_x = light_left_edge_x - half_sine_extent;
                light_right_edge_x = light_left_edge_x + full_cosine_extent;
                light_lower_right_corner_x = light_right_edge_x - half_sine_extent;
                prim[0].x1 = light_lower_left_corner_x;
                prim[1].x1 = light_lower_right_corner_x;
                prim[3].x1 = light_lower_right_corner_x + full_sine_extent;

                light_lower_edge_y = screen_center_y + half_cosine_extent;
                light_left_edge_y = screen_center_y - half_sine_extent;
                light_lower_left_corner_y = light_left_edge_y + half_cosine_extent;
                light_right_edge_y = light_left_edge_y + full_sine_extent;
                light_lower_right_corner_y = light_right_edge_y + half_cosine_extent;

                prim[0].y0 = light_lower_edge_y;
                prim[1].y0 = light_lower_edge_y;
                prim[0].y1 = light_lower_left_corner_y;
                prim[1].y1 = light_lower_right_corner_y;

                prim[0].x3 = light_left_edge_x;
                prim[1].x3 = light_right_edge_x;
                prim[2].x1 = light_lower_left_corner_x + full_sine_extent;
                prim[2].x3 = light_left_edge_x;
                prim[3].x3 = light_right_edge_x;

                prim[0].y3 = light_left_edge_y;
                prim[1].y3 = light_right_edge_y;
                prim[2].y0 = light_lower_edge_y - full_cosine_extent;
                prim[2].y1 = light_lower_left_corner_y - full_cosine_extent;
                prim[2].y3 = light_left_edge_y;
                prim[3].y0 = light_lower_edge_y - full_cosine_extent;
                prim[3].y1 = light_lower_right_corner_y - full_cosine_extent;
                prim[3].y3 = light_right_edge_y;

                ot_ptr = biased_light_ot_base + (light_depth_index << 2);

                /* Quad 0 */
                prim->tag = 0x0c000000;
                prim->rgb0 = light_edge_color;
                prim->rgb1 = light_corner_color;
                prim->rgb2 = light_center_color;
                prim->rgb3 = light_edge_color;
                prim->clut = 0x7f57;
                prim->tpage = 41;
                prim->u0 = 160; prim->v0 = 64;
                prim->u1 = 128; prim->v1 = 64;
                prim->u2 = 160; prim->v2 = 96;
                prim->u3 = 128; prim->v3 = 96;
                ADD_PRIM24(ot_ptr, prim);
                prim++;

                /* Quad 1 */
                prim->tag = 0x0c000000;
                prim->rgb0 = light_edge_color;
                prim->rgb1 = light_corner_color;
                prim->rgb2 = light_center_color;
                prim->rgb3 = light_edge_color;
                prim->clut = 0x7f57;
                prim->tpage = 41;
                prim->u0 = 160; prim->v0 = 64;
                prim->u1 = 191; prim->v1 = 64;
                prim->u2 = 160; prim->v2 = 96;
                prim->u3 = 191; prim->v3 = 96;
                ADD_PRIM24(ot_ptr, prim);
                prim++;

                /* Quad 2 */
                prim->tag = 0x0c000000;
                prim->rgb0 = light_edge_color;
                prim->rgb1 = light_corner_color;
                prim->rgb2 = light_center_color;
                prim->rgb3 = light_edge_color;
                prim->clut = 0x7f57;
                prim->tpage = 41;
                prim->u0 = 160; prim->v0 = 127;
                prim->u1 = 128; prim->v1 = 127;
                prim->u2 = 160; prim->v2 = 96;
                prim->u3 = 128; prim->v3 = 96;
                ADD_PRIM24(ot_ptr, prim);
                prim++;

                /* Quad 3 */
                prim->tag = 0x0c000000;
                prim->rgb0 = light_edge_color;
                prim->rgb1 = light_corner_color;
                prim->rgb2 = light_center_color;
                prim->rgb3 = light_edge_color;
                prim->clut = 0x7f57;
                prim->tpage = 41;
                prim->u0 = 160; prim->v0 = 127;
                prim->u1 = 191; prim->v1 = 127;
                prim->u2 = 160; prim->v2 = 96;
                prim->u3 = 191; prim->v3 = 96;
                ADD_PRIM24(ot_ptr, prim);
                prim++;
            }
            light_record += 20;
        } while (light_record != light_records_end);

        COURSE_MEMBER(primitive) = prim;
    }
}

/* Frustum-culls course track sectors via bounding boxes, switches GTE matrices
 * per sector, and submits track meshes, tree billboards, and point lights. */
unsigned int race_render_course_sectors(unsigned int view_context, unsigned int course_context, unsigned int use_alternate_geometry)
{
    struct SectorNode sector_nodes[256];
    volatile unsigned short yaw_info[4];
    unsigned int visible_group_mask;
    unsigned int current_clip_class;
    unsigned char *sector_part;
    unsigned char *course;
    unsigned short *sector_visibility_list;
    int visibility_entry_count;
    int visibility_index;
    struct SectorNode *candidate_node;
    struct SectorNode *current_node;
    struct SectorNode *nearest_sector_node;

#define LINK_LIGHT_PRIM(ot_p, pr) PSX_OT_LINK_BYTES_V(ot_p, pr)

#define RENDER_LIGHTS_LOCAL(geom, count) { \
    struct CourseLightRecord *p = (geom)->lights; \
    count = (geom)->light_count; \
    if (count != 0) { \
        struct CourseLightRecord *end = p + count; \
        struct PolyGT4 *prim = COURSE_MEMBER(primitive); \
        int sin_val = gt_sin_tbl[256]; \
        int cos_val = gt_sin_tbl[1280]; \
        unsigned char *ot = COURSE_MEMBER(view.ordering_table) - 32; \
        int zero = 0; \
        GTE_SET_DQB(zero); \
        do { \
            int u_left = 128; \
            int u_mid = 160; \
            int v_top = 64; \
            int v_mid = 96; \
            int u_right = 191; \
            int v_bot = 127; \
            unsigned int zw = p->z_and_scale; \
            unsigned int zshift = COURSE_MEMBER(sector_depth_shift); \
            unsigned int xy = PSX_VOLATILE_U32(p); \
            unsigned int col = p->color; \
            int sector_visibility_mode; \
            int otz; \
            GTE_SET_DQA_V0_RTPS_N1_NR((int)zw >> 16, xy, zw); \
            GTE_GET_FLAG_SZ3(sector_visibility_mode, otz); \
            if (sector_visibility_mode >= 0) { \
                int h_scale; \
                unsigned int sxy; \
                int sx; \
                int sy; \
                unsigned int c1, c2, c3; \
                int dx_m, dy_m; \
                int dx_h, dx_f, dy_h, dy_f; \
                int x_m, y_m; \
                int y_t; \
                int x_ml, x_mr, y_mb; \
                int x_ll, x_lr; \
                int y_tl, y_bl; \
                unsigned char *ot_ptr; \
                GTE_GET_MAC0(h_scale); \
                GTE_GET_SXY2(sxy); \
                otz = otz >> (zshift + 3); \
                sx = (short)sxy; \
                sy = (int)sxy >> 16; \
                if (otz >= 4096) \
                    otz = 4095; \
                h_scale <<= zshift; \
                h_scale >>= 15; \
                c1 = (col & 0x00fefefe) >> 1; \
                c2 = (c1 & 0x00fcfcfc) >> 2; \
                c3 = (c2 & 0x00f8f8f8) >> 3; \
                dx_m = sin_val * h_scale; \
                c1 |= 0x3e000000; \
                c2 |= 0x3e000000; \
                c3 |= 0x3e000000; \
                dy_m = cos_val * h_scale; \
                prim[0].x2 = sx; \
                prim[1].x2 = sx; \
                prim[2].x2 = sx; \
                prim[3].x2 = sx; \
                prim[0].y2 = sy; \
                prim[1].y2 = sy; \
                prim[2].y2 = sy; \
                prim[3].y2 = sy; \
                dx_h = dx_m >> 13; \
                dx_f = dx_m >> 12; \
                x_m = sx - dx_h; \
                prim[0].x0 = x_m; \
                prim[1].x0 = x_m; \
                dy_h = dy_m >> 13; \
                dy_f = dy_m >> 12; \
                x_ml = sx - dy_h; \
                x_mr = x_ml + dy_f; \
                x_ll = x_ml - dx_h; \
                x_lr = x_mr - dx_h; \
                prim[0].x1 = x_ll; \
                x_ll += dx_f; \
                prim[1].x1 = x_lr; \
                x_lr += dx_f; \
                prim[0].x3 = x_ml; \
                prim[1].x3 = x_mr; \
                prim[2].x1 = x_ll; \
                prim[2].x3 = x_ml; \
                prim[3].x1 = x_lr; \
                prim[3].x3 = x_mr; \
                x_m += dx_f; \
                prim[2].x0 = x_m; \
                prim[3].x0 = x_m; \
                y_t = sy + dy_h; \
                y_m = sy - dx_h; \
                y_tl = y_m + dy_h; \
                y_mb = y_m + dx_f; \
                y_bl = y_mb + dy_h; \
                prim[0].y0 = y_t; \
                prim[1].y0 = y_t; \
                prim[0].y1 = y_tl; \
                prim[1].y1 = y_bl; \
                prim[0].y3 = y_m; \
                prim[1].y3 = y_mb; \
                prim[2].y0 = y_t - dy_f; \
                prim[2].y1 = y_tl - dy_f; \
                prim[2].y3 = y_m; \
                prim[3].y0 = y_t - dy_f; \
                prim[3].y1 = y_bl - dy_f; \
                prim[3].y3 = y_mb; \
                ot_ptr = ot + (otz << 2); \
                prim->tag = 0x0c000000; \
                prim->rgb0 = c2; \
                prim->rgb1 = c3; \
                prim->rgb2 = c1; \
                prim->rgb3 = c2; \
                prim->clut = 0x7f57; \
                prim->tpage = 41; \
                prim->u0 = u_mid; prim->v0 = v_top; \
                prim->u1 = u_left; prim->v1 = v_top; \
                prim->u2 = u_mid; prim->v2 = v_mid; \
                prim->u3 = u_left; prim->v3 = v_mid; \
                LINK_LIGHT_PRIM(ot_ptr, prim); \
                prim++; \
                prim->tag = 0x0c000000; \
                prim->rgb0 = c2; \
                prim->rgb1 = c3; \
                prim->rgb2 = c1; \
                prim->rgb3 = c2; \
                prim->clut = 0x7f57; \
                prim->tpage = 41; \
                prim->u0 = u_mid; prim->v0 = v_top; \
                prim->u1 = u_right; prim->v1 = v_top; \
                prim->u2 = u_mid; prim->v2 = v_mid; \
                prim->u3 = u_right; prim->v3 = v_mid; \
                LINK_LIGHT_PRIM(ot_ptr, prim); \
                prim++; \
                prim->tag = 0x0c000000; \
                prim->rgb0 = c2; \
                prim->rgb1 = c3; \
                prim->rgb2 = c1; \
                prim->rgb3 = c2; \
                prim->clut = 0x7f57; \
                prim->tpage = 41; \
                prim->u0 = u_mid; prim->v0 = v_bot; \
                prim->u1 = u_left; prim->v1 = v_bot; \
                prim->u2 = u_mid; prim->v2 = v_mid; \
                prim->u3 = u_left; prim->v3 = v_mid; \
                LINK_LIGHT_PRIM(ot_ptr, prim); \
                prim++; \
                prim->tag = 0x0c000000; \
                prim->rgb0 = c2; \
                prim->rgb1 = c3; \
                prim->rgb2 = c1; \
                prim->rgb3 = c2; \
                prim->clut = 0x7f57; \
                prim->tpage = 41; \
                prim->u0 = u_mid; prim->v0 = v_bot; \
                prim->u1 = u_right; prim->v1 = v_bot; \
                prim->u2 = u_mid; prim->v2 = v_mid; \
                prim->u3 = u_right; prim->v3 = v_mid; \
                LINK_LIGHT_PRIM(ot_ptr, prim); \
                prim++; \
            } \
            p++; \
        } while (p != end); \
        COURSE_MEMBER(primitive) = prim; \
    } \
}

#define SET_TREE_XZ(dst, x, z, vx, vz) do { \
    x = (vx); \
    z = (vz); \
    (dst)[0] = x; \
    (dst)[1] = z; \
} while (0)

#define LOAD_TREE_VERTICES(spad, src, pos, tree_y_texture_or_depth2, pz, dx, dz) do { \
    unsigned int wh, width; \
    int ytop; \
    unsigned int x, z; \
    wh = (src)->dimensions; \
    (pos) = (src)->pos_xy; \
    (tree_y_texture_or_depth2) = (src)->y_and_texture; \
    width = wh & 0xffff; \
    wh >>= 16; \
    GTE_SET_IR1(width); \
    GTE_LLIR(); \
    (pz) = (int)(pos) >> 16; \
    ytop = (tree_y_texture_or_depth2) + wh; \
    GTE_SET_VZ0_VZ12_NR(tree_y_texture_or_depth2, ytop); \
    GTE_GET_IR1(dx); \
    GTE_GET_IR2(dz); \
    SET_TREE_XZ(spad->object.corners[0], x, z, (pos) - (dx), (pz) + (dz)); \
    SET_TREE_XZ(spad->object.corners[1], x, z, (pos) + (dx), (pz) - (dz)); \
    GTE_LOAD_VXY0_OFF(spad, 156); \
    GTE_LOAD_VXY1_OFF(spad, 156); \
    GTE_LOAD_VXY2_OFF(spad, 164); \
} while (0)

#define PROJECT_TREE(spad, tree_texture_entry, base, tree_y_texture_or_depth2) do { \
    (base) = (spad)->tree_textures; \
    (tree_texture_entry) = (tree_y_texture_or_depth2) >> 16; \
    GTE_RTPT_B(); \
    (tree_texture_entry) = (base) + ((tree_texture_entry) << 5); \
} while (0)

    course = (unsigned char *)((struct CourseContextHeader *)course_context)->course;
    COURSE_MEMBER(view) = ((struct CourseViewContext *)view_context)->scratch;
    race_swap_matrix_yz_columns(COURSE_MEMBER(view.rotation));
    COURSE_MEMBER(tree_textures) = ((struct CourseDataHeader *)course)->tree_textures;
    race_reset_gte_translation_and_far_color(COURSE_SCRATCH);

    if (use_alternate_geometry == 0) {
        COURSE_MEMBER(near_limit) = 1152;
        COURSE_MEMBER(far_limit) = 2048;
    } else {
        COURSE_MEMBER(near_limit) = 288;
        COURSE_MEMBER(far_limit) = 512;
    }

    matrix_to_rot((short *)yaw_info, (struct CameraMatrix *)((struct CourseViewContext *)view_context)->camera_matrix);
    visible_group_mask = 0;
    nearest_sector_node = 0;
    visibility_index = 0;
    COURSE_MEMBER(yaw_sine).value = gt_sin_tbl[yaw_info[0] & 4095] >> 1;
    COURSE_MEMBER(yaw_cosine).value = gt_sin_tbl[(yaw_info[0] & 4095) + 1024] >> 1;

    sector_visibility_list = ((struct CourseDataHeader *)course)->sectors[((struct CourseViewContext *)view_context)->current_sector_index]->visibility_list;
    visibility_entry_count = sector_visibility_list[0];
    for (;; visibility_index++) {
        unsigned int visibility_entry;
        unsigned char *sector;
        unsigned int sector_distance;
        unsigned int sector_clip_class;

        if (visibility_index >= visibility_entry_count)
            break;
        visibility_entry = sector_visibility_list[visibility_index + 1];
        candidate_node = &sector_nodes[visibility_index];
        candidate_node->next = 0;
        sector = (unsigned char *)((struct CourseDataHeader *)course)->sectors[visibility_entry & 0x3fff];
        visibility_entry >>= 14;
        candidate_node->sector = sector;
        sector_distance = race_approx_offset_distance(PSX_SCRATCH(const struct RaceOffset), ((struct CourseSectorHeader *)sector)->center_pos);
        candidate_node->view_distance = sector_distance;
        candidate_node->visibility_mode = visibility_entry;

        if (use_alternate_geometry == 0 || sector_distance <= 0x63ffff) {
            visible_group_mask |= ((struct CourseSectorHeader *)candidate_node->sector)->visible_group_mask;
            sector_clip_class = race_classify_bbox_clip(PSX_SCRATCH(struct RaceOffset),
                                 (struct BBox *)(use_alternate_geometry == 0 ? ((struct CourseSectorHeader *)candidate_node->sector)->main_bbox_words : ((struct CourseSectorHeader *)candidate_node->sector)->alt_bbox_words));
            if (sector_clip_class != 2) {
                struct SectorNode *previous_node;
                candidate_node->clip_class = sector_clip_class;
                previous_node = 0;
                current_node = nearest_sector_node;
                while (current_node != 0) {
                    if (candidate_node->view_distance < current_node->view_distance)
                        break;
                    previous_node = current_node;
                    current_node = current_node->next;
                }
                if (previous_node == 0)
                    nearest_sector_node = candidate_node;
                else
                    previous_node->next = candidate_node;
                candidate_node->next = current_node;
            }
        }
    }

    COURSE_MEMBER(primitive) = g_prim_buf_ptr;
    COURSE_MEMBER(primitive_limit) = g_prim_buf_end - 2048;

    current_node = nearest_sector_node;
    for (;;) {
        unsigned char *sector;
        unsigned int sector_part_address_or_light_count;
        unsigned int sector_visibility_mode;

        unsigned char *options = g_race_render_options;
        if (current_node == 0)
            break;
        sector = current_node->sector;
        sector_visibility_mode = current_node->visibility_mode;
        current_clip_class = current_node->clip_class;
        race_setup_sector_gte_transform(sector, COURSE_SCRATCH);
        sector_part_address_or_light_count = (unsigned int)(use_alternate_geometry == 0 ? sector + 164 : ((struct CourseSectorHeader *)sector)->alt_part);

        sector_part = (unsigned char *)sector_part_address_or_light_count;
        if (options[24] != 0 || sector_visibility_mode < 3) {
            unsigned int light_count;
            unsigned short tree_count = ((struct CoursePartGeometry *)sector_part)->tree_count;
            unsigned char *tree_record = ((struct CoursePartGeometry *)sector_part)->trees;
            struct CourseRenderScratch *spad = COURSE_SCRATCH;
            if (tree_count != 0) {
                unsigned int tree_record_bytes_or_yaw_sine = tree_count << 4;
                unsigned int tree_billboard_word;
                unsigned char *tree_records_end = tree_record + tree_record_bytes_or_yaw_sine;
                unsigned int packed_yaw_sine;
                unsigned char *prim = spad->primitive;

                tree_record_bytes_or_yaw_sine = (unsigned short)spad->yaw_sine.value;
                packed_yaw_sine = tree_record_bytes_or_yaw_sine << 16;
                tree_billboard_word = (unsigned short)spad->yaw_cosine.value;
                GTE_SET_LIGHT_WORD(0, tree_billboard_word);
                GTE_SET_LIGHT_WORD(1, packed_yaw_sine);
                GTE_SET_LIGHT_WORD(2, 0);
                GTE_SET_LIGHT_WORD(3, 0);
                GTE_SET_LIGHT_WORD(4, 0);

                do {
                    unsigned int tree_y_texture_or_depth2;
                    unsigned int tree_texture_entry;
                    unsigned int tree_half_width_x_or_projection_flags, tree_uv_pair_or_clip_flags, tree_packed_xz_or_ot_base;
                    int tree_tag_or_fourth_vertex_flags;
                    int tree_depth1_or_ot_index, tree_depth2, tree_z_or_depth3, tree_depth4;

                    LOAD_TREE_VERTICES(spad, (struct SectorTreeBillboardRecord *)tree_record, tree_packed_xz_or_ot_base, tree_y_texture_or_depth2, tree_z_or_depth3, tree_half_width_x_or_projection_flags, tree_depth1_or_ot_index);
                    PROJECT_TREE(spad, tree_texture_entry, tree_billboard_word, tree_y_texture_or_depth2);
                    tree_billboard_word = ((struct TreeTextureEntry *)tree_texture_entry)->uv0_clut;
                    tree_half_width_x_or_projection_flags = ((struct TreeTextureEntry *)tree_texture_entry)->uv1_tpage;
                    tree_uv_pair_or_clip_flags = ((struct TreeTextureEntry *)tree_texture_entry)->uv23_pair;
                    ((struct BillboardQuadPacket *)prim)->uv0_clut = tree_billboard_word;
                    ((struct BillboardQuadPacket *)prim)->uv1_tpage = tree_half_width_x_or_projection_flags;
                    ((struct BillboardQuadPacket *)prim)->uv2 = tree_uv_pair_or_clip_flags;
                    PSX_SWL_MEM(tree_uv_pair_or_clip_flags, prim[37]);

                    GTE_GET_FLAG(tree_half_width_x_or_projection_flags);
                    GTE_GET_SZ1(tree_depth1_or_ot_index);
                    GTE_GET_SZ2(tree_y_texture_or_depth2);
                    tree_depth2 = tree_y_texture_or_depth2;
                    GTE_GET_SZ3(tree_z_or_depth3);
                    GTE_LOAD_VXY0_STORE_SXY01_RTPS_NR(((struct BillboardQuadPacket *)prim)->xy2, ((struct BillboardQuadPacket *)prim)->xy0, spad, 164);

                    tree_packed_xz_or_ot_base = (unsigned int)spad->view.ordering_table;
                    tree_billboard_word = ((struct SectorTreeBillboardRecord *)tree_record)->color_code;
                    tree_tag_or_fourth_vertex_flags = 0x09000000;
                    ((struct BillboardQuadPacket *)prim)->tag = tree_tag_or_fourth_vertex_flags;
                    ((struct BillboardQuadPacket *)prim)->color_code = tree_billboard_word;
                    GTE_GET_FLAG(tree_tag_or_fourth_vertex_flags);
                    GTE_STORE_SXY1_NV(((struct BillboardQuadPacket *)prim)->xy1);
                    tree_uv_pair_or_clip_flags = tree_half_width_x_or_projection_flags | tree_tag_or_fourth_vertex_flags;
                    GTE_STORE_SXY2_NV(((struct BillboardQuadPacket *)prim)->xy3);

                    if ((int)tree_uv_pair_or_clip_flags >= 0) {
                        int tree_depth_shift;
                        unsigned char *ot_ptr;
                        GTE_GET_SZ3(tree_depth4);
                        tree_depth_shift = spad->sector_depth_shift;
                        tree_depth1_or_ot_index = (tree_depth1_or_ot_index + tree_depth2 + tree_z_or_depth3 + tree_depth4) >> (tree_depth_shift + 5);
                        if (tree_depth1_or_ot_index >= 4096)
                            tree_depth1_or_ot_index = 4095;
                        ot_ptr = (unsigned char *)tree_packed_xz_or_ot_base + (tree_depth1_or_ot_index << 2);
                        ADD_PRIM24(ot_ptr, prim);
                        prim += 40;
                    }
                    tree_record += 16;
                } while (tree_record != tree_records_end);

                race_finish_tree_batch(spad, prim);
            }

            RENDER_LIGHTS_LOCAL((struct CoursePartGeometry *)sector_part, light_count);
            if (current_clip_class == 0)
                race_render_unclipped_sector_part(sector_part);
            else
                race_render_clipped_sector_part(sector_part);
        } else {
            RENDER_LIGHTS_LOCAL((struct CoursePartGeometry *)sector_part, sector_part_address_or_light_count);
        }
        current_node = current_node->next;
    }

    g_prim_buf_ptr = COURSE_MEMBER(primitive);
    return visible_group_mask;
#undef PROJECT_TREE
#undef LOAD_TREE_VERTICES
#undef SET_TREE_XZ
#undef RENDER_LIGHTS_LOCAL
#undef LINK_LIGHT_PRIM
}

static void race_swap_matrix_yz_columns(short *matrix)
{
    int z, x, y;

    x = matrix[0];
    y = matrix[1];
    z = matrix[2];
    matrix[0] = x;
    matrix[2] = y;
    matrix[1] = z;

    x = matrix[3];
    y = matrix[4];
    z = matrix[5];
    matrix[3] = x;
    matrix[5] = y;
    matrix[4] = z;

    x = matrix[6];
    y = matrix[7];
    z = matrix[8];
    matrix[6] = x;
    matrix[7] = z;
    matrix[8] = y;
}

static void race_reset_gte_translation_and_far_color(struct CourseRenderScratch *render_scratch)
{
    matrix_set_translation_xyz(render_scratch, 0, 0, 0);
    /* GTE: clear the translation vector (TRX, TRY, TRZ) */
    GTE_ZERO_TRX();
    GTE_ZERO_TRY();
    GTE_ZERO_TRZ();
    /* GTE: clear the far colour (RFC, BFC, GFC) */
    GTE_ZERO_RFC();
    GTE_ZERO_BFC();
    GTE_ZERO_GFC();
}

struct RaceOffset { unsigned char view_transform_state[32]; int x, y, z; };
struct CourseClipVertex {
    short x;
    short z;
    short y;
    unsigned char clip_vertex_reserved[2];
};
int race_test_vertex_clip_flags(struct RaceOffset *view, struct CourseClipVertex *vertices, int count);

struct BBoxXZ {
    int x;
    int z;
};
struct BBox {
    struct BBoxXZ xz[4];
    int y[2];
};
static unsigned int race_classify_bbox_clip(struct RaceOffset *view_scratch, struct BBox *box)
{
    struct CourseClipVertex *scaled_corners = (struct CourseClipVertex *)((char *)view_scratch + 156);
    int view_offset_x = view_scratch->x;
    int view_offset_y = view_scratch->y;
    int view_offset_z = view_scratch->z;
    int level_y = box->y[0];
    int levels_remaining = 2;
    unsigned int clip_flags;

    for (;;) {
        struct BBoxXZ *corner_xz = box->xz;
        struct BBoxXZ *corners_end;
        int corner_shift_bias;
        if (levels_remaining == 0)
            break;
        corners_end = &box->xz[4];
        corner_shift_bias = 19;
        for (;;) {
            int dy = level_y + view_offset_y;
            int dx, dz, magnitude_mask, leading_zero_count, corner_scale_shift, abs_dy, abs_dz;
            if (corner_xz == corners_end)
                break;
            dx = corner_xz->x + view_offset_x;
            dz = corner_xz->z + view_offset_z;
            magnitude_mask = dx < 0 ? -dx : dx;
            abs_dy = dy < 0 ? -dy : dy;
            magnitude_mask |= abs_dy;
            abs_dz = dz < 0 ? -dz : dz;
            magnitude_mask |= abs_dz;
            GTE_SET_LZCS(magnitude_mask);
            GTE_GET_LZCR_N2(leading_zero_count);
            corner_scale_shift = corner_shift_bias - leading_zero_count;
            if (corner_scale_shift >= 0) {
                dx >>= corner_scale_shift;
                dy >>= corner_scale_shift;
                dz >>= corner_scale_shift;
            }
            corner_xz++;
            scaled_corners->x = dx;
            scaled_corners->z = dz;
            scaled_corners->y = dy;
            scaled_corners++;
        }
        level_y = box->y[1];
        levels_remaining--;
    }
    clip_flags = race_test_vertex_clip_flags(view_scratch, (struct CourseClipVertex *)((char *)view_scratch + 156), 8);
    if (clip_flags & 31)
        return 2;
    return ((clip_flags >> 16) & 63) != 0;
}

static unsigned int race_approx_offset_distance(const struct RaceOffset *view_offset, const int *position)
{
    unsigned int largest_component = position[0] + view_offset->x, middle_component = position[1] + view_offset->y, component_work = position[2] + view_offset->z;
    unsigned int smallest_component;
    if ((int)largest_component < 0) largest_component = -largest_component;
    smallest_component = component_work;
    if ((int)middle_component < 0) middle_component = -middle_component;
    component_work = largest_component < middle_component;
    if ((int)smallest_component < 0) smallest_component = -smallest_component;
    if (component_work) {
        component_work = largest_component; largest_component = middle_component; middle_component = component_work;
    }
    if (largest_component < smallest_component) {
        component_work = largest_component; largest_component = smallest_component; smallest_component = component_work;
    }
    if (middle_component < smallest_component) {
        component_work = middle_component; middle_component = smallest_component; smallest_component = component_work;
    }
    component_work = largest_component + (middle_component >> 1);
    smallest_component >>= 2;
    return component_work + smallest_component;
}
