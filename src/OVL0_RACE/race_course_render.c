#include "race_entries.h"
#include "race_prim.h"
#include "race_state_hooks.h"

void matrix_set_translation_xyz(void *, int, int, int);

extern void race_render_unclipped_object_part(void *);
extern void race_render_clipped_object_part(void *);

extern short gt_sin_tbl[];
extern unsigned long *g_prim_buf_ptr;
extern unsigned int *g_prim_buf_end;
extern void BuildRotationMatrixXYZ(void *, int, int, int);
extern void matrix_scale_local_axes(void *, int, int, int);
extern void matrix_postmultiply_transform(void *, void *);
extern int model_lod_compute_scaled_distance_squared(void *, void *, int);
extern int model_lod_find_threshold_index(void *, int);
extern int SetupModelClipParameters(void *, int, int, int);
extern unsigned int TestModelBoundsClip(void *, void *, void *);

static void race_render_course_object_list(unsigned int view_context, unsigned int object_list)
{
    struct CourseObjectTranslation {
        int translation_xyz[3];
    };
    struct CourseObjectScratchState {
        int view_state_words[26];
    };
    struct CourseObjectLodEntry {
        int key;
        unsigned char *part;
    };
    struct CourseObjectModel {
        int header;
        struct CourseObjectLodEntry lods[1];
    };
    struct CourseObjectModelTableView {
        int pad[5];
        unsigned char *object_model_table;
    };
    struct CourseObjectLightQuad {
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
        unsigned short pad2;
        unsigned int rgb3;
        short x3, y3;
        unsigned char u3, v3;
        unsigned short pad3;
    };
    unsigned int object_index;
    unsigned char *course_base = (unsigned char *)&g_race_context;
    short *sines = gt_sin_tbl;
    unsigned char *scratch = (unsigned char *)0x1f800000;

    for (object_index = 0;; object_index++) {
        unsigned char *object_matrix;
        unsigned char *object_instance;
        int object_lod_scale;
        int rotation_angle_z;
        struct CourseObjectModel *object_model;
        int lod_index;
        unsigned char *part;
        unsigned int clip_flags;

        if (object_index >= *(unsigned int *)object_list)
            break;

        object_matrix = (unsigned char *)0x1f80009c;
        object_instance = (unsigned char *)object_list + (object_index * 28 + 4);

        *(struct CourseObjectTranslation *)0x1f8000b0 = *(struct CourseObjectTranslation *)(object_instance + 16);
        rotation_angle_z = *(short *)(object_instance + 4);
        BuildRotationMatrixXYZ((void *)0x1f80009c, -*(short *)(object_instance + 2), *(short *)object_instance, rotation_angle_z);
        matrix_scale_local_axes((void *)0x1f80009c, *(short *)(object_instance + 8), *(short *)(object_instance + 10), -*(short *)(object_instance + 12));

        object_lod_scale = *(short *)(object_instance + 14);
        {
            unsigned char *course_table_base = course_base;
            course_table_base += 0xb534;
            object_model = *(struct CourseObjectModel **)(((struct CourseObjectModelTableView *)course_table_base)->object_model_table + (*(short *)(object_instance + 6) << 2) + 4);
        }
        *(struct CourseObjectScratchState *)0x1f800000 = *(struct CourseObjectScratchState *)(view_context + 8);
        matrix_postmultiply_transform((void *)0x1f800000, object_matrix);

        lod_index = model_lod_find_threshold_index(object_model, model_lod_compute_scaled_distance_squared(object_model, (void *)((unsigned int)scratch | 20), (*(int *)(view_context + 120) << 12) / object_lod_scale));
        if (lod_index == -1)
            continue;

        {
            int lod_entry_offset = lod_index * sizeof(struct CourseObjectLodEntry) + sizeof(object_model->header);
            struct CourseObjectLodEntry *selected_lod = (struct CourseObjectLodEntry *)((unsigned char *)object_model + lod_entry_offset);

            part = selected_lod->part;
        }
        SetupModelClipParameters(scratch, 4096, *(short *)(part + 84), 12);
        clip_flags = TestModelBoundsClip(scratch, part + 68, part + 76);
        if ((clip_flags & 0x1f) != 0)
            continue;

        *(unsigned int **)0x1f800068 = g_prim_buf_ptr;
        *(unsigned int **)0x1f80006c = g_prim_buf_end - 2048;

        {
            unsigned short tree_count = *(unsigned short *)(part + 64);
            unsigned char *tree_record = *(unsigned char **)(part + 36);
            unsigned char *spad = (unsigned char *)0x1f800000;
            if (tree_count != 0) {
                unsigned int tree_billboard_word;
                unsigned int tree_record_bytes_or_yaw_sine = (tree_count * 7) << 2;
                unsigned char *tree_records_end = tree_record + tree_record_bytes_or_yaw_sine;
                unsigned int packed_negative_yaw_sine;
                unsigned char *prim = *(unsigned char **)(spad + 104);

                tree_record_bytes_or_yaw_sine = *(unsigned short *)(spad + 1008);
                tree_billboard_word = *(unsigned short *)(spad + 1010);
                packed_negative_yaw_sine = -(tree_record_bytes_or_yaw_sine << 16);
                __asm__ volatile ("ctc2 %0, $8" : : "r"(tree_billboard_word));
                __asm__ volatile ("ctc2 %0, $9" : : "r"(packed_negative_yaw_sine));
                __asm__ volatile ("ctc2 %0, $10" : : "r"(0));
                __asm__ volatile ("ctc2 %0, $11" : : "r"(0));
                __asm__ volatile ("ctc2 %0, $12" : : "r"(0));

                do {
                    unsigned int tree_dimensions = *(unsigned int *)(tree_record + 8);
                    int pos = *(int *)tree_record;
                    int tree_z_or_depth_shift = *(int *)(tree_record + 4);
                    int tree_half_width_x, tree_half_width_z;
                    int tree_base_y, tree_top_y;
                    int tree_right_x;
                    int fourth_vertex_flags, tree_packet_word_or_flags;
                    int tree_depth1_or_ot_index, tree_depth2, tree_depth3, tree_depth4;
                    unsigned char *ot_base;

                    tree_billboard_word = tree_dimensions & 0xffff;
                    tree_dimensions >>= 16;
                    __asm__ volatile ("mtc2 %0, $9" : : "r"(tree_billboard_word));
                    __asm__ volatile ("nop\n\tnop\n\tc2 0x4be012");
                    tree_base_y = pos >> 16;
                    tree_top_y = tree_base_y + tree_dimensions;
                    *(short *)(spad + 158) = tree_top_y;
                    *(short *)(spad + 166) = tree_top_y;
                    *(short *)(spad + 174) = tree_base_y;
                    *(short *)(spad + 182) = tree_base_y;

                    do {
                        __asm__ volatile ("mfc2 %0, $9" : "=r"(tree_half_width_x));
                        __asm__ volatile ("mfc2 %0, $10" : "=r"(tree_half_width_z));

                        rotation_angle_z = pos - tree_half_width_x;
                        tree_depth1_or_ot_index = tree_z_or_depth_shift + tree_half_width_z;
                        tree_right_x = pos + tree_half_width_x;
                        pos = tree_z_or_depth_shift - tree_half_width_z;
                        *(short *)(spad + 156) = rotation_angle_z;
                        *(short *)(spad + 164) = tree_right_x;
                        *(short *)(spad + 172) = rotation_angle_z;
                        *(short *)(spad + 180) = tree_right_x;

                        __asm__ volatile (
                            ".set noreorder\n\t"
                            "mtc2 %0, $1\n\t"
                            "mtc2 %1, $3\n\t"
                            "mtc2 %1, $5\n\t"
                            ".set reorder"
                            : : "r"(pos), "r"(tree_depth1_or_ot_index)
                        );
                    } while (0);

                    __asm__ volatile ("lwc2 $0, 164(%0)" : : "r"(spad));
                    __asm__ volatile ("lwc2 $2, 156(%0)" : : "r"(spad));
                    __asm__ volatile ("lwc2 $4, 172(%0)" : : "r"(spad));
                    __asm__ volatile ("c2 0x280030");

                    tree_billboard_word = *(unsigned int *)(tree_record + 16);
                    rotation_angle_z = *(unsigned int *)(tree_record + 20);
                    tree_packet_word_or_flags = *(unsigned int *)(tree_record + 24);
                    *(unsigned int *)(prim + 12) = tree_billboard_word;
                    *(unsigned int *)(prim + 20) = rotation_angle_z;
                    *(unsigned int *)(prim + 28) = tree_packet_word_or_flags;
                    __asm__ volatile ("swl %1, %0" : "=m"(prim[37]) : "r"(tree_packet_word_or_flags));

                    __asm__ volatile ("cfc2 %0, $31" : "=r"(rotation_angle_z));
                    __asm__ volatile ("mfc2 %0, $17" : "=r"(tree_depth1_or_ot_index));
                    __asm__ volatile ("mfc2 %0, $18" : "=r"(tree_depth2));
                    __asm__ volatile ("mfc2 %0, $19" : "=r"(tree_depth3));
                    __asm__ volatile (
                        ".set noreorder\n\t"
                        "lwc2 $0, 180(%2)\n\t"
                        "swc2 $12, %0\n\t"
                        "swc2 $13, %1\n\t"
                        "c2 0x180001\n\t"
                        ".set reorder"
                        : "=m"(*(unsigned int *)(prim + 16)), "=m"(*(unsigned int *)(prim + 8))
                        : "r"(spad)
                    );

                    do {
                        ot_base = *(unsigned char **)(spad + 100);
                        tree_packet_word_or_flags = 0x09000000;
                        tree_billboard_word = *(unsigned int *)(tree_record + 12);
                        *(unsigned int *)prim = tree_packet_word_or_flags;
                        *(unsigned int *)(prim + 4) = tree_billboard_word;
                        tree_z_or_depth_shift = *(int *)(spad + 152);
                    } while (0);
                    __asm__ volatile ("cfc2 %0, $31" : "=r"(fourth_vertex_flags));
                    __asm__ ("swc2 $13, %0" : "=m"(*(unsigned int *)(prim + 24)));
                    tree_packet_word_or_flags = rotation_angle_z | fourth_vertex_flags;
                    __asm__ ("swc2 $14, %0" : "=m"(*(unsigned int *)(prim + 32)));

                    if (tree_packet_word_or_flags >= 0) {
                        unsigned char *ot_ptr;
                        __asm__ volatile ("mfc2 %0, $19" : "=r"(tree_depth4));
                        tree_depth1_or_ot_index = (tree_depth1_or_ot_index + tree_depth2 + tree_depth3 + tree_depth4) >> 2;
                        tree_depth1_or_ot_index <<= tree_z_or_depth_shift;
                        tree_depth1_or_ot_index >>= 13;
                        if (tree_depth1_or_ot_index >= 4096)
                            tree_depth1_or_ot_index = 4095;
                        ot_ptr = ot_base + (tree_depth1_or_ot_index << 2);
                        do {
                            unsigned int addr = (unsigned int)prim << 8;
                            __asm__("lwl %0, 2(%1)" : "=r"(rotation_angle_z) : "r"(ot_ptr), "m"(*(unsigned int *)ot_ptr));
                            __asm__("swl %1, 2(%2)" : "=m"(*(unsigned int *)ot_ptr) : "r"(addr), "r"(ot_ptr));
                            __asm__("swl %1, 2(%2)" : "=m"(*(unsigned int *)prim) : "r"(rotation_angle_z), "r"(prim));
                        } while (0);
                        prim += 40;
                    }
                    tree_record += 28;
                } while (tree_record != tree_records_end);

                *(unsigned char *volatile *)(spad + 104) = prim;
                {
                    unsigned int light_matrix_word0 = *(volatile unsigned int *)(spad + 44);
                    unsigned int light_matrix_word1 = *(volatile unsigned int *)(spad + 48);
                    unsigned int light_matrix_word2, light_matrix_word3, light_matrix_word4;
                    __asm__ volatile ("ctc2 %0, $8" : : "r"(light_matrix_word0));
                    light_matrix_word2 = *(volatile unsigned int *)(spad + 52);
                    __asm__ volatile ("ctc2 %0, $9" : : "r"(light_matrix_word1));
                    light_matrix_word3 = *(volatile unsigned int *)(spad + 56);
                    __asm__ volatile ("ctc2 %0, $10" : : "r"(light_matrix_word2));
                    light_matrix_word4 = *(volatile unsigned int *)(spad + 60);
                    __asm__ volatile ("ctc2 %0, $11" : : "r"(light_matrix_word3));
                    __asm__ volatile ("ctc2 %0, $12" : : "r"(light_matrix_word4));
                }
            }
        }

        {
            unsigned short light_count = *(unsigned short *)(part + 66);
            unsigned char *light_record = *(unsigned char **)(part + 40);
            if (light_count != 0) {
                unsigned char *light_records_end = light_record + light_count * 20;
                struct CourseObjectLightQuad *prim = *(struct CourseObjectLightQuad **)0x1f800068;
                int sin_val = sines[256];
                int cos_val = sines[1280];
                unsigned char *biased_light_ot_base = *(unsigned char **)0x1f800064 - 32;
                int zero = 0;


                __asm__ volatile ("ctc2 %0, $28" : : "r"(zero));

                do {
                    int u_left = 128;
                    int depth_shift = *(unsigned short *)0x1f800098;
                    unsigned int packed_light_xy = *(volatile unsigned int *)light_record;
                    unsigned int packed_light_z_scale = *(unsigned int *)(light_record + 4);
                    unsigned int light_color = *(unsigned int *)(light_record + 16);
                    int projection_flags_or_scale_shift;
                    int light_depth_index;

                    __asm__ volatile (
                        ".set noreorder\n\t"
                        "ctc2 %0, $27\n\t"
                        "mtc2 %1, $0\n\t"
                        "mtc2 %2, $1\n\t"
                        "nop\n\t"
                        "c2 0x180001\n\t"
                        ".set reorder"
                        : : "r"((int)packed_light_z_scale >> 16), "r"(packed_light_xy), "r"(packed_light_z_scale)
                    );
                    __asm__ volatile ("cfc2 %0, $31" : "=r"(projection_flags_or_scale_shift));
                    __asm__ volatile ("mfc2 %0, $19" : "=r"(light_depth_index));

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

                        __asm__ volatile ("mfc2 %0, $24" : "=r"(projected_light_scale));
                        __asm__ volatile ("mfc2 %0, $14" : "=r"(packed_screen_xy));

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
                        {
                            unsigned int prev;
                            unsigned int addr = (unsigned int)prim << 8;
                            __asm__("lwl %0, %1" : "=r"(prev) : "m"(ot_ptr[2]));
                            __asm__("swl %1, %0" : "=m"(ot_ptr[2]) : "r"(addr));
                            __asm__("swl %1, 2(%2)" : "=m"(prim->tag) : "r"(prev), "r"(prim));
                        }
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
                        {
                            unsigned int prev;
                            unsigned int addr = (unsigned int)prim << 8;
                            __asm__("lwl %0, %1" : "=r"(prev) : "m"(ot_ptr[2]));
                            __asm__("swl %1, %0" : "=m"(ot_ptr[2]) : "r"(addr));
                            __asm__("swl %1, 2(%2)" : "=m"(prim->tag) : "r"(prev), "r"(prim));
                        }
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
                        {
                            unsigned int prev;
                            unsigned int addr = (unsigned int)prim << 8;
                            __asm__("lwl %0, %1" : "=r"(prev) : "m"(ot_ptr[2]));
                            __asm__("swl %1, %0" : "=m"(ot_ptr[2]) : "r"(addr));
                            __asm__("swl %1, 2(%2)" : "=m"(prim->tag) : "r"(prev), "r"(prim));
                        }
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
                        {
                            unsigned int prev;
                            unsigned int addr = (unsigned int)prim << 8;
                            __asm__("lwl %0, %1" : "=r"(prev) : "m"(ot_ptr[2]));
                            __asm__("swl %1, %0" : "=m"(ot_ptr[2]) : "r"(addr));
                            __asm__("swl %1, 2(%2)" : "=m"(prim->tag) : "r"(prev), "r"(prim));
                        }
                        prim++;
                    }
                    light_record += 20;
                } while (light_record != light_records_end);

                *(struct CourseObjectLightQuad **)0x1f800068 = prim;
            }
        }

        if (((clip_flags >> 16) & 0x3f) == 0)
            race_render_unclipped_object_part(part);
        else
            race_render_clipped_object_part(part);

        {
            unsigned int *next_primitive = *(unsigned int **)0x1f800068;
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
            race_render_course_object_list(view_context, *(unsigned int *)(void *)(280 + group_cursor));
        }
        group_cursor += 4;
        group_index += 1;
        visible_group_mask >>= 1;
    } while (group_index < 32);
    race_render_course_object_list(view_context, *(unsigned int *)(void *)(course_context + ((unsigned int)group_index << 2) + 280));
}

