/*
 * Course-line deserialization, track surface height/pitch/bank sampling,
 * and grid/rolling-start placement along the resolved centerline.
 */
#include "ovl0_sim_internal.h"

unsigned char race_course_line_setup_order[8] = { 6, 0, 1, 2, 5, 3, 4, 0 };

extern int race_resolve_track_sector(RaceState *race, int index, struct Vec3 *pos);

/* Convert planar course-line coordinates to track coordinates and resolve the sector from the supplied starting index. */
static int race_resolve_course_line_point_sector(int x, int z, int index)
{
    struct Vec3 { long x, y, z; } pos;

    pos.x = x << 4;
    pos.y = 0;
    pos.z = z << 4;
    return race_resolve_track_sector(&g_race_context, index, &pos);
}

struct CourseLineEntry {
    int type, x, z, pad[3], radius, pad2[2], angle;
};

/* Follow a straight or circular segment through successive track sectors and return the sector at its endpoint. */
static int race_trace_course_line_segment_sector(struct CourseLineEntry *line, int point, int sector, int mode)
{
    int prev = point - 1;
    int x = line[prev].x, z = line[prev].z;
    int end_x = line[point].x, end_z = line[point].z;
    int i, count;

    if (!line[prev].type) {
        count = race_compute_planar_magnitude(x - end_x, z - end_z) / 81920;
        if (!count) count = 1;
        for (i = 1;; i++) {
            int t, px, pz;
            if (i > count) goto done;
            t = (i << 12) / count;
            px = fixed_mul_q12_trunc(t, end_x - x) + x;
            pz = fixed_mul_q12_trunc(t, end_z - z) + z;
            sector = race_resolve_course_line_point_sector(px, pz, sector);
        }
    } else {
        int radius = line[prev].radius;
        int angle = line[prev].angle;
        int dz = -gt_sin_tbl[angle & 4095], dx = gt_cos_tbl[angle & 4095];
        int cx = x - fixed_mul_q12_trunc(dx, radius);
        int cz = z + fixed_mul_q12_trunc(dz, radius);
        int start = rotation_atan2_i32(cx - x, z - cz);
        int end = rotation_atan2_i32(cx - end_x, end_z - cz);

        if (radius > 0) {
            line[prev].type = 1;
            if (end < start) end += 4096;
            count = (end - start) / 170;
        } else {
            line[prev].type = 2;
            radius = -radius;
            if (start < end) start += 4096;
            count = (start - end) / 170;
        }
        if (!count) count = 1;
        if (mode == 5) line[prev].type = 1;
        for (i = 1;; i++) {
            int t, px, pz, angle;
            if (i > count) goto done;
            t = (i << 12) / count;
            angle = (start + fixed_mul_q12_trunc(t, end - start)) & 4095;
            px = cx - fixed_mul_q12_trunc(gt_sin_tbl[angle], radius);
            pz = cz + fixed_mul_q12_trunc(gt_cos_tbl[angle], radius);
            sector = race_resolve_course_line_point_sector(px, pz, sector);
        }
    }
    done:
    return sector;
}

