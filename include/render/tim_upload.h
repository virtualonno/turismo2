#ifndef TIM_UPLOAD_H
#define TIM_UPLOAD_H

#include <sys/types.h>
#include <libgte.h>
#include "rect.h"
#include <libgpu.h>

struct TimBlock;

#ifdef __cplusplus
extern "C" {
#endif

struct TimBlock *gpu_upload_tim_block_to_rect(struct TimBlock *tim_block, RECT *rect, ...);

#ifdef __cplusplus
}
#endif

#endif
