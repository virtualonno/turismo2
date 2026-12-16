#include "psx_scratchpad.h"
#include <sys/types.h>
#include <libgte.h>
#include "camera_path.h"
#include "race_track_nodes.h"
#include "sound_driver.h"

struct Vec3 { long x, y, z; };
struct Plane { char pad[24]; struct Vec3 origin; SVECTOR normal; };
extern int vec3_dot_svector(int *v, short *s);

struct GridFace { unsigned int packed_vertex_indices_and_flags, last_vertex_and_surface_flags; };
struct FaceGrid {
    short x, z, xshift, zshift;
    unsigned short counts[16];
    struct GridFace **cells[16];
};

struct CourseVertex { short x, z, y, pad; };

struct WallEdge {
    unsigned int packed_vertex_indices;
    unsigned short direction_xz[2];
};

struct WallList {
    int count;
    struct WallEdge edges[1];
};

struct TrackNode {
    unsigned short prev_index;
    unsigned short next_index;
    struct TrackNode *prev;
    struct TrackNode *next;
    int flags;
    int distance;
    short next_plane_scale_q12;
    short current_plane_scale_q12;
    struct Vec3 origin;
    SVECTOR normal;
    int pad2c;
    struct Vec3 center;
    char pad3c[92];
    struct WallList *walls;
    struct FaceGrid *grid;
    int pada0;
    struct CourseVertex *vertices;
};

struct TrackNodeList {
    int length;
    unsigned short count;
    short unk6;
    int unk8;
    struct TrackNode *nodes[1];
};


struct SurfaceQuery {
    union {
        unsigned int word;
        unsigned char bytes[4];
    } surface;
    unsigned short sector;
    struct Vec3 pos;
    int height;
};

