#include "render/view_buffers.h"

void ot_pool_init(ViewOtPool *pool, void *buffer, unsigned int size)
{
    pool->ot_buf = buffer;
    pool->ot_total = size / 4;
    pool->extra[0] = 0;
    ot_pool_reset(pool);
}

void ot_pool_add_layer(ViewOtPool *pool, void *layer_node)
{
    ViewOtLayer *node = layer_node;
    ViewOtLayer *prev = 0;
    ViewOtLayer *next = pool->layers;
    int key = (unsigned short)node->min_ot;
    ViewOtLayer *cur;

    while ((cur = next) != 0) {
        next = cur->next;
        if (key < (unsigned short)cur->min_ot)
            break;
        prev = cur;
    }
    node->next = 0;
    if (prev == 0)
        pool->layers = node;
    else
        prev->next = node;
}

void ot_pool_reset(ViewOtPool *pool)
{
    pool->layers = 0;
    pool->active_count = 0;
    pool->ot_offset = 0;
}

void ot_pool_bind_layers(ViewOtPool *pool)
{
    ViewOtLayer *next = pool->layers;
    unsigned int *words = pool->ot_head;
    ViewOtLayer *group;

    while ((group = next) != 0) {
        next = group->next;
        group->ot = words;
        words += (unsigned short)group->max_ot;
    }
}
