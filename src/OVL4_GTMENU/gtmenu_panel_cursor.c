#include "gtmenu_hooks_internal.h"
#include "menu/panel_sprite.h"
#include "menu/cursor_image.h"
#include "gtmenu/gtmenu_garage_parts_and_shop.h"
#include "gtmenu/gtmenu_panel_renderer_and_anim.h"

enum GtMenuRecordType {
    GT_MENU_RECORD_NONE = 0,
    GT_MENU_RECORD_CAR_PURCHASE = 1,
    GT_MENU_RECORD_CAR_APPEND = 2,
    GT_MENU_RECORD_PART_PURCHASE = 3,
    GT_MENU_RECORD_PART_INSTALL = 4,
    GT_MENU_RECORD_WHEEL_SETUP = 5,
    GT_MENU_RECORD_GARAGE_SALE = 6,
    GT_MENU_RECORD_GARAGE_SWITCH = 7
};

enum {
    GT_MENU_PART_KIND_BRAKE_OR_SUSPENSION = 6,
    GT_MENU_PART_KIND_TIRE_UPGRADE = 7,
    GT_MENU_PART_KIND_TURBO_UPGRADE = 9,
    GT_MENU_PART_KIND_DRIVESHAFT = 16,
    GT_MENU_PART_KIND_TRANSMISSION = 17,
    GT_MENU_PART_KIND_STAGE_ONE = 18,
    GT_MENU_PART_KIND_STAGE_TWO = 19,
    GT_MENU_PART_KIND_STAGE_THREE = 20,
    GT_MENU_PART_KIND_DRIVETRAIN = 26,
    GT_MENU_PART_KIND_ASC = 27,
    GT_MENU_PART_KIND_TCS = 28,
    GT_MENU_PART_KIND_WEIGHT_REDUCTION = 29,
    GT_MENU_PART_KIND_RACING_MOD = 30,
    GT_MENU_PART_KIND_BODY = 31,
    GT_MENU_PART_KIND_TIRE_PAIR = 32,
    GT_MENU_PART_KIND_RACING_MOD_MODEL = 34,
    GT_MENU_PART_KIND_DIRT_TIRE_FRONT = 46,
    GT_MENU_PART_KIND_DIRT_TIRE_REAR = 47,
    GT_MENU_PART_KIND_RACING_TIRE_FRONT = 48,
    GT_MENU_PART_KIND_RACING_TIRE_REAR = 49,
    GT_MENU_CHECK_PART_UNAVAILABLE = -8,
    GT_MENU_CHECK_MISSING_STAGE_THREE_PREREQUISITE = -7,
    GT_MENU_CHECK_MISSING_STAGE_TWO_PREREQUISITE = -6,
    GT_MENU_CHECK_MISSING_STAGE_ONE_PREREQUISITE = -5,
    GT_MENU_CHECK_ALREADY_OWNED = -3,
    GT_MENU_CHECK_CAR_UNAVAILABLE = -2,
    GT_MENU_CHECK_INSUFFICIENT_CREDITS = -1,
    GT_MENU_CHECK_ALLOWED = 1,
    GT_CURSOR_DIR_NONE = 0,
    GT_CURSOR_DIR_BLOCKED = 1,
    GT_CURSOR_DIR_UP = 2,
    GT_CURSOR_DIR_DOWN = 3,
    GT_CURSOR_DIR_LEFT = 4,
    GT_CURSOR_DIR_RIGHT = 5,
    GT_CURSOR_DIR_DOWN_LEFT = 6,
    GT_CURSOR_DIR_UP_LEFT = 7,
    GT_CURSOR_DIR_DOWN_RIGHT = 8,
    GT_CURSOR_DIR_UP_RIGHT = 9
};

void gtmenu_configure_panel(GTMenuScene *panel, int model_id, int base_car_id, int color,
                            int garage_index, int use_wheels, int wheel_code, int garage_value)
{
    panel->model_id = model_id;
    panel->base_car_id = base_car_id;
    GTMenuInitPanelAnimationStyle(&panel->camera);
    GTMenuLoadCarPreview(&panel->preview, model_id, color, garage_index, use_wheels, wheel_code, garage_value);
}

void gtmenu_deactivate_panel_car_preview(GTMenuScene *panel)
{
    GTMenuDeactivateCarPreview(&panel->preview);
}

int gtmenu_get_older_panel_target(const GTMenuScene *panel)
{
    return panel->older;
}