static struct GridFace *find_grid_face_at_xz(struct FaceGrid *grid, unsigned int (*vertices)[2], int x, int z)
{
    struct {
        unsigned int index;
        unsigned int first;
    } __attribute__((aligned)) cursor;
    unsigned int row;
    int i, count;
    unsigned int vertex_address, first_vertex_address;
    struct GridFace **p, **end, **next_face_slot;
    struct GridFace *face, *next, *current;
    unsigned int last, packed_vertex_a, packed_vertex_b, packed_vertex_c, packed_vertex_d;
    unsigned int flags;
    int edge_test_0, edge_test_1, edge_test_2, edge_test_3;
    cursor.index = (x - grid->x) >> grid->xshift;
    row = (z - grid->z) >> grid->zshift;
    if (cursor.index >= 4 || row >= 4) {
miss:
        return 0;
    } {
        i = row * 4 + cursor.index;
        count = grid->counts[i];
        p = grid->cells[i];
        end = p + count;
        if (!count) goto miss;
        {
            face = *p;
            i = x & 0xffff;
            next_face_slot = p + 1;
            if (next_face_slot == end) --next_face_slot;
            cursor.index = face->packed_vertex_indices_and_flags;
            /* GTE: test projected edges with NCLIP; load the next edge and read the previous result back-to-back. */
            do {
                z = (unsigned int)z << 16;
                __asm__ volatile ("mtc2 %0, $12" : : "r"(i | z));
            } while (0);
            last = face->last_vertex_and_surface_flags;
            first_vertex_address = cursor.index << 3;
            first_vertex_address &= 0xff8;
            first_vertex_address += (unsigned int)vertices;
            packed_vertex_a = *(unsigned int *)first_vertex_address;
            do {
                vertex_address = cursor.index >> 6;
                vertex_address &= 0xff8;
                vertex_address += (unsigned int)vertices;
            } while (0);
            packed_vertex_b = *(unsigned int *)vertex_address;
            __asm__ volatile ("mtc2 %0, $13" : : "r"(packed_vertex_a));
            vertex_address = cursor.index >> 15;
            vertex_address &= 0xff8;
            vertex_address += (unsigned int)vertices;
            packed_vertex_c = *(unsigned int *)vertex_address;
            __asm__ volatile ("mtc2 %0, $14" : : "r"(packed_vertex_b));
            vertex_address = last << 3;
            vertex_address &= 0xff8;
            vertex_address += (unsigned int)vertices;
            packed_vertex_d = *(unsigned int *)vertex_address;
            __asm__ volatile ("c2 0x1400006");
            next = next_face_slot[0];
            do {
                flags = cursor.index;
                cursor.index = next->packed_vertex_indices_and_flags;
                flags <<= 1;
                current = face;
                cursor.first = packed_vertex_a;
                if ((int)flags >= 0) packed_vertex_d = packed_vertex_c;
                __asm__ volatile (".set push\n\t.set noreorder\n\t"
                                  "mtc2 %1, $13\n\tmfc2 %0, $24\n\t.set pop" : "=r"(edge_test_0) : "r"(packed_vertex_c));
                last = next->last_vertex_and_surface_flags;
                __asm__ volatile ("c2 0x1400006");
                first_vertex_address = cursor.index << 3;
                first_vertex_address &= 0xff8;
                first_vertex_address += (unsigned int)vertices;
                vertex_address = cursor.index >> 6;
                packed_vertex_a = *(unsigned int *)first_vertex_address;
                __asm__ volatile (".set push\n\t.set noreorder\n\t"
                                  "mtc2 %1, $14\n\tmfc2 %0, $24\n\t.set pop" : "=r"(edge_test_1) : "r"(packed_vertex_d));
                vertex_address &= 0xff8;
                __asm__ volatile ("c2 0x1400006");
                vertex_address += (unsigned int)vertices;
                packed_vertex_b = *(unsigned int *)vertex_address;
                vertex_address = cursor.index >> 15;
                vertex_address &= 0xff8;
                vertex_address += (unsigned int)vertices;
                edge_test_0 = -edge_test_0;
                __asm__ volatile ("mtc2 %0, $13" : : "r"(cursor.first));
                packed_vertex_c = *(unsigned int *)vertex_address;
                __asm__ volatile ("mfc2 %0, $24" : "=r"(edge_test_2));
                vertex_address = last << 3;
                __asm__ volatile ("c2 0x1400006");
                vertex_address &= 0xff8;
                vertex_address += (unsigned int)vertices;
                packed_vertex_d = *(unsigned int *)vertex_address;
                do {
                    edge_test_2 = -edge_test_2;
                    last = edge_test_0 | edge_test_1;
                } while (0);
                if (++next_face_slot == end) --next_face_slot;
                face = next;
                next = next_face_slot[0];
                __asm__ volatile (".set push\n\t.set noreorder\n\tmtc2 %0, $13\n\tmtc2 %1, $14\n\t.set pop" : : "r"(packed_vertex_a), "r"(packed_vertex_b));
                __asm__ volatile ("mfc2 %0, $24" : "=r"(edge_test_3));
                cursor.first = packed_vertex_a;
                __asm__ volatile ("c2 0x1400006");
                edge_test_3 = last | (edge_test_2 | edge_test_3);
                ++p;
                goto check;
found:
                return current;
check:
                if (edge_test_3 >= 0) goto found;
            } while (p != end);
        }
    }
    goto miss;
}

/* Treat points on the sector plane as belonging to its forward half-space. */
static int point_on_or_in_front_of_plane(struct Plane *plane, struct Vec3 *pos)
{
    struct Vec3 displacement;
    struct Vec3 *plane_origin = &plane->origin;
    struct Vec3 *p = &displacement;
    p->x = pos->x - plane_origin->x;
    p->y = pos->y - plane_origin->y;
    p->z = pos->z - plane_origin->z;
    return vec3_dot_svector(p, &plane->normal) >= 0;
}

struct GridOwner {
    char pad0[48];
    struct Vec3 origin;
    char pad3c[96];
    struct FaceGrid *grid;
    int pada0;
    unsigned int (*vertices)[2];
};

/* Convert the track position to node-relative vertex coordinates and look up the containing face. */
static struct GridFace *find_track_face_at_position(struct GridOwner *owner, struct Vec3 *pos)
{
    return find_grid_face_at_xz(owner->grid, owner->vertices,
                         (pos->x - (owner->origin.x & ~0x3fffff)) >> 10,
                         (pos->z - (owner->origin.z & ~0x3fffff)) >> 10);
}

