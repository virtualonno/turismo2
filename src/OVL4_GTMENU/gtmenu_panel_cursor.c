#include "gtmenu_panel_cursor.h"
#include "gtmenu_hooks.h"
#include "gtmenu_state_accessor.h"
#include "panel_sprite.h"
#include "game_state.h"
#include "gtmenu_actions.h"
#include "cursor_image.h"

struct GtMenuPanel {
    signed char active;
    int index, previous, older;
    int model_id, base_car_id;
    char pad18[16];
    char preview[1104];
    char animation[1];
};

void gtmenu_configure_panel(struct GtMenuPanel *panel, int model_id, int base_car_id, int color,
                            int garage_index, int use_wheels, int wheel_code, int garage_value)
{
    panel->model_id = model_id;
    panel->base_car_id = base_car_id;
    GTMenuInitPanelAnimationStyle(panel->animation);
    GTMenuLoadCarPreview(panel->preview, model_id, color, garage_index, use_wheels, wheel_code, garage_value);
}

void gtmenu_deactivate_panel_car_preview(struct GtMenuPanel *panel)
{
    GTMenuDeactivateCarPreview(panel->preview);
}

int gtmenu_get_older_panel_target(const struct GtMenuPanel *panel)
{
    return panel->older;
}

int GTMenuGetCursorReturnTarget(const struct GtMenuPanel *panel)
{
    return panel->previous;
}

unsigned int gtmenu_lookup_active_record_value(const struct GtMenuPanel *panel)
{
    if (!panel->active)
        return -1;
    return gtmenu_lookup_panel_key_value(panel->base_car_id);
}

extern int g_gtmenu_panel_entry_count;

static void *gtmenu_find_default_cursor_target(const struct GtMenuPanel *panel)
{
    int i;

    if (!panel->active)
        return 0;
    for (i = 0;; i++) {
        unsigned int *entry;

        if (i >= g_gtmenu_panel_entry_count)
            break;
        entry = GTMenuGetPanelEntry(i);
        if ((entry[2] >> 25) & 1)
            return entry;
    }
    return 0;
}

static short g_gtmenu_cursor_direction_vectors[10][2] = {
    { 0, 0 }, { 0, 0 }, { 0, -4096 }, { 0, 4096 }, { -4096, 0 }, { 4096, 0 },
    { 2896, -2896 }, { -2896, -2896 }, { 2896, 2896 }, { -2896, 2896 },
};
extern unsigned int GTMenuCheckPanelCursorEligibility(void *arg1);
extern int ComputeSquareRoot(unsigned x, int fraction);

static void *gtmenu_find_directional_cursor_target(unsigned char *list, int x, int y, int dir, void *exclude, int unused)
{
    struct MenuRect {
        short x0;
        short y0;
        short x1;
        short y1;
        unsigned char pad8[3];
        unsigned char flags;
    };
    int bestScore;
    void *best;
    int i;
    int dirX;
    int dirY;
    short *direction;

    if (*(signed char *)list == 0)
        return 0;

    bestScore = 0;
    best = 0;
    direction = (short *)((char *)g_gtmenu_cursor_direction_vectors + (dir << 2));
    dirX = direction[0];
    dirY = direction[1];

    for (i = 0;; i++) {
        struct MenuRect *r;
        struct MenuRect *item;
        int skip;
        int ok;
        int dx, dy, dist, nx, ny, dot, invDist, score;

        if (i >= g_gtmenu_panel_entry_count)
            break;
        item = GTMenuGetPanelEntry(i);
        r = item;
        if (item == exclude)
            continue;
        skip = !(item->flags & 1) && !((unsigned int (*)(void *))GTMenu_IsPanelItemEligible)(item);
        if (skip)
            continue;
        ok = GTMenuCheckPanelCursorEligibility(r) == 1;
        if (!ok)
            continue;

        dx = ((r->x0 + r->x1) >> 1) - x;
        dy = ((r->y0 + r->y1) >> 1) - y;
        dist = ComputeSquareRoot(dx * dx + dy * dy, 0);
        if (dist == 0)
            continue;

        nx = (dx << 12) / dist;
        ny = (dy << 12) / dist;
        dot = ((dirX * nx) >> 12) + ((dirY * ny) >> 12);
        invDist = 0x1000000 / dist;
        if (dot < 0)
            continue;

        dot = (dot * dot) >> 12;
        score = ((long long)invDist * (long long)dot) >> 12;
        if (score > bestScore) {
            bestScore = score;
            best = r;
        }
    }

    return best;
}