int GTMenuGetCursorReturnTarget(const GTMenuScene *panel)
{
    return panel->previous;
}

unsigned int gtmenu_lookup_active_record_value(const GTMenuScene *panel)
{
    if (!panel->active)
        return -1;
    return gtmenu_lookup_panel_key_value(panel->base_car_id);
}

static short *gtmenu_find_default_cursor_target(const GTMenuScene *panel)
{
    int i;

    if (!panel->active)
        return 0;
    for (i = 0;; i++) {
        unsigned int *entry;

        if (i >= g_gtmenu_panel_entry_count)
            break;
        entry = (unsigned int *)GTMenuGetPanelEntry(i);
        if ((entry[2] >> 25) & 1)
            return (short *)entry;
    }
    return 0;
}

static short g_gtmenu_cursor_direction_vectors[10][2] = {
    { 0, 0 }, { 0, 0 }, { 0, -4096 }, { 0, 4096 }, { -4096, 0 }, { 4096, 0 },
    { 2896, -2896 }, { -2896, -2896 }, { 2896, 2896 }, { -2896, 2896 },
};

static short *gtmenu_find_directional_cursor_target(unsigned char *list, int x, int y, int dir, short *exclude, int unused)
{
    int bestScore;
    short *best;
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
        struct GtMenuCursorRect *r;
        struct GtMenuCursorRect *item;
        int skip;
        int ok;
        int dx, dy, dist, nx, ny, dot, invDist, score;

        if (i >= g_gtmenu_panel_entry_count)
            break;
        item = (struct GtMenuCursorRect *)GTMenuGetPanelEntry(i);
        r = item;
        if ((short *)item == exclude)
            continue;
        skip = !(item->flags & 1) && !GTMenu_IsPanelItemEligible((unsigned int)item);
        if (skip)
            continue;
        ok = GTMenuCheckPanelCursorEligibility((struct GTMenuPanelCursorItem *)r) == 1;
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

static unsigned int gtmenu_find_item_at_point(const GTMenuScene *panel, int x, int y)
{
    int i;

    if (!panel->active)
        return 0;
    for (i = 0;; i++) {
        short *r;

        if (i >= g_gtmenu_panel_entry_count)
            break;
        r = GTMenuGetPanelEntry(i);
        if (GTMenu_IsPanelItemEligible((unsigned int)r) != 0
            && (r[0] < x & x < r[2]) && (r[1] < y & y < r[3]))
            return (unsigned int)r;
    }
    return 0;
}

void gtmenu_clear_record_type_and_price(GtMenuRecord *rec)
{
    rec->type = GT_MENU_RECORD_NONE;
    rec->price = 0;
}

void gtmenu_clear_record_type(GtMenuRecord *rec)
{
    rec->type = GT_MENU_RECORD_NONE;
}


void gtmenu_set_garage_car_record(GtMenuRecord *rec, int index)
{
    unsigned char *base = g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(15476 + base);

    rec->sale_index = index;
    rec->type = GT_MENU_RECORD_GARAGE_SALE;
    rec->price = GTMenu_GetCarSalePrice(garage->entries[rec->sale_index].car_id);
}

void gtmenu_set_type7_record(GtMenuRecord *rec, int index)
{
    rec->switch_index = index;
    rec->type = GT_MENU_RECORD_GARAGE_SWITCH;
}

void gtmenu_set_car_purchase_record(GtMenuRecord *rec, unsigned int id, unsigned int price)
{
    rec->type = GT_MENU_RECORD_CAR_PURCHASE;
    rec->car_id = id;
    if (!price)
        rec->price = GTMenu_GetCarPurchasePrice(id);
    else
        rec->price = price;
}

void gtmenu_set_type5_record(GtMenuRecord *rec)
{
    int index = g_gtmenu_current_garage_car_index;
    rec->type = GT_MENU_RECORD_WHEEL_SETUP;
    rec->price = 0;
    rec->wheel_car_index = index;
}

void gtmenu_set_fixed_price_purchase_record(GtMenuRecord *rec, int wheel_code)
{
    rec->type = GT_MENU_RECORD_WHEEL_SETUP;
    rec->wheel_code = wheel_code;
    rec->price = 2000;
}

void gtmenu_set_current_car_part_record(GtMenuRecord *rec, int part)
{
    unsigned char *base = g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(15476 + base);

    rec->part_car_index = garage->selected;
    rec->part_id = part;
    rec->type = GT_MENU_RECORD_PART_PURCHASE;
    rec->price = GTMenu_GetCarPartPrice(garage->entries[rec->part_car_index].car_id, part);
}

void gtmenu_compute_part_power_preview(GtMenuRecord *rec, int part)
{
    unsigned char *base = g_race_block_base;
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

int gtmenu_reset_transaction_stage_and_check_sale(GtMenuRecord *rec)
{
    int result = 0;

    switch (rec->type) {
    case GT_MENU_RECORD_NONE:
        break;
    case GT_MENU_RECORD_GARAGE_SALE:
        rec->type = GT_MENU_RECORD_GARAGE_SALE;
        result = 1;
        break;
    case GT_MENU_RECORD_GARAGE_SWITCH:
        rec->type = GT_MENU_RECORD_GARAGE_SWITCH;
        break;
    case GT_MENU_RECORD_CAR_PURCHASE:
    case GT_MENU_RECORD_CAR_APPEND:
        rec->type = GT_MENU_RECORD_CAR_PURCHASE;
        break;
    case GT_MENU_RECORD_PART_PURCHASE:
    case GT_MENU_RECORD_PART_INSTALL:
        rec->type = GT_MENU_RECORD_PART_PURCHASE;
        break;
    case GT_MENU_RECORD_WHEEL_SETUP:
        rec->type = GT_MENU_RECORD_WHEEL_SETUP;
        break;
    }
    return result;
}

void gtmenu_reset_transaction_stage(GtMenuRecord *rec)
{
    switch (rec->type) {
    case GT_MENU_RECORD_GARAGE_SALE:
        rec->type = GT_MENU_RECORD_GARAGE_SALE;
        break;
    case GT_MENU_RECORD_CAR_PURCHASE:
    case GT_MENU_RECORD_CAR_APPEND:
        rec->type = GT_MENU_RECORD_CAR_PURCHASE;
        break;
    case GT_MENU_RECORD_PART_PURCHASE:
    case GT_MENU_RECORD_PART_INSTALL:
        rec->type = GT_MENU_RECORD_PART_PURCHASE;
        break;
    case GT_MENU_RECORD_WHEEL_SETUP:
        rec->type = GT_MENU_RECORD_WHEEL_SETUP;
        break;
    }
}


int gtmenu_execute_transaction_stage(GtMenuRecord *rec)
{
    unsigned char *base = g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(base + 0x3c74);
    int next = GT_MENU_RECORD_NONE;
    int result = 0;
    int index;

    switch (rec->type) {
    case GT_MENU_RECORD_GARAGE_SALE:
        GTMenu_SellGarageCar(rec->sale_index, 0);
        next = GT_MENU_RECORD_GARAGE_SALE;
        result = 0x8000001c;
        break;
    case GT_MENU_RECORD_CAR_PURCHASE:
        GTMenu_PurchaseCar(rec->car_id, rec->variant, rec->price, 0);
        if (garage->selected >= 0) {
            next = GT_MENU_RECORD_CAR_APPEND;
            result = 0x80000008;
        } else {
            index = garage->count;
            --index;
            garage->selected = index;
            GTMenuLoadGarageCarByRow(index, 0);
            next = GT_MENU_RECORD_CAR_PURCHASE;
            result = 0x80000004;
        }
        break;
    case GT_MENU_RECORD_CAR_APPEND:
        index = garage->count;
        --index;
        garage->selected = index;
        GTMenuLoadGarageCarByRow(index, 0);
        next = GT_MENU_RECORD_CAR_PURCHASE;
        result = 0x80000005;
        break;
    case GT_MENU_RECORD_PART_PURCHASE:
        GTMenu_PurchaseCarPart(rec->part_car_index, rec->part_id, 0);
        switch (rec->part_id) {
        case GT_MENU_PART_KIND_TIRE_UPGRADE: case GT_MENU_PART_KIND_TURBO_UPGRADE: case GT_MENU_PART_KIND_TIRE_PAIR:
            GTMenu_InstallCarPart(rec->part_car_index, rec->part_id, 0, rec->variant);
            next = GT_MENU_RECORD_PART_PURCHASE;
            result = 0x80000006;
            break;
        case GT_MENU_PART_KIND_STAGE_ONE: case GT_MENU_PART_KIND_STAGE_TWO: case GT_MENU_PART_KIND_STAGE_THREE: case GT_MENU_PART_KIND_RACING_MOD_MODEL:
            GTMenu_InstallCarPart(rec->part_car_index, rec->part_id, 0, rec->variant);
            next = GT_MENU_RECORD_PART_PURCHASE;
            result = 0x8000001f;
            break;
        default:
            next = GT_MENU_RECORD_PART_INSTALL;
            result = 0x80000007;
        }
        break;
    case GT_MENU_RECORD_PART_INSTALL:
        GTMenu_InstallCarPart(rec->part_car_index, rec->part_id, 0, rec->variant);
        next = GT_MENU_RECORD_PART_PURCHASE;
        switch (rec->part_id) {
        case GT_MENU_PART_KIND_BRAKE_OR_SUSPENSION: case GT_MENU_PART_KIND_DRIVESHAFT: case GT_MENU_PART_KIND_TRANSMISSION:
        case GT_MENU_PART_KIND_DRIVETRAIN: case GT_MENU_PART_KIND_ASC: case GT_MENU_PART_KIND_TCS: case GT_MENU_PART_KIND_WEIGHT_REDUCTION: case GT_MENU_PART_KIND_RACING_MOD: case GT_MENU_PART_KIND_BODY:
        case GT_MENU_PART_KIND_DIRT_TIRE_FRONT: case GT_MENU_PART_KIND_DIRT_TIRE_REAR: case GT_MENU_PART_KIND_RACING_TIRE_FRONT: case GT_MENU_PART_KIND_RACING_TIRE_REAR:
            result = 0x80000009;
            break;
        default:
            result = 0;
        }
        break;
    case GT_MENU_RECORD_WHEEL_SETUP:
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
    unsigned char *base = g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(15476 + base);
    int result = 0;

    switch (rec->type) {
    case GT_MENU_RECORD_WHEEL_SETUP:
        if (!rec->price)
            return 0;
        if (rec->wheel_car_index < 0)
            result = 0x80000002;
        else {
            switch (GTMenu_CheckPurchaseAmount(rec->price, 0)) {
            case GT_MENU_CHECK_INSUFFICIENT_CREDITS: result = 0x80000001; break;
            case GT_MENU_CHECK_ALLOWED: result = 0x80000020; break;
            }
        }
        break;
    case GT_MENU_RECORD_GARAGE_SALE:
        result = rec->sale_index < 0 ? 0x80000002 : 0x8000000d;
        break;
    case GT_MENU_RECORD_GARAGE_SWITCH: {
        int index = rec->switch_index;
        result = 0x80000005;
        garage->selected = index;
        GTMenuLoadGarageCarByRow(rec->switch_index, 0);
        break;
    }
    case GT_MENU_RECORD_CAR_PURCHASE:
        switch (GTMenu_CheckCarPurchase(rec->car_id, rec->price, 0)) {
        case GT_MENU_CHECK_CAR_UNAVAILABLE: result = 0x8000000e; break;
        case GT_MENU_CHECK_INSUFFICIENT_CREDITS: result = 0x80000001; break;
        case GT_MENU_CHECK_ALLOWED: result = 0x80000000; break;
        }
        break;
    case GT_MENU_RECORD_PART_PURCHASE:
        if (rec->part_car_index < 0)
            result = 0x80000002;
        else {
            switch (GTMenu_CheckPartPurchase(rec->part_car_index, rec->part_id, 0)) {
            case GT_MENU_CHECK_MISSING_STAGE_ONE_PREREQUISITE: result = 0x8000000f; break;
            case GT_MENU_CHECK_MISSING_STAGE_TWO_PREREQUISITE: result = 0x80000010; break;
            case GT_MENU_CHECK_MISSING_STAGE_THREE_PREREQUISITE: result = 0x80000011; break;
            case GT_MENU_CHECK_PART_UNAVAILABLE: result = 0x80000019; break;
            case GT_MENU_CHECK_ALREADY_OWNED: result = 0x80000003; break;
            case GT_MENU_CHECK_INSUFFICIENT_CREDITS: result = 0x80000001; break;
            case GT_MENU_CHECK_ALLOWED:
                switch (rec->part_id) {
                case GT_MENU_PART_KIND_TIRE_UPGRADE: case GT_MENU_PART_KIND_TURBO_UPGRADE: case GT_MENU_PART_KIND_STAGE_ONE: case GT_MENU_PART_KIND_STAGE_TWO: case GT_MENU_PART_KIND_STAGE_THREE: case GT_MENU_PART_KIND_TIRE_PAIR: case GT_MENU_PART_KIND_RACING_MOD_MODEL:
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
    case GT_CURSOR_DIR_LEFT:
        vx = 10000000;
        break;
    case GT_CURSOR_DIR_UP_LEFT:
        vx = 10000000;
        vy = 10000000;
        break;
    case GT_CURSOR_DIR_DOWN_LEFT:
        vx = -10000000;
        vy = 10000000;
        break;
    case GT_CURSOR_DIR_UP:
        vy = 10000000;
        break;
    case GT_CURSOR_DIR_RIGHT:
        vx = -10000000;
        break;
    case GT_CURSOR_DIR_DOWN_RIGHT:
        vx = -10000000;
        vy = -10000000;
        break;
    case GT_CURSOR_DIR_UP_RIGHT:
        vx = 10000000;
        vy = -10000000;
        break;
    case GT_CURSOR_DIR_DOWN:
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
        dir = GT_CURSOR_DIR_NONE;
        if (buttons & 0x10) dir = GT_CURSOR_DIR_UP_LEFT;
        if (buttons & 0x20) dir = GT_CURSOR_DIR_UP_RIGHT;
        if (buttons & 0x1000) dir = GT_CURSOR_DIR_DOWN_LEFT;
        if (buttons & 0x2000) dir = GT_CURSOR_DIR_DOWN_RIGHT;
        if (buttons & 1) {
            dir = GT_CURSOR_DIR_UP;
            if (held & 4) dir = GT_CURSOR_DIR_UP_LEFT;
            if (held & 8) dir = GT_CURSOR_DIR_DOWN_LEFT;
        }
        if (buttons & 2) {
            dir = GT_CURSOR_DIR_DOWN;
            if (held & 4) dir = GT_CURSOR_DIR_UP_RIGHT;
            if (held & GT_CURSOR_DIR_DOWN_RIGHT) dir = GT_CURSOR_DIR_DOWN_RIGHT;
        }
        if (buttons & 4) {
            dir = GT_CURSOR_DIR_LEFT;
            if (held & 1) dir = GT_CURSOR_DIR_UP_LEFT;
            if (held & 2) dir = GT_CURSOR_DIR_UP_RIGHT;
        }
        if (buttons & 8) {
            dir = GT_CURSOR_DIR_RIGHT;
            if (held & 1) dir = GT_CURSOR_DIR_DOWN_LEFT;
            if (held & 2) dir = GT_CURSOR_DIR_DOWN_RIGHT;
        }
        if (dir) {
            target = gtmenu_find_directional_cursor_target(menu + 764, cursor->x, cursor->y, dir, cursor->target, 1);
            cursor->inputDir = dir;
            if (!target) {
                PlayMenuSound(0);
                gtmenu_start_blocked_cursor_bounce(cursor, dir);
                cursor->prevX = cursor->x;
                cursor->prevY = cursor->y;
                dir = GT_CURSOR_DIR_BLOCKED;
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
        case GT_CURSOR_DIR_UP:
            if (buttons & 4) dir = GT_CURSOR_DIR_UP_LEFT;
            if (buttons & 8) dir = GT_CURSOR_DIR_DOWN_LEFT;
            break;
        case GT_CURSOR_DIR_DOWN:
            if (buttons & 4) dir = GT_CURSOR_DIR_UP_RIGHT;
            if (buttons & GT_CURSOR_DIR_DOWN_RIGHT) dir = GT_CURSOR_DIR_DOWN_RIGHT;
            break;
        case GT_CURSOR_DIR_LEFT:
            if (buttons & 1) dir = GT_CURSOR_DIR_UP_LEFT;
            if (buttons & 2) dir = GT_CURSOR_DIR_UP_RIGHT;
            break;
        case GT_CURSOR_DIR_RIGHT:
            if (buttons & 1) dir = GT_CURSOR_DIR_DOWN_LEFT;
            if (buttons & 2) dir = GT_CURSOR_DIR_DOWN_RIGHT;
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
            } else if (cursor->moveDir == GT_CURSOR_DIR_BLOCKED) {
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
    cursor->target = gtmenu_find_default_cursor_target((GTMenuScene *)((char *)g_current_gt_menu + 764));
    if (cursor->target == 0) {
        cursor->target = (short *)gtmenu_find_item_at_point((GTMenuScene *)((char *)g_current_gt_menu + 764), cursor->x, cursor->y);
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
