#ifndef PROJECTION_API_H
#define PROJECTION_API_H

#ifdef __cplusplus
extern "C" {
#endif

struct ProjectionBounds;
void projection_set_bounds(struct ProjectionBounds *view, int left, int right, int bottom, int top, int distance, ...);

#ifdef __cplusplus
}
#endif

#endif