/* Interpolate height on a triangle or a quad's center fan. Side masks 1/3/7 select edge 30, 4/12/13 select 12, 8/9/11 select 23, and all others select 01. */
static int interpolate_track_face_height(struct TrackNode *node, struct GridFace *face, struct Vec3 *pos)
{
    struct CourseVertex *a, *b, *c, *p3, *p0, *p1, *p2;
    struct CourseVertex *verts = node->vertices;
    struct CourseVertex center;
    unsigned int packed_indices, last_vertex_word;
    int node_relative_x_q10, node_relative_z_q10, x, z, height_base, center_x, center_z, dx, dz, center_side_mask;
    int dxA, dzA, dyA, dxB, dzB, dyB, xz_determinant, height_delta, y;

    node_relative_x_q10 = pos->x - (node->center.x & ~0x3fffff);
    x = node_relative_x_q10 >> 10;
    node_relative_z_q10 = pos->z - (node->center.z & ~0x3fffff);
    z = node_relative_z_q10 >> 10;
    packed_indices = face->packed_vertex_indices_and_flags;
    a = &verts[packed_indices & 0x1ff];
    b = &verts[(packed_indices >> 9) & 0x1ff];
    c = &verts[(packed_indices >> 18) & 0x1ff];
    height_base = node->center.y & ~0x3fffff;
    last_vertex_word = face->last_vertex_and_surface_flags;
    if (packed_indices & 0x40000000) {
        p2 = c;
        p0 = a;
        p1 = b;
        p3 = &verts[last_vertex_word & 0x1ff];
        center.x = center_x = (p0->x + p1->x + p2->x + p3->x) >> 2;
        center.z = center_z = (p0->z + p1->z + p2->z + p3->z) >> 2;
        center.y = (p0->y + p1->y + p2->y + p3->y) >> 2;
        dx = x - center_x;
        dz = z - center_z;
        center_side_mask = 0;
        if (dx * (p0->z - center_z) - dz * (p0->x - center_x) < 0)
            center_side_mask |= 1;
        if (dx * (p1->z - center_z) - dz * (p1->x - center_x) < 0)
            center_side_mask |= 2;
        if (dx * (p2->z - center_z) - dz * (p2->x - center_x) < 0)
            center_side_mask |= 4;
        if (dx * (p3->z - center_z) - dz * (p3->x - center_x) < 0)
            center_side_mask |= 8;
        c = &center;
        switch (center_side_mask) {
        case 1: case 3: case 7:
            a = p3; b = p0;
            break;
        case 4: case 12: case 13:
            a = p1; b = p2;
            break;
        case 8: case 9: case 11:
            a = p2; b = p3;
            break;
        case 2: case 6: case 14:
        default:
            b = p1; a = p0;
            break;
        }
    }
    dxA = a->x;
    dzA = a->z;
    dyA = a->y;
    dxB = b->x;
    dzB = b->z;
    dyB = b->y;
    dxA -= c->x;
    dzA -= c->z;
    dyA -= c->y;
    dxB -= c->x;
    dzB -= c->z;
    dyB -= c->y;
    x = node_relative_x_q10 - (c->x << 10);
    z = node_relative_z_q10 - (c->z << 10);
    y = c->y << 10;
    xz_determinant = dxA * dzB - dzA * dxB;
    if (xz_determinant) {
        height_delta = (int)(((long long)x * (dyA * dzB - dzA * dyB)
                 + (long long)z * (dxA * dyB - dyA * dxB)) / xz_determinant);
        y = height_delta + y;
    }
    return height_base + y;
}

