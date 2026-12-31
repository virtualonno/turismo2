#include "race_ui/arcade_race_loop.h"

#include "race/race_fade_pool.h"

short g_race_fade_decay_scales_q12[16] = {
    4096, 5120, 6144, 8192, 5120, 6144, 8192, 4096, 6144, 8192, 4096, 5120, 8192, 4096, 5120, 6144,
};

extern "C" void race_replay_reset(void *replay)
{
    RaceFadePool *pool = (RaceFadePool *)replay;
    int i;

    memset(pool->entries, 0, sizeof(SpriteEntry) * 256);
    for (i = 0; i < 256; i++) {
        pool->entries[i].next = i + 1;
    }
    pool->entries[255].next = -1;
    pool->active = -1;
    pool->value_step = 1092;
    pool->decay_rate[0] = 144;
    pool->decay_rate[1] = 72;
    pool->free = 0;
    pool->pos_step = 8;
}

extern "C" SpriteEntry *race_fade_pool_alloc_entry(RaceFadePool *pool, int kind)
{
    int i = pool->free;
    SpriteEntry *e;
    int head;
    int scale;
    int interval;

    if (i < 0) {
        return 0;
    }
    interval = g_game_state.get_config()->frame_interval;
    if (interval < 2) {
        return 0;
    }
    e = &pool->entries[i];
    head = pool->active;
    pool->active = i;
    pool->free = e->next;
    e->next = head;
    e->kind = kind;
    scale = g_race_fade_decay_scales_q12[pool->phase];
    if (kind) {
        e->decay = pool->decay_rate[1] * scale >> 12;
    } else {
        e->decay = pool->decay_rate[0] * scale >> 12;
    }
    if (++pool->phase == 16) {
        pool->phase = 0;
    }
    return e;
}

extern "C" void race_replay_step(void *replay)
{
    RaceFadePool *pool = (RaceFadePool *)replay;
    int prev = -1;
    int i = pool->active;
    while (i >= 0) {
        SpriteEntry *base = (SpriteEntry *)pool + i;
        int next = base[1].next;
        SpriteEntry *e = base + 1;
        int step = pool->value_step;
        int size = pool->pos_step;
        int alive;
        e->brightness -= e->decay;
        if (e->brightness < 0) {
            alive = 0;
        } else {
            e->y += step;
            e->size += size;
            alive = 1;
        }
        if (alive) {
            prev = i;
        } else {
            if (prev < 0)
                pool->active = next;
            else
                pool->entries[prev].next = next;
            pool->entries[i].next = pool->free;
            pool->free = i;
        }
        i = next;
    }
}

void race_ctx_clear_reset_flags(RaceContext *ctx)
{
    ctx->course_assets_loaded = 0;
    ctx->retry_reset_flag = 0;
    ctx->sound_bank_started = 0;
}

static inline RaceSimState *get_race_sim() { return &g_race_context.sim; }

void race_ctx_bind_view(RaceContext *ctx, RaceViewLoop *view)
{
    prim_buf_init(&view->m_prim_buf, ctx->raw_bytes() + 0xe5700, 0x38000);
    ot_pool_init(&view->m_ot_pool, ctx->raw_bytes() + 0xd4cd0, 0x10a30);
}

void race_ctx_setup_cars(RaceContext *ctx)
{
    int i;
    if (!ctx->retry_reset_flag) {
        ctx->retry_reset_flag = 1;
        race_setup_car_sound_banks((struct RaceSoundBankStartState *)ctx);
        race_prepare_car_render_resources((char *)&ctx->sim);
    }
    for (i = 0; i < g_game_state.get_config()->car_count; i++) {
        car_model_post_relocation_noop(ctx->car_model_slots[i], get_race_sim()->replay_flag != 0);
    }
}