struct Offsets { int base; int slots[8]; int a; int b; };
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

struct CourseRenderScratchState {
    int view_state_words[26];
};

struct SectorNode {
    struct SectorNode *next;
    unsigned char *sector;
    unsigned int view_distance;
    unsigned short visibility_mode;
    unsigned short clip_class;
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
    unsigned short pad2;
    unsigned int rgb3;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad3;
};

struct RaceOffset;
struct BBox;
extern short gt_sin_tbl[];
extern unsigned long *g_prim_buf_ptr;
extern unsigned int *g_prim_buf_end;
extern unsigned char g_race_render_options[];
extern void matrix_to_rot(void *, void *);
extern void race_render_unclipped_sector_part(void *);
extern void race_render_clipped_sector_part(void *);
static void race_swap_matrix_yz_columns(short *matrix);
static void race_reset_gte_translation_and_far_color(void *render_scratch);
static unsigned int race_classify_bbox_clip(struct RaceOffset *view_scratch, struct BBox *box);
static unsigned int race_approx_offset_distance(const struct RaceOffset *view_offset, const int *position);

static inline void render_lights_inline(unsigned char *part)
{
    unsigned short light_count = *(unsigned short *)(part + 66);
    unsigned char *light_record = *(unsigned char **)(part + 40);
    if (light_count != 0) {
        unsigned char *light_records_end = light_record + light_count * 20;
        struct PolyGT4 *prim = *(struct PolyGT4 **)0x1f800068;
        unsigned char *biased_light_ot_base = *(unsigned char **)0x1f800064 - 32;
        int sin_val = gt_sin_tbl[256];
        int cos_val = gt_sin_tbl[1280];
        int zero = 0;

        __asm__ volatile ("ctc2 %0, $28" : : "r"(zero));

        do {
            unsigned int packed_light_xy = *(unsigned int *)light_record;
            unsigned int packed_light_z_scale = *(unsigned int *)(light_record + 4);
            unsigned int light_color = *(unsigned int *)(light_record + 16);
            unsigned short depth_shift = *(unsigned short *)0x1f80009a;
            int projection_flags;
            int projected_depth;

            __asm__ volatile ("ctc2 %0, $27" : : "r"((int)packed_light_z_scale >> 16));
            __asm__ volatile ("mtc2 %0, $0" : : "r"(packed_light_xy));
            __asm__ volatile ("mtc2 %0, $1" : : "r"(packed_light_z_scale));
            __asm__ volatile ("nop\n\tc2 0x180001");
            __asm__ volatile ("cfc2 %0, $31" : "=r"(projection_flags));
            __asm__ volatile ("mfc2 %0, $19" : "=r"(projected_depth));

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

                __asm__ volatile ("mfc2 %0, $24" : "=r"(projected_light_scale));
                __asm__ volatile ("mfc2 %0, $14" : "=r"(packed_screen_xy));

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

        *(struct PolyGT4 **)0x1f800068 = prim;
    }
}

unsigned int race_render_course_sectors(unsigned int view_context, unsigned int course_context, unsigned int use_alternate_geometry)
{
    struct TreeBillboardYawComponent { short value; };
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

#define LINK_LIGHT_PRIM(ot_p, pr) { \
    unsigned int _prev; \
    unsigned int _addr = (unsigned int)(pr) << 8; \
    __asm__ volatile ("lwl %0, %1" : "=r"(_prev) : "m"((ot_p)[2])); \
    __asm__ volatile ("swl %1, %0" : "=m"((ot_p)[2]) : "r"(_addr)); \
    __asm__ volatile ("swl %1, 2(%2)" : "=m"((pr)->tag) : "r"(_prev), "r"(pr)); \
}

#define RENDER_LIGHTS_LOCAL(base, count) { \
    unsigned char *p = *(unsigned char **)((base) + 40); \
    count = *(unsigned short *)((base) + 66); \
    if (count != 0) { \
        unsigned char *end = p + count * 20; \
        struct PolyGT4 *prim = *(struct PolyGT4 **)0x1f800068; \
        int sin_val = gt_sin_tbl[256]; \
        int cos_val = gt_sin_tbl[1280]; \
        unsigned char *ot = *(unsigned char **)0x1f800064 - 32; \
        int zero = 0; \
        __asm__ volatile ("ctc2 %0, $28" : : "r"(zero)); \
        do { \
            int u_left = 128; \
            int u_mid = 160; \
            int v_top = 64; \
            int v_mid = 96; \
            int u_right = 191; \
            int v_bot = 127; \
            unsigned int zw = *(unsigned int *)(p + 4); \
            unsigned int zshift = *(unsigned short *)0x1f80009a; \
            unsigned int xy = *(volatile unsigned int *)p; \
            unsigned int col = *(unsigned int *)(p + 16); \
            int sector_visibility_mode; \
            int otz; \
            __asm__ volatile ( \
                ".set noreorder\n\t" \
                "ctc2 %0, $27\n\t" \
                "mtc2 %1, $0\n\t" \
                "mtc2 %2, $1\n\t" \
                "nop\n\t" \
                "c2 0x180001\n\t" \
                ".set reorder" \
                : : "r"((int)zw >> 16), "r"(xy), "r"(zw) \
            ); \
            __asm__ volatile ("cfc2 %0, $31\n\tmfc2 %1, $19" : "=r"(sector_visibility_mode), "=r"(otz)); \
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
                __asm__ volatile ("mfc2 %0, $24" : "=r"(h_scale)); \
                __asm__ volatile ("mfc2 %0, $14" : "=r"(sxy)); \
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
            p += 20; \
        } while (p != end); \
        *(struct PolyGT4 **)0x1f800068 = prim; \
    } \
}