/* Test four probe segments against the node's wall edges, retaining only earlier intersections and their XZ normals. */
static void test_track_node_wall_probes(struct TrackNode *node, struct WallProbe *probes)
{
    struct WallList *walls = node->walls;
    int count = walls->count;
    struct WallEdge *edge;
    struct WallProbe *probe_cursor, *end;
    struct CourseVertex *verts;
    int probes_remaining, node_base_x, node_base_z, x0, z0, probe_end_x_or_edge_start_z, z1, dx, dz, zero;
    unsigned int packed_edge_start_xz, edge_indices_or_end_xz, packed_probe_start, packed_probe_end;
    struct WallProbe *p;
    int mac3, mac2, mac1, a, b, intersection_denominator, hit_fraction_q12;

    if (count == 0)
        return;
    node_base_x = node->center.x & ~0x3fffff;
    node_base_z = node->center.z & ~0x3fffff;
    probe_cursor = probes;
    probes_remaining = 4;
    while (1) {
        if (probes_remaining == 0)
            break;
        x0 = probe_cursor->x0;
        z0 = probe_cursor->z0;
        probe_end_x_or_edge_start_z = probe_cursor->x1;
        z1 = probe_cursor->z1;
        x0 = (x0 - node_base_x) >> 10;
        z0 = (z0 - node_base_z) >> 10;
        probe_end_x_or_edge_start_z = (probe_end_x_or_edge_start_z - node_base_x) >> 10;
        z1 = (z1 - node_base_z) >> 10;
        dx = probe_end_x_or_edge_start_z - x0;
        dz = z1 - z0;
        probe_cursor->lx0 = x0;
        probe_cursor->lz0 = z0;
        probe_cursor->lz1 = z1;
        probe_cursor->lx1 = probe_end_x_or_edge_start_z;
        if (x0 < -32767 || x0 > 32767 || probe_end_x_or_edge_start_z < -32767 || probe_end_x_or_edge_start_z > 32767 ||
            z0 < -32767 || z0 > 32767 || z1 < -32767 || z1 > 32767) {
            dz = 0;
            dx = 0;
        }
        probes_remaining--;
        probe_cursor->neg_dz = -dz;
        probe_cursor->dx = dx;
        probe_cursor++;
    }
    edge = walls->edges;
    verts = node->vertices;
    zero = 0;
    __asm__ volatile (".set noreorder\n\tmtc2 %0, $1\n\tmtc2 %0, $3\n\t"
                      "ctc2 %0, $4\n\tctc2 %0, $12\n\t.set reorder" : : "r"(zero));
    end = probes + 4;
    while (count != 0) {
        int edge_delta_z;

        edge_indices_or_end_xz = edge->packed_vertex_indices;
        count--;
        do {
            packed_edge_start_xz = *(unsigned int *)&verts[edge_indices_or_end_xz & 0xffff];
        } while (0);
        edge_indices_or_end_xz = *(unsigned int *)&verts[edge_indices_or_end_xz >> 16];
        __asm__ volatile ("ctc2 %0, $3\n\tctc2 %0, $8" : : "r"(packed_edge_start_xz));
        probe_end_x_or_edge_start_z = (int)packed_edge_start_xz >> 16;
        a = packed_edge_start_xz << 16;
        __asm__ volatile ("ctc2 %0, $11" : : "r"(edge_indices_or_end_xz));
        edge_delta_z = (int)edge_indices_or_end_xz >> 16;
        b = edge_indices_or_end_xz << 16;
        edge_delta_z -= probe_end_x_or_edge_start_z;
        b = (unsigned int)a - b;
        __asm__ volatile ("mtc2 %0, $0" : : "r"((edge_delta_z & 0xffff) | b));
        do {
            p = probes;
            packed_probe_start = *(unsigned int *)&p->lx0;
            packed_probe_end = *(unsigned int *)&p->lz1;
        } while (0);
        do {
            __asm__ volatile ("ctc2 %0, $0" : : "r"(packed_probe_start));
            __asm__ volatile ("ctc2 %0, $1\n\tctc2 %0, $2" : : "r"(packed_probe_end));
            __asm__ volatile ("c2 0x406012");
            __asm__ volatile ("lwc2 $2, %0" : : "m"(*(unsigned int *)&p->neg_dz));
            __asm__ volatile ("ctc2 %0, $9\n\tctc2 %0, $10" : : "r"(packed_probe_end));
            packed_probe_start = *(unsigned int *)&p[1].lx0;
            packed_probe_end = *(unsigned int *)&p[1].lz1;
            __asm__ volatile ("mfc2 %0, $27" : "=r"(mac3));
            __asm__ volatile ("mfc2 %0, $25" : "=r"(mac1));
            __asm__ volatile ("mfc2 %0, $26" : "=r"(mac2));
            __asm__ volatile ("c2 0x42e012");
            a = mac1 - mac3;
            mac3 = mac2 - mac3;
            intersection_denominator = a - mac3;
            b = a | intersection_denominator;
            if ((a ^ mac3) < 0 && b >= 0) {
                int probe_mac2, probe_mac1, probe_mac3;
                __asm__ volatile ("mfc2 %0, $26" : "=r"(probe_mac2));
                __asm__ volatile ("mfc2 %0, $25" : "=r"(probe_mac1));
                __asm__ volatile ("mfc2 %0, $27" : "=r"(probe_mac3));
                b = probe_mac1 - probe_mac2;
                probe_mac2 = probe_mac3 - probe_mac2;
                if ((b ^ probe_mac2) < 0) {
                    hit_fraction_q12 = ((long long)a << 12) / intersection_denominator;
                    if (hit_fraction_q12 < p->hit.fraction_q12) {
                        p->hit.fraction_q12 = hit_fraction_q12;
                        p->hit_normal_x = edge->direction_xz[1];
                        p->hit_normal_z = -edge->direction_xz[0];
                    }
                }
            }
        } while (++p != end);
        edge++;
    }
}