/* Sample the center and four heading-relative offsets to derive height, pitch and bank. Require a center hit and at least one valid sample on each axis. */
static int race_sample_course_line_surface(int *height, int *pitch, int *bank, int *surface0, int *surface1, int *flags, int x, int z, int angle, unsigned int sector)
{
    struct PlaceSurfaceQuery query;
    unsigned int index;
    int dx, dz, h, front, back, left, right;

    dx = fixed_mul_q12_trunc(gt_sin_tbl[angle & 0xfff], 2048);
    dz = fixed_mul_q12_trunc(gt_cos_tbl[angle & 0xfff], 2048);
    query.pos.x = x << 4;
    query.pos.y = 0x640000;
    query.pos.z = z << 4;
    index = sector;
    query.sector = index;
    race_query_track_surface(&g_race_context, &query);
    if (query.height != 0x7fffffff) {
        h = query.height >> 4;
        *flags = query.flags & 2;
        *surface0 = query.surface0;
        *surface1 = query.surface1;
    } else {
        h = 0x7fffffff;
        *flags = 0;
        *surface0 = 0;
        *surface1 = 0;
    }
    front = race_query_track_surface_height(&g_race_context, x - dx, z + dz, 0x64000, &index);
    back = race_query_track_surface_height(&g_race_context, x + dx, z - dz, 0x64000, &index);
    left = race_query_track_surface_height(&g_race_context, x - dz, z - dx, 0x64000, &index);
    right = race_query_track_surface_height(&g_race_context, x + dz, z + dx, 0x64000, &index);
    if (h == 0x7fffffff)
        return 0;
    if (front == 0x7fffffff && back == 0x7fffffff)
        return 0;
    if (left == 0x7fffffff && right == 0x7fffffff)
        return 0;
    *height = h;
    if (front == 0x7fffffff)
        *pitch = rotation_atan2_i32(h - back, 2048);
    else if (back == 0x7fffffff)
        *pitch = rotation_atan2_i32(front - h, 2048);
    else
        *pitch = rotation_atan2_i32(front - back, 4096);
    if (left == 0x7fffffff)
        *bank = rotation_atan2_i32(h - right, 2048);
    else if (right == 0x7fffffff)
        *bank = rotation_atan2_i32(left - h, 2048);
    else
        *bank = rotation_atan2_i32(left - right, 4096);
    return 1;
}

/* Try the selected course line's sectors in order and return the first valid surface height and resolved sector. */
static int race_find_surface_from_course_line_sectors(unsigned int *out_sector, int x, int z, int *out_y)
{
    struct CourseLineEntry {
        char pad[16];
        short sector;
        char rest[22];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[1];
    };
    int index = race_select_available_course_line(6);
    struct CourseLine *line;
    struct CourseLineEntry *entry;
    int i, count, y;
    unsigned int sector;

    if (index == -1)
        return 0;
    line = ((struct CourseLines *)g_race_course_lines)->lines[index];
    count = line->count;
    entry = line->entries;
    for (i = 0; i < count; i++) {
        sector = entry[i].sector;
        y = race_query_track_surface_height(&g_race_context, x, z, 0x64000, &sector);
        if (y != 0x7fffffff) {
            *out_y = y;
            *out_sector = sector;
            return 1;
        }
    }
    return 0;
}


/* Relocate course-line offsets once, then populate point sectors, track distances and applicable surface attributes in setup order. */
int race_setup_course_section20(unsigned int course_lines_address)
{
    struct Vec3 { int x, y, z, pad; } pos;
    struct Course { int pad[4]; int *nodes; };
    struct Point {
        int type, x, z, height;
        short sector;
        unsigned char surface0, surface1;
        int distance, radius, pitch, bank, angle;
    };
    struct Line { int count; struct Point points[1]; };
    struct Lines { int size, pad; struct Line *lines[7]; };
    unsigned int sector;
    int y, height, pitch, bank, surface0, surface1, flags;
    struct Race { char pad[0xb534]; struct Course course; };
    struct Race *race = (struct Race *)&g_race_context;
    struct Course *course = &race->course;
    int length = *course->nodes;
    int half;
    int i, j, mode, count;
    struct Point *points, *p;

    g_race_course_lines = (int *)course_lines_address;
    half = length / 2;
    i = 0;
    do {
        if (i < 7) {
            mode = race_course_line_setup_order[i];
            j = (int)((struct Lines *)g_race_course_lines)->lines[mode];
            if (!j)
                goto next;
            if (*g_race_course_lines > 0)
                ((struct Lines *)g_race_course_lines)->lines[mode] = (struct Line *)((char *)g_race_course_lines + j);
            points = ((struct Lines *)g_race_course_lines)->lines[mode]->points;
            count = ((struct Lines *)g_race_course_lines)->lines[mode]->count;
            {
                struct Race *entries = (struct Race *)&g_race_context;
                struct Course *track = &entries->course;
                sector = find_nearest_track_sector(track->nodes, (char *)track + 88);
            }
            j = 0;
            do {
                if (j < count) {
                    p = &points[j];
                    pos.x = p->x << 4;
                    pos.y = 0;
                    pos.z = p->z << 4;
                    if (mode != 4) {
                        if (!j)
                            sector = race_resolve_track_sector(&g_race_context, sector, &pos);
                        else
                            sector = race_trace_course_line_segment_sector((struct CourseLineEntry *)points, j, sector, mode);
                    } else
                        race_find_surface_from_course_line_sectors(&sector, p->x, p->z, &y);
                    p->sector = sector;
                    p->distance = race_interpolate_distance_along_track(&g_race_context, sector, &pos);
                    p->height = 0;
                    p->pitch = 0;
                    p->bank = 0;
                    p->surface0 = 0;
                    p->surface1 = 0;
                    if (mode != 5 && race_sample_course_line_surface(&height, &pitch, &bank, &surface0, &surface1, &flags,
                                                     p->x, p->z, p->angle, sector)) {
                        p->height = height;
                        p->pitch = pitch;
                        p->bank = bank;
                        p->surface0 = surface0;
                        p->surface1 = surface1;
                    }
                    if (mode == 4 && p->distance < half)
                        p->distance += length;
                } else break;
                j++;
            } while (1);
        } else break;
next:
        i++;
    } while (1);
    if (*g_race_course_lines > 0)
        *g_race_course_lines = -*g_race_course_lines;
    return 1;
}