static unsigned int gtmenu_find_item_at_point(const struct GtMenuPanel *panel, int x, int y)
{
    int i;

    if (!panel->active)
        return 0;
    for (i = 0;; i++) {
        short *r;

        if (i >= g_gtmenu_panel_entry_count)
            break;
        r = GTMenuGetPanelEntry(i);
        if (((unsigned int (*)())GTMenu_IsPanelItemEligible)(r) != 0
            && (r[0] < x & x < r[2]) && (r[1] < y & y < r[3]))
            return (unsigned int)r;
    }
    return 0;
}

void gtmenu_clear_record_type_and_price(GtMenuRecord *rec)
{
    rec->type = 0;
    rec->price = 0;
}

void gtmenu_clear_record_type(GtMenuRecord *rec)
{
    rec->type = 0;
}

unsigned int GTMenu_GetCarSalePrice(int car_id);

extern unsigned char g_race_block_base;
void gtmenu_set_garage_car_record(GtMenuRecord *rec, int index)
{
    unsigned char *base = &g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(15476 + base);

    rec->sale_index = index;
    rec->type = 6;
    rec->price = GTMenu_GetCarSalePrice(garage->entries[rec->sale_index].car_id);
}

void gtmenu_set_type7_record(GtMenuRecord *rec, int index)
{
    rec->switch_index = index;
    rec->type = 7;
}

void gtmenu_set_car_purchase_record(GtMenuRecord *rec, unsigned int id, unsigned int price)
{
    rec->type = 1;
    rec->car_id = id;
    if (!price)
        rec->price = ((int (*)(unsigned int))GTMenu_GetCarPurchasePrice)(id);
    else
        rec->price = price;
}

extern short g_gtmenu_current_garage_car_index;

void gtmenu_set_type5_record(GtMenuRecord *rec)
{
    int index = g_gtmenu_current_garage_car_index;
    rec->type = 5;
    rec->price = 0;
    rec->wheel_car_index = index;
}

void gtmenu_set_fixed_price_purchase_record(GtMenuRecord *rec, int wheel_code)
{
    rec->type = 5;
    rec->wheel_code = wheel_code;
    rec->price = 2000;
}

void gtmenu_set_current_car_part_record(GtMenuRecord *rec, int part)
{
    unsigned char *base = &g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(15476 + base);

    rec->part_car_index = garage->selected;
    rec->part_id = part;
    rec->type = 3;
    rec->price = GTMenu_GetCarPartPrice(garage->entries[rec->part_car_index].car_id, part);
}

unsigned short compute_car_max_power(void *spec, unsigned short *dyno);
unsigned int GetCarPartOwnershipStatus(unsigned int car, int part);
int buildCarSettingsFromRecord(void *record, void *out);
int buildCarSettingsTable(void *input, void *out);

void gtmenu_compute_part_power_preview(GtMenuRecord *rec, int part)
{
    unsigned char *base = &g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(base + 15476);
    int index = garage->selected;
    GarageEntry *car = &garage->entries[index];
    unsigned char spec[448];
    unsigned short dyno[54];
    CarRecord setup;
    unsigned char refs[200];

    rec->price = GTMenu_GetCarPartPrice(car->car_id, part);
    rec->ownership = GetCarPartOwnershipStatus(car, part);
    setup = *(CarRecord *)GTMenu_GetCarSetup();
    buildCarSettingsFromRecord(&setup, spec);
    compute_car_max_power(spec, dyno);
    rec->current_power = dyno[0];
    rec->preview_power = -1;
    if (rec->price >= 0) {
        GTMenu_GetCarPartSettingRefs(index, part, 0, refs);
        buildCarSettingsTable(refs, spec);
        compute_car_max_power(spec, dyno);
        rec->preview_power = dyno[0];
    }
}

struct GTMenu;
extern struct GTMenu *g_current_gt_menu;