#define SET_TREE_XZ(dst, x, z, vx, vz) do { \
    x = (vx); \
    z = (vz); \
    *(short *)(dst) = x; \
    *(short *)((dst) + 2) = z; \
} while (0)

#define LOAD_TREE_VERTICES(spad, src, pos, tree_y_texture_or_depth2, pz, dx, dz) do { \
    unsigned int wh, width; \
    int ytop; \
    unsigned int x, z; \
    wh = *(unsigned int *)((src) + 8); \
    (pos) = *(unsigned int *)(src); \
    (tree_y_texture_or_depth2) = *(unsigned int *)((src) + 4); \
    width = wh & 0xffff; \
    wh >>= 16; \
    __asm__ volatile ("mtc2 %0, $9" : : "r"(width)); \
    __asm__ volatile ("nop\n\tnop\n\tc2 0x4be012"); \
    (pz) = (int)(pos) >> 16; \
    ytop = (tree_y_texture_or_depth2) + wh; \
    __asm__ volatile ( \
        ".set noreorder\n\t" \
        "mtc2 %0, $1\n\t" \
        "mtc2 %1, $3\n\t" \
        "mtc2 %1, $5\n\t" \
        ".set reorder" \
        : : "r"(tree_y_texture_or_depth2), "r"(ytop) \
    ); \
    __asm__ volatile ("mfc2 %0, $9" : "=r"(dx)); \
    __asm__ volatile ("mfc2 %0, $10" : "=r"(dz)); \
    SET_TREE_XZ(spad + 156, x, z, (pos) - (dx), (pz) + (dz)); \
    SET_TREE_XZ(spad + 164, x, z, (pos) + (dx), (pz) - (dz)); \
    __asm__ volatile ("lwc2 $0, 156(%0)" : : "r"(spad)); \
    __asm__ volatile ("lwc2 $2, 156(%0)" : : "r"(spad)); \
    __asm__ volatile ("lwc2 $4, 164(%0)" : : "r"(spad)); \
} while (0)

