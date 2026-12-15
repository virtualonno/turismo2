#include "arcade_entry.h"
#include "arcade_pair_state.h"

typedef struct ArcadeSlot {
    char pad[0x70];
    char busy;
    int arg0;
    int arg1;
} ArcadeSlot;

extern void on_pre_update__11psxViewLoop(void *);
extern int g_arcade_title_ctx_ptr __attribute__((section(".bss")));
extern void texture_loader_upload_glyph_atlas(struct TextureState *state);

struct ArcadePreItem {
    char pad_00[33];
    signed char active;
};

struct ArcadePreSub {
    char pad_00[44];
};

struct ArcadePreSlot {
    char pad_00[112];
    signed char busy;
    int (*cb)(void *, int, int);
    void *cb_arg;
    char pad_7c[416];
    int frame;
    char pad_220[8];
    struct ArcadePreItem *items[2];
    char pad_230[8];
    int param;
    struct ArcadePreSub sub[2];
};

void on_pre_update__10ArcadeMenu(struct ArcadePreSlot *slot)
{
    int i;

    on_pre_update__11psxViewLoop(slot);
    if (slot->busy != 0) {
        slot->busy = slot->cb(slot->cb_arg, 1, 0);
    }
    texture_loader_upload_glyph_atlas((void *)g_arcade_title_ctx_ptr);
    for (i = 0;; i++) {
        struct ArcadePreItem *item;
        if (i >= 2) {
            break;
        }
        item = slot->items[i];
        if (item->active != 0) {
            arcade_refresh_car_variant_palette(item);
        }
    }
    for (i = 0; i < 2; i++) {
        if ((slot->frame & 1) == i) {
            arcade_upload_pending_pair_images(&slot->sub[i], slot->param);
        }
    }
}

int arcade_try_register_callback(ArcadeSlot *slot, int callback_address, int arg1)
{
    if (slot->busy != 0) {
        return 0;
    }
    slot->busy = 1;
    slot->arg0 = callback_address;
    slot->arg1 = arg1;
    return 1;
}