int gtmenu_reset_transaction_stage_and_check_sale(GtMenuRecord *rec)
{
    int result = 0;

    switch (rec->type) {
    case 0:
        break;
    case 6:
        rec->type = 6;
        result = 1;
        break;
    case 7:
        rec->type = 7;
        break;
    case 1:
    case 2:
        rec->type = 1;
        break;
    case 3:
    case 4:
        rec->type = 3;
        break;
    case 5:
        rec->type = 5;
        break;
    }
    return result;
}

void gtmenu_reset_transaction_stage(GtMenuRecord *rec)
{
    switch (rec->type) {
    case 6:
        rec->type = 6;
        break;
    case 1:
    case 2:
        rec->type = 1;
        break;
    case 3:
    case 4:
        rec->type = 3;
        break;
    case 5:
        rec->type = 5;
        break;
    }
}

extern int GTMenu_PurchaseGarageCarSetup(int, unsigned int, int, int);

int gtmenu_execute_transaction_stage(GtMenuRecord *rec)
{
    unsigned char *base = &g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(base + 0x3c74);
    int next = 0;
    int result = 0;
    int index;

    switch (rec->type) {
    case 6:
        GTMenu_SellGarageCar(rec->sale_index, 0);
        next = 6;
        result = 0x8000001c;
        break;
    case 1:
        GTMenu_PurchaseCar(rec->car_id, rec->variant, rec->price, 0);
        if (garage->selected >= 0) {
            next = 2;
            result = 0x80000008;
        } else {
            index = garage->count;
            --index;
            garage->selected = index;
            GTMenuLoadGarageCarByRow(index, 0);
            next = 1;
            result = 0x80000004;
        }
        break;
    case 2:
        index = garage->count;
        --index;
        garage->selected = index;
        GTMenuLoadGarageCarByRow(index, 0);
        next = 1;
        result = 0x80000005;
        break;
    case 3:
        GTMenu_PurchaseCarPart(rec->part_car_index, rec->part_id, 0);
        switch (rec->part_id) {
        case 7: case 9: case 32:
            GTMenu_InstallCarPart(rec->part_car_index, rec->part_id, 0, rec->variant);
            next = 3;
            result = 0x80000006;
            break;
        case 18: case 19: case 20: case 34:
            GTMenu_InstallCarPart(rec->part_car_index, rec->part_id, 0, rec->variant);
            next = 3;
            result = 0x8000001f;
            break;
        default:
            next = 4;
            result = 0x80000007;
        }
        break;
    case 4:
        GTMenu_InstallCarPart(rec->part_car_index, rec->part_id, 0, rec->variant);
        next = 3;
        switch (rec->part_id) {
        case 6: case 16: case 17:
        case 26: case 27: case 28: case 29: case 30: case 31:
        case 46: case 47: case 48: case 49:
            result = 0x80000009;
            break;
        default:
            result = 0;
        }
        break;
    case 5:
        GTMenu_PurchaseGarageCarSetup(rec->wheel_car_index, rec->wheel_code, rec->price, 0);
        result = 0;
        break;
    }
    GTMenuBuildCurrentCarSettings();
    rec->type = next;
    return result;
}

int gtmenu_evaluate_transaction_action(GtMenuRecord *rec)
{
    unsigned char *base = &g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(15476 + base);
    int result = 0;

    switch (rec->type) {
    case 5:
        if (!rec->price)
            return 0;
        if (rec->wheel_car_index < 0)
            result = 0x80000002;
        else {
            switch (GTMenu_CheckPurchaseAmount(rec->price, 0)) {
            case -1: result = 0x80000001; break;
            case 1: result = 0x80000020; break;
            }
        }
        break;
    case 6:
        result = rec->sale_index < 0 ? 0x80000002 : 0x8000000d;
        break;
    case 7: {
        int index = rec->switch_index;
        result = 0x80000005;
        garage->selected = index;
        GTMenuLoadGarageCarByRow(rec->switch_index, 0);
        break;
    }
    case 1:
        switch (GTMenu_CheckCarPurchase(rec->car_id, rec->price, 0)) {
        case -2: result = 0x8000000e; break;
        case -1: result = 0x80000001; break;
        case 1: result = 0x80000000; break;
        }
        break;
    case 3:
        if (rec->part_car_index < 0)
            result = 0x80000002;
        else {
            switch (GTMenu_CheckPartPurchase(rec->part_car_index, rec->part_id, 0)) {
            case -5: result = 0x8000000f; break;
            case -6: result = 0x80000010; break;
            case -7: result = 0x80000011; break;
            case -8: result = 0x80000019; break;
            case -3: result = 0x80000003; break;
            case -1: result = 0x80000001; break;
            case 1:
                switch (rec->part_id) {
                case 7: case 9: case 18: case 19: case 20: case 32: case 34:
                    result = 0x8000000b;
                    break;
                default:
                    result = 0x80000020;
                    break;
                }
                break;
            }
        }
        break;
    }
    return result;
}