#define PROJECT_TREE(spad, tree_texture_entry, base, tree_y_texture_or_depth2) do { \
    (base) = *(unsigned int *)((spad) + 928); \
    (tree_texture_entry) = (tree_y_texture_or_depth2) >> 16; \
    __asm__ volatile ("c2 0x280030"); \
    (tree_texture_entry) = (base) + ((tree_texture_entry) << 5); \
} while (0)

    course = *(unsigned char **)(course_context + 16);
    *(struct CourseRenderScratchState *)0x1f800000 = *(struct CourseRenderScratchState *)(view_context + 8);
    race_swap_matrix_yz_columns((short *)0x1f800000);
    *(unsigned int *)0x1f8003a0 = *(unsigned int *)(course + 8);
    race_reset_gte_translation_and_far_color((void *)0x1f800000);

    if (use_alternate_geometry == 0) {
        *(unsigned int *)0x1f800398 = 1152;
        *(unsigned int *)0x1f80039c = 2048;
    } else {
        *(unsigned int *)0x1f800398 = 288;
        *(unsigned int *)0x1f80039c = 512;
    }

    matrix_to_rot((void *)yaw_info, (void *)(view_context + 164));
    visible_group_mask = 0;
    nearest_sector_node = 0;
    visibility_index = 0;
    ((struct TreeBillboardYawComponent *)0x1f8003f0)->value = gt_sin_tbl[yaw_info[0] & 4095] >> 1;
    ((struct TreeBillboardYawComponent *)0x1f8003f2)->value = gt_sin_tbl[(yaw_info[0] & 4095) + 1024] >> 1;

    sector_visibility_list = *(unsigned short **)(*(unsigned char **)(course + (*(int *)(view_context + 160) << 2) + 12) + 160);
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
        sector = *(unsigned char **)(course + ((visibility_entry & 0x3fff) << 2) + 12);
        visibility_entry >>= 14;
        candidate_node->sector = sector;
        sector_distance = race_approx_offset_distance((const struct RaceOffset *)0x1f800000, (const int *)(sector + 48));
        candidate_node->view_distance = sector_distance;
        candidate_node->visibility_mode = visibility_entry;

        if (use_alternate_geometry == 0 || sector_distance <= 0x63ffff) {
            visible_group_mask |= *(unsigned int *)(candidate_node->sector + 12);
            sector_clip_class = race_classify_bbox_clip((struct RaceOffset *)0x1f800000,
                                 (struct BBox *)(use_alternate_geometry == 0 ? candidate_node->sector + 68 : candidate_node->sector + 108));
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

    *(unsigned int **)0x1f800068 = g_prim_buf_ptr;
    *(unsigned int **)0x1f80006c = g_prim_buf_end - 2048;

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
        race_setup_sector_gte_transform(sector, (void *)0x1f800000);
        sector_part_address_or_light_count = (unsigned int)(use_alternate_geometry == 0 ? sector + 164 : *(unsigned char **)(sector + 148));

        sector_part = (unsigned char *)sector_part_address_or_light_count;
        if (options[24] != 0 || sector_visibility_mode < 3) {
            unsigned int light_count;
            unsigned short tree_count = *(unsigned short *)(sector_part + 64);
            unsigned char *tree_record = *(unsigned char **)(sector_part + 36);
            unsigned char *spad = (unsigned char *)0x1f800000;
            if (tree_count != 0) {
                unsigned int tree_record_bytes_or_yaw_sine = tree_count << 4;
                unsigned int tree_billboard_word;
                unsigned char *tree_records_end = tree_record + tree_record_bytes_or_yaw_sine;
                unsigned int packed_yaw_sine;
                unsigned char *prim = *(unsigned char **)(spad + 104);

                tree_record_bytes_or_yaw_sine = *(unsigned short *)(spad + 1008);
                packed_yaw_sine = tree_record_bytes_or_yaw_sine << 16;
                tree_billboard_word = *(unsigned short *)(spad + 1010);
                __asm__ volatile ("ctc2 %0, $8" : : "r"(tree_billboard_word));
                __asm__ volatile ("ctc2 %0, $9" : : "r"(packed_yaw_sine));
                __asm__ volatile ("ctc2 %0, $10" : : "r"(0));
                __asm__ volatile ("ctc2 %0, $11" : : "r"(0));
                __asm__ volatile ("ctc2 %0, $12" : : "r"(0));

                do {
                    unsigned int tree_y_texture_or_depth2;
                    unsigned int tree_texture_entry;
                    unsigned int tree_half_width_x_or_projection_flags, tree_uv_pair_or_clip_flags, tree_packed_xz_or_ot_base;
                    int tree_tag_or_fourth_vertex_flags;
                    int tree_depth1_or_ot_index, tree_depth2, tree_z_or_depth3, tree_depth4;

                    LOAD_TREE_VERTICES(spad, tree_record, tree_packed_xz_or_ot_base, tree_y_texture_or_depth2, tree_z_or_depth3, tree_half_width_x_or_projection_flags, tree_depth1_or_ot_index);
                    PROJECT_TREE(spad, tree_texture_entry, tree_billboard_word, tree_y_texture_or_depth2);
                    tree_billboard_word = *(unsigned int *)tree_texture_entry;
                    tree_half_width_x_or_projection_flags = *(unsigned int *)(tree_texture_entry + 4);
                    tree_uv_pair_or_clip_flags = *(unsigned int *)(tree_texture_entry + 8);
                    *(unsigned int *)(prim + 12) = tree_billboard_word;
                    *(unsigned int *)(prim + 20) = tree_half_width_x_or_projection_flags;
                    *(unsigned int *)(prim + 28) = tree_uv_pair_or_clip_flags;
                    __asm__ volatile ("swl %1, %0" : "=m"(prim[37]) : "r"(tree_uv_pair_or_clip_flags));

                    __asm__ volatile ("cfc2 %0, $31" : "=r"(tree_half_width_x_or_projection_flags));
                    __asm__ volatile ("mfc2 %0, $17" : "=r"(tree_depth1_or_ot_index));
                    __asm__ volatile ("mfc2 %0, $18" : "=r"(tree_y_texture_or_depth2));
                    tree_depth2 = tree_y_texture_or_depth2;
                    __asm__ volatile ("mfc2 %0, $19" : "=r"(tree_z_or_depth3));
                    __asm__ volatile (
                        ".set noreorder\n\t"
                        "lwc2 $0, 164(%2)\n\t"
                        "swc2 $12, %0\n\t"
                        "swc2 $13, %1\n\t"
                        "c2 0x180001\n\t"
                        ".set reorder"
                        : "=m"(*(unsigned int *)(prim + 24)), "=m"(*(unsigned int *)(prim + 8))
                        : "r"(spad)
                    );

                    tree_packed_xz_or_ot_base = *(unsigned int *)(spad + 100);
                    tree_billboard_word = *(unsigned int *)(tree_record + 12);
                    tree_tag_or_fourth_vertex_flags = 0x09000000;
                    *(unsigned int *)prim = tree_tag_or_fourth_vertex_flags;
                    *(unsigned int *)(prim + 4) = tree_billboard_word;
                    __asm__ volatile ("cfc2 %0, $31" : "=r"(tree_tag_or_fourth_vertex_flags));
                    __asm__ ("swc2 $13, %0" : "=m"(*(unsigned int *)(prim + 16)));
                    tree_uv_pair_or_clip_flags = tree_half_width_x_or_projection_flags | tree_tag_or_fourth_vertex_flags;
                    __asm__ ("swc2 $14, %0" : "=m"(*(unsigned int *)(prim + 32)));

                    if ((int)tree_uv_pair_or_clip_flags >= 0) {
                        int tree_depth_shift;
                        unsigned char *ot_ptr;
                        __asm__ volatile ("mfc2 %0, $19" : "=r"(tree_depth4));
                        tree_depth_shift = *(unsigned short *)(spad + 154);
                        tree_depth1_or_ot_index = (tree_depth1_or_ot_index + tree_depth2 + tree_z_or_depth3 + tree_depth4) >> (tree_depth_shift + 5);
                        if (tree_depth1_or_ot_index >= 4096)
                            tree_depth1_or_ot_index = 4095;
                        ot_ptr = (unsigned char *)tree_packed_xz_or_ot_base + (tree_depth1_or_ot_index << 2);
                        ADD_PRIM24(ot_ptr, prim);
                        prim += 40;
                    }
                    tree_record += 16;
                } while (tree_record != tree_records_end);

                *(unsigned char *volatile *)(spad + 104) = prim;
                {
                    unsigned int light_matrix_word0 = *(volatile unsigned int *)(spad + 44);
                    unsigned int light_matrix_word1 = *(volatile unsigned int *)(spad + 48);
                    unsigned int light_matrix_word2, light_matrix_word3, light_matrix_word4;
                    __asm__ volatile ("ctc2 %0, $8" : : "r"(light_matrix_word0));
                    light_matrix_word2 = *(volatile unsigned int *)(spad + 52);
                    __asm__ volatile ("ctc2 %0, $9" : : "r"(light_matrix_word1));
                    light_matrix_word3 = *(volatile unsigned int *)(spad + 56);
                    __asm__ volatile ("ctc2 %0, $10" : : "r"(light_matrix_word2));
                    light_matrix_word4 = *(volatile unsigned int *)(spad + 60);
                    __asm__ volatile ("ctc2 %0, $11" : : "r"(light_matrix_word3));
                    __asm__ volatile ("ctc2 %0, $12" : : "r"(light_matrix_word4));
                }
            }

            RENDER_LIGHTS_LOCAL(sector_part, light_count);
            if (current_clip_class == 0)
                race_render_unclipped_sector_part(sector_part);
            else
                race_render_clipped_sector_part(sector_part);
        } else {
            RENDER_LIGHTS_LOCAL(sector_part, sector_part_address_or_light_count);
        }
        current_node = current_node->next;
    }

    g_prim_buf_ptr = *(unsigned long **)0x1f800068;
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

