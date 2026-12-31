#ifndef RACE_TRACK_NODES_H
#define RACE_TRACK_NODES_H

#include "race/camera_path.h"

struct TrackNodeList;
struct SurfaceQuery;
struct WallProbe;

int find_nearest_track_sector(struct TrackNodeList *list, Vec3i *pos);
int resolve_track_sector(struct TrackNodeList *list, int index, Vec3i *pos);
void race_query_track_surface(RaceState *race, struct SurfaceQuery *query);
int race_query_track_surface_height(RaceState *race, int race_space_x, int race_space_z, int race_space_y, unsigned int *sector_in_out);
void race_find_nearest_track_wall_hits(RaceState *race, int start_sector_index, struct WallProbe *probes);
int race_interpolate_distance_along_track(RaceState *race, int sector_hint, Vec3i *race_space_position);

#endif
