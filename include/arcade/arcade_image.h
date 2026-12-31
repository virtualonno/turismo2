#ifndef ARCADE_IMAGE_H
#define ARCADE_IMAGE_H

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include "render/resident_render_api.h"

typedef RECT ArcadeImageRect;
struct ArcadeImageBlock { int size; ArcadeImageRect rect; };

#endif
