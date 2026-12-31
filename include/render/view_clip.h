#ifndef VIEW_CLIP_H
#define VIEW_CLIP_H

#include "render/view_buffers.h"

#ifdef __cplusplus
extern "C" {
#endif

void gpu_start_linked_list_dma(unsigned int address);
void ot_layer_set_clip(ViewOtLayer *layer, ViewRect *rect);

#ifdef __cplusplus
}
#endif

#endif
