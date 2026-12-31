#include "arcade/arcade_car_loader.h"
#include "arcade/arcade_entry.h"
#include "arcade/arcade_pair_state.h"
#include "render/texture_loader.h"
#include "../arcade_hooks_internal.h"

void on_pre_update__10ArcadeMenu(struct ArcadeStack *slot)
{
    int i;

    on_pre_update__11psxViewLoop(slot);
    if (slot->busy != 0) {
        slot->busy = slot->callback(slot->callback_arg, 1, 0);
    }
    texture_loader_upload_glyph_atlas((unsigned char *)g_arcade_title_ctx_ptr);
    for (i = 0;; i++) {
        struct ArcadeLoadState *item;
        if (i >= 2) {
            break;
        }
        item = slot->players[i];
        if ((signed char)item->palette_dirty != 0) {
            arcade_refresh_car_variant_palette((ArcadeCarVariantSelection *)item);
        }
    }
    for (i = 0; i < 2; i++) {
        if ((slot->update_count & 1) == i) {
            arcade_upload_pending_pair_images(&slot->pairs[i], slot->asset_pack_ready);
        }
    }
}

int arcade_try_register_callback(ArcadeCallbackSlot *slot, int callback_address, int callback_arg)
{
    if (slot->busy != 0) {
        return 0;
    }
    slot->busy = 1;
    slot->callback_fn = callback_address;
    slot->callback_arg = callback_arg;
    return 1;
}