static void race_reset_gte_translation_and_far_color(void *render_scratch)
{
    matrix_set_translation_xyz(render_scratch, 0, 0, 0);
    /* GTE: clear the translation vector (TRX, TRY, TRZ) */
    __asm__ volatile ("ctc2 $0, $5");
    __asm__ volatile ("ctc2 $0, $6");
    __asm__ volatile ("ctc2 $0, $7");
    /* GTE: clear the far colour (RFC, BFC, GFC) */
    __asm__ volatile ("ctc2 $0, $21");
    __asm__ volatile ("ctc2 $0, $23");
    __asm__ volatile ("ctc2 $0, $22");
}

struct RaceOffset { int pad[8]; int x, y, z; };
int race_test_vertex_clip_flags();

struct BBoxXZ {
    int x;
    int z;
};
struct BBox {
    struct BBoxXZ xz[4];
    int y[2];
};
struct CourseClipVertex {
    short x;
    short z;
    short y;
    short pad;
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
            __asm__ volatile("mtc2 %0, $30" : : "r"(magnitude_mask));
            __asm__ volatile("nop\n\tnop\n\tmfc2 %0, $31" : "=r"(leading_zero_count));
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
    clip_flags = race_test_vertex_clip_flags(view_scratch, (char *)view_scratch + 156, 8);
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