/* Clamp and wrap the requested distance, then sample the course line at that position and ten units ahead to obtain placement and direction. */
int race_compute_car_placement_at_distance(int *out_value, int *out_x, int *out_y, int *out_dx,
                  int *out_dy, int distance)
{
    struct CourseInfo {
        char pad[16];
        int *course_length;
        char pad2[16];
        int sector_count;
        int sector_dist[16];
    };
    struct RaceEntriesBlock {
        char pad[0x5d30];
        unsigned char course_id;
        char rest[0xb534 - 0x5d31];
        struct CourseInfo course;
    };
    struct CourseLineEntry {
        char pad[16];
        short value;
        short pad2;
        int dist;
        char pad3[16];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[6];
    };
    struct RaceEntriesBlock *race = (struct RaceEntriesBlock *)&g_race_context;
    struct CourseInfo *course = &race->course;
    int length = *course->course_length;
    int line_idx = race_select_available_course_line(6);
    int dist = distance << 16;
    struct CourseLine *line;
    struct CourseLineEntry *entries;
    int count, min, max;
    int value, index, i;
    int x, y, next_x, next_y;

    if (line_idx == -1) {
        return 0;
    }
    line = ((struct CourseLines *)g_race_course_lines)->lines[line_idx];
    count = line->count;
    entries = line->entries;
    if (*(unsigned short *)(get_course_entry(race->course_id) + 8) & 32) {
        int *sectors;
        int last;

        min = entries[count - 1].dist - length;
        if (dist < min) {
            dist = min;
        }
        sectors = course->sector_dist;
        last = course->sector_count - 1;
        max = sectors[last] - (20 << 16);
        if (dist > max) {
            dist = max;
        }
    } else {
        max = length - (20 << 16);
        if (dist < -max) {
            dist = -max;
        } else if (dist > max) {
            dist = max;
        }
    }
    while (dist < 0) {
        dist += length;
    }
    while (dist >= length) {
        dist -= length;
    }
    value = entries[count - 1].value;
    index = count - 1;
    for (i = 0; i < count; i++) {
        if (entries[i].dist >= dist) {
            index = i;
            value = entries[index].value;
            break;
        }
    }
    race_interpolate_course_line_position(line_idx, index, dist, &x, &y);
    race_interpolate_course_line_position(line_idx, index, dist + (10 << 16), &next_x, &next_y);
    *out_value = value;
    *out_x = x;
    *out_y = y;
    *out_dx = next_x - x;
    *out_dy = next_y - y;
    return distance;
}

/* Return eight minus the car index when course-line slot four exists, otherwise return zero. */
unsigned int race_initial_car_reverse_index(unsigned int car_index)
{
    if (*(void * *)(24 + (char *)*(void * *)&g_race_course_lines) == 0) {
        return 0;
    }
    return 8 - car_index;
}