void gtmenu_init_cursor(MenuCursor *cursor)
{
    cursor->drawX = cursor->prevX = cursor->x = 256;
    cursor->drawY = cursor->prevY = cursor->y = 252;
    cursor->state = 0;
    cursor->fx = 0;
    cursor->fy = 0;
    cursor->vx = 0;
    cursor->vy = 0;
    cursor->frame = 0;
    cursor->target = 0;
}

static void gtmenu_start_blocked_cursor_bounce(MenuCursor *cursor, int dir)
{
    int vx = 0;
    int vy = 0;

    cursor->drawX = cursor->x;
    cursor->drawY = cursor->y;
    cursor->fx = cursor->drawX << 8;
    cursor->fy = cursor->drawY << 8;
    switch (dir) {
    case 4:
        vx = 10000000;
        break;
    case 7:
        vx = 10000000;
        vy = 10000000;
        break;
    case 6:
        vx = -10000000;
        vy = 10000000;
        break;
    case 2:
        vy = 10000000;
        break;
    case 5:
        vx = -10000000;
        break;
    case 8:
        vx = -10000000;
        vy = -10000000;
        break;
    case 9:
        vx = 10000000;
        vy = -10000000;
        break;
    case 3:
        vy = -10000000;
        break;
    }
    cursor->vx = vx;
    cursor->vy = vy;
}


/* Updates Q8 fixed-point cursor glide physics, directional target lookup across
 * panel widgets, blocked-edge bounce animations, and confirm/cancel actions. */