/* Choose the closest node center by weighted coordinate differences and refine positive sector indices against the boundary planes. Return -1 for an empty list. */
int find_nearest_track_sector(struct TrackNodeList *list, struct Vec3 *pos)
{
    struct TrackNode **p = list->nodes;
    unsigned int best_dist = 0xffffffff;
    int best_sector = -1;
    struct TrackNode **end = p + list->count;
    int sector_number = 0;

    while (1) {
        struct Vec3 *node_center;
        int dx, dy, dz, delta_z_or_swap;
        unsigned int swap_component, approx_distance;
        if (p == end)
            break;
        node_center = &(*p)->center;
        dx = node_center->x - pos->x;
        dy = node_center->y - pos->y;
        delta_z_or_swap = node_center->z - pos->z;
        if (dx < 0) dx = -dx;
        dz = delta_z_or_swap;
        if (dy < 0) dy = -dy;
        if (dz < 0) dz = -dz;
        if ((unsigned int)dx < (unsigned int)dy) { delta_z_or_swap = dx; dx = dy; dy = delta_z_or_swap; }
        if ((unsigned int)dx < (unsigned int)dz) { swap_component = dx; dx = dz; dz = swap_component; }
        if ((unsigned int)dy < (unsigned int)dz) { swap_component = dy; dy = dz; dz = swap_component; }
        approx_distance = (unsigned int)dx + ((unsigned int)dy >> 1) + ((unsigned int)dz >> 2);
        if (approx_distance < best_dist) {
            best_dist = approx_distance;
            best_sector = sector_number;
        }
        sector_number++;
        p++;
    }
    if (best_sector > 0) {
        best_sector = resolve_track_sector(list, best_sector, pos);
    }
    return best_sector;
}

int resolve_track_sector(list, index, pos)
    struct TrackNodeList *list;
    int index;
    struct Vec3 *pos;
{
    struct TrackNode *node, *next, *start;
    int start_index;

    node = list->nodes[index];
    while (node != 0) {
        if (point_on_or_in_front_of_plane((struct Plane *)node, pos))
            break;
        index = node->prev_index;
        node = node->prev;
    }
    if (node != 0) {
        start_index = index;
        start = node;
        next = node->next;
        while (next != 0) {
            int side = point_on_or_in_front_of_plane((struct Plane *)next, pos);
            side ^= 1;
            if (side)
                break;
            if (start == next) {
                index = start_index;
                break;
            }
            index = node->next_index;
            node = next;
            next = next->next;
        }
    }
    return index;
}

static void query_nearby_track_surface(struct TrackNodeList *list, int index, struct SurfaceQuery *query)
{
    struct TrackNode *node, *prev, *next;
    struct GridFace *face;
    int search_steps_remaining;
    struct Vec3 *pos = &query->pos;
    unsigned int surface_flags;

    node = list->nodes[index];
    face = find_track_face_at_position((struct GridOwner *)node, pos);
    if (face != 0) {
    found:
        surface_flags = face->last_vertex_and_surface_flags;
        query->surface.word = 0;
        query->surface.bytes[0] = surface_flags >> 28;
        query->surface.bytes[1] = (surface_flags >> 23) & 3;
        query->surface.bytes[2] = (surface_flags >> 25) & 3;
        query->height = interpolate_track_face_height(node, face, pos);
        return;
    }
    search_steps_remaining = 8;
    prev = node->prev;
    next = node->next;
    do {
        node = prev;
        face = find_track_face_at_position((struct GridOwner *)node, pos);
        if (face != 0)
            goto found;
        node = next;
        face = find_track_face_at_position((struct GridOwner *)node, pos);
        if (face != 0)
            goto found;
        prev = prev->prev;
        next = next->next;
    } while (--search_steps_remaining != 0);
    query->surface.word = 0;
    query->surface.bytes[0] = 7;
    query->surface.bytes[1] = 4;
    query->height = 0x7fffffff;
}

