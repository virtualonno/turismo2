#ifndef RACE_TRACK_NODES_H
#define RACE_TRACK_NODES_H

#include "camera_path.h"

struct TrackNodeList;
struct Vec3;
struct WallProbe;

int find_nearest_track_sector(struct TrackNodeList *list, struct Vec3 *pos);
int resolve_track_sector(struct TrackNodeList *list, int index, struct Vec3 *pos);
void race_query_track_surface(void *state, void *data);
int race_query_track_surface_height(RaceState *race, int x, int z, int y, unsigned int *sector);
void race_find_nearest_track_wall_hits(RaceState *race, int index, struct WallProbe *probes);
int race_interpolate_distance_along_track(RaceState *race, int index, struct Vec3 *pos);

#endif