void gtmenu_update_cursor(MenuCursor *cursor, unsigned char *menu, int allow)
{
    int *input = (int *)(menu + 376);
    int buttons, held, dir;
    short *target;
    int ax, ay, vx, vy;

    if (++cursor->frame > 64)
        cursor->frame = 0;
    if (!cursor->state) {
        cursor->drawX = cursor->x;
        cursor->drawY = cursor->y;
        cursor->vx = 0;
        cursor->vy = 0;
        cursor->fx = cursor->drawX << 8;
        cursor->fy = cursor->drawY << 8;
    }
    if (cursor->state < 2) {
        buttons = input[1] | input[3];
        held = input[0];
        if (!allow)
            buttons = held = 0;
        dir = 0;
        if (buttons & 0x10) dir = 7;
        if (buttons & 0x20) dir = 9;
        if (buttons & 0x1000) dir = 6;
        if (buttons & 0x2000) dir = 8;
        if (buttons & 1) {
            dir = 2;
            if (held & 4) dir = 7;
            if (held & 8) dir = 6;
        }
        if (buttons & 2) {
            dir = 3;
            if (held & 4) dir = 9;
            if (held & 8) dir = 8;
        }
        if (buttons & 4) {
            dir = 4;
            if (held & 1) dir = 7;
            if (held & 2) dir = 9;
        }
        if (buttons & 8) {
            dir = 5;
            if (held & 1) dir = 6;
            if (held & 2) dir = 8;
        }
        if (dir) {
            target = gtmenu_find_directional_cursor_target(menu + 764, cursor->x, cursor->y, dir, cursor->target, 1);
            cursor->inputDir = dir;
            if (!target) {
                PlayMenuSound(0);
                gtmenu_start_blocked_cursor_bounce(cursor, dir);
                cursor->prevX = cursor->x;
                cursor->prevY = cursor->y;
                dir = 1;
            } else {
                PlayMenuSound(5);
                cursor->prevX = cursor->x;
                cursor->prevY = cursor->y;
                cursor->x = (target[0] + target[2]) >> 1;
                cursor->y = (target[1] + target[3]) >> 1;
                cursor->target = target;
                cursor->frame = 0;
            }
            cursor->moveDir = dir;
            cursor->state = 8;
        }
    }
    if (cursor->state && --cursor->state >= 6) {
        buttons = input[0];
        if (!allow)
            buttons = 0;
        dir = cursor->inputDir;
        switch (dir) {
        case 2:
            if (buttons & 4) dir = 7;
            if (buttons & 8) dir = 6;
            break;
        case 3:
            if (buttons & 4) dir = 9;
            if (buttons & 8) dir = 8;
            break;
        case 4:
            if (buttons & 1) dir = 7;
            if (buttons & 2) dir = 9;
            break;
        case 5:
            if (buttons & 1) dir = 6;
            if (buttons & 2) dir = 8;
            break;
        }
        if (dir != cursor->inputDir) {
            target = gtmenu_find_directional_cursor_target(menu + 764, cursor->prevX, cursor->prevY, dir, 0, 1);
            if (target) {
                cursor->moveDir = dir;
                cursor->inputDir = dir;
                cursor->x = (target[0] + target[2]) >> 1;
                cursor->y = (target[1] + target[3]) >> 1;
                cursor->target = target;
                cursor->frame = 0;
            } else if (cursor->moveDir == 1) {
                gtmenu_start_blocked_cursor_bounce(cursor, dir);
                cursor->prevX = cursor->x;
                cursor->prevY = cursor->y;
            }
        }
    }
    ax = (((cursor->x << 8) - cursor->fx) * 2500 - cursor->vx * 110) / 60;
    ay = (((cursor->y << 8) - cursor->fy) * 2500 - cursor->vy * 110) / 60;
    vx = cursor->vx + ax * 100 / 180;
    vy = cursor->vy + ay * 100 / 180;
    cursor->vx = vx;
    cursor->vy = vy;
    cursor->fx += vx / 60;
    cursor->fy += vy / 60;
    cursor->drawX = cursor->fx / 256;
    cursor->drawY = cursor->fy / 256;
    buttons = input[1];
    if (!allow)
        buttons = 0;
    if ((buttons & 0xa00) && cursor->target && gtmenu_handle_panel_action(menu, (unsigned int *)cursor->target, ((unsigned)buttons >> 9) & 1))
        return;
    if (buttons & 0x500)
        gtmenu_handle_panel_cancel(menu);
}

void gtmenu_refresh_cursor_target(MenuCursor *cursor)
{
    cursor->target = gtmenu_find_default_cursor_target((struct GtMenuPanel *)((char *)g_current_gt_menu + 764));
    if (cursor->target == 0) {
        cursor->target = (short *)gtmenu_find_item_at_point((struct GtMenuPanel *)((char *)g_current_gt_menu + 764), cursor->x, cursor->y);
    } else {
        cursor->prevX = cursor->x;
        cursor->prevY = cursor->y;
        cursor->x = (cursor->target[0] + cursor->target[2]) >> 1;
        cursor->y = (cursor->target[1] + cursor->target[3]) >> 1;
        cursor->state = 8;
    }
    cursor->frame = 0;
}

void gtmenu_set_cursor_target(MenuCursor *cursor, short *target)
{
    cursor->target = target;
    cursor->prevX = cursor->x;
    cursor->prevY = cursor->y;
    cursor->x = (cursor->target[0] + cursor->target[2]) >> 1;
    cursor->y = (cursor->target[1] + cursor->target[3]) >> 1;
    cursor->state = 8;
    cursor->frame = 0;
}


extern struct CursorImage g_gtmenu_cursor_images[2];
extern struct PanelSprite *ot_alloc_sprite(void *, unsigned);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *, int);

void gtmenu_draw_cursor(MenuCursor *cursor, unsigned long *draw)
{
    struct CursorImage *image = g_gtmenu_cursor_images;
    struct PanelSprite *sprite;

    if (cursor->target)
        ++image;
    sprite = ot_alloc_sprite(draw, 0x808080);
    sprite->xy = cursor->drawX + ((unsigned)cursor->drawY << 16);
    sprite->uv = image->uv;
    sprite->size = image->size;
    gpu_alloc_draw_mode(draw, image->page);
}