static int interpolate_track_distance(struct TrackNodeList *list, int index, struct Vec3 *pos)
{
    struct Vec3 rel;
    struct Vec3 *r = &rel;
    struct Vec3 *sector_origin, *next_sector_origin;
    struct TrackNode *node, *next;
    int distance_from_plane, distance_to_next_plane, plane_distance_sum, sector_fraction;
    int distance, course_length, result;

    index = resolve_track_sector(list, index, pos);
    node = list->nodes[index];
    next = node->next;
    sector_origin = &node->origin;
    r->x = pos->x - sector_origin->x;
    r->y = pos->y - sector_origin->y;
    r->z = pos->z - sector_origin->z;
    distance_from_plane = vec3_dot_svector(r, &node->normal);
    distance_from_plane = ((long long)distance_from_plane * node->current_plane_scale_q12) >> 12;
    next_sector_origin = &next->origin;
    r->x = next_sector_origin->x - pos->x;
    r->y = next_sector_origin->y - pos->y;
    r->z = next_sector_origin->z - pos->z;
    distance_to_next_plane = vec3_dot_svector(r, &next->normal);
    distance_to_next_plane = ((long long)distance_to_next_plane * node->next_plane_scale_q12) >> 12;
    plane_distance_sum = distance_to_next_plane + distance_from_plane;
    if (plane_distance_sum != 0)
        sector_fraction = ((long long)distance_from_plane << 12) / plane_distance_sum;
    else
        sector_fraction = 0;
    distance = node->distance;
    course_length = list->length;
    result = next->distance - distance;
    if (result > course_length)
        result -= course_length;
    else if (result < 0)
        result += course_length;
    result = distance + (int)(((long long)result * sector_fraction) >> 12);
    if (result > course_length)
        result -= course_length;
    else if (result < 0)
        result += course_length;
    return result;
}

int race_resolve_track_sector(RaceState *race, int index, struct Vec3 *pos)
{
    CourseState *course = &race->course;
    struct Vec3 p = *pos;
    p.z = -p.z;
    return resolve_track_sector(course->track_nodes, index, &p);
}

void race_query_track_surface(void *state, void *data)
{
    RaceState *race = state;
    struct SurfaceQuery *query = data;
    CourseState *course = &race->course;
    struct SurfaceQuery track_query = *query;
    unsigned short sector;
    track_query.pos.z = -track_query.pos.z;
    sector = resolve_track_sector(course->track_nodes, track_query.sector, &track_query.pos);
    track_query.sector = sector;
    query_nearby_track_surface(course->track_nodes, sector, &track_query);
    track_query.pos.z = -track_query.pos.z;
    *query = track_query;
}


typedef struct {
    unsigned char pad_0x0[4];
    unsigned int field_0x4;
    unsigned int field_0x8;
} TrackWallProbeSet;

/* Update the sector hint and return race-space height, preserving the no-surface sentinel 0x7fffffff. */
int race_query_track_surface_height(RaceState *race, int race_space_x, int race_space_z, int race_space_y, unsigned int *sector_in_out)
{
    struct SurfaceQuery surface_query;
    int track_height;

    surface_query.sector = *sector_in_out;
    surface_query.pos.x = race_space_x << 4;
    surface_query.pos.y = race_space_y << 4;
    surface_query.pos.z = race_space_z << 4;
    race_query_track_surface(race, &surface_query);
    *sector_in_out = surface_query.sector;
    track_height = surface_query.height;
    if (track_height != 0x7fffffff)
        track_height >>= 4;
    return track_height;
}

