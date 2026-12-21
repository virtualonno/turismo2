#ifndef RACE_TRACK_NODES_H
#define RACE_TRACK_NODES_H

#include "camera_path.h"

struct TrackNodeList;
struct SurfaceQuery;
struct WallProbe;

int find_nearest_track_sector(struct TrackNodeList *list, Vec3i *pos);
int resolve_track_sector(struct TrackNodeList *list, int index, Vec3i *pos);
void race_query_track_surface(RaceState *race, struct SurfaceQuery *query);
int race_query_track_surface_height(RaceState *race, int x, int z, int y, unsigned int *sector);
void race_find_nearest_track_wall_hits(RaceState *race, int index, struct WallProbe *probes);
int race_interpolate_distance_along_track(RaceState *race, int index, Vec3i *pos);

#endif