/* Search nearby sectors for the earliest wall hit on each of four race-space probes. A Q12 fraction of 4096 denotes no earlier hit. */
void race_find_nearest_track_wall_hits(RaceState *race, int start_sector_index, struct WallProbe *probes)
{
    struct ProbeSet { struct WallProbe p[4]; } local;
    struct TrackNode *start_node, *backward_node, *forward_node;
    CourseState *course;
    int input_probe_index, search_depth, output_probe_index, backward_search_distance, forward_search_distance;

    local = *(struct ProbeSet *)probes;
    for (input_probe_index = 0; input_probe_index < 4; input_probe_index++) {
        struct WallProbe *p = &local.p[input_probe_index];
        p->z0 = -p->z0;
        p->z1 = -p->z1;
        p->hit.fraction_q12 = 4096;
    }
    course = &race->course;
    start_node = ((struct TrackNodeList *)course->track_nodes)->nodes[start_sector_index];
    test_track_node_wall_probes(start_node, local.p);
    forward_search_distance = backward_search_distance = 0;
    backward_node = start_node->prev;
    forward_node = start_node->next;
    for (search_depth = 0; ; search_depth++) {
        struct TrackNode *adjacent_node;
        int search_complete;
        if (search_depth >= 8) break;
        search_complete = 1;
        if (backward_search_distance < 0x100000) {
            struct Vec3 *a, *b;
            int dx, dy, dz;
            unsigned int delta_z;
            test_track_node_wall_probes(backward_node, local.p);
            adjacent_node = backward_node;
            backward_node = adjacent_node->prev;
            a = &backward_node->origin;
            b = &adjacent_node->origin;
            dx = a->x - b->x;
            dy = a->y - b->y;
            delta_z = a->z - b->z;
            if (dx < 0) dx = -dx;
            if (dy < 0) dy = -dy;
            dz = delta_z;
            if (dz < 0) dz = -dz;
            if ((unsigned)dx < (unsigned)dy) { unsigned int t = dx; dx = dy; dy = t; }
            if ((unsigned)dx < (unsigned)dz) { unsigned int t = dx; dx = dz; dz = t; }
            if ((unsigned)dy < (unsigned)dz) { unsigned int t = dy; dy = dz; dz = t; }
            backward_search_distance += (unsigned)dx + ((unsigned)dy >> 1) + ((unsigned)dz >> 2);
            search_complete = 0;
        }
        if (forward_search_distance < 0x100000) {
            struct Vec3 *a, *b;
            int dx, dy, dz;
            unsigned int delta_z;
            test_track_node_wall_probes(forward_node, local.p);
            adjacent_node = forward_node->next;
            a = &forward_node->origin;
            b = &adjacent_node->origin;
            dx = a->x - b->x;
            dy = a->y - b->y;
            delta_z = a->z - b->z;
            if (dx < 0) dx = -dx;
            if (dy < 0) dy = -dy;
            dz = delta_z;
            if (dz < 0) dz = -dz;
            if ((unsigned)dx < (unsigned)dy) { unsigned int t = dx; dx = dy; dy = t; }
            if ((unsigned)dx < (unsigned)dz) { unsigned int t = dx; dx = dz; dz = t; }
            if ((unsigned)dy < (unsigned)dz) { unsigned int t = dy; dy = dz; dz = t; }
            forward_search_distance += (unsigned)dx + ((unsigned)dy >> 1) + ((unsigned)dz >> 2);
            forward_node = adjacent_node;
            search_complete = 0;
        }
        if (search_complete) break;
    }
    for (output_probe_index = 0; output_probe_index < 4; output_probe_index++) {
        struct WallProbe *p = &local.p[output_probe_index];
        p->z0 = -p->z0;
        p->z1 = -p->z1;
        p->hit_normal_z = -p->hit_normal_z;
    }
    *(struct ProbeSet *)probes = local;
}

/* Convert the race-space position to track space and interpolate its distance along the course. */
int race_interpolate_distance_along_track(RaceState *race, int sector_hint, struct Vec3 *race_space_position)
{
    CourseState *course = &race->course;
    struct Vec3 track_position = *race_space_position;
    track_position.z = -track_position.z;
    return interpolate_track_distance(course->track_nodes, sector_hint, &track_position);
}
