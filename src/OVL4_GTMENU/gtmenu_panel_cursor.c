#include "gtmenu_panel_cursor.h"
#include "gtmenu_hooks.h"
#include "gtmenu_state_accessor.h"
#include "panel_sprite.h"

typedef struct GtMenuRecord {
    short unk0;
    short pad2;
    int unk4;
    int unk8;
    int unkC;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
} GtMenuRecord;

struct GtMenuPanel {
    char pad0[16];
    int unk10, unk14;
    char pad18[16];
    char part28[1104];
    char part478[1];
};

void gtmenu_configure_panel(struct GtMenuPanel *panel, int a, int b, int c, int d, int e, int f, int g)
{
    panel->unk10 = a;
    panel->unk14 = b;
    GTMenuInitPanelAnimationStyle(panel->part478);
    GTMenuLoadCarPreview(panel->part28, a, c, d, e, f, g);
}

void gtmenu_deactivate_panel_car_preview(char *menu)
{
    GTMenuDeactivateCarPreview(menu + 40);
}

int gtmenu_get_record_car_id(GtMenuRecord *rec)
{
    return rec->unkC;
}

int GTMenuGetCursorReturnTarget(rec)
    GtMenuRecord *rec;
{
    return rec->unk8;
}

typedef struct {
    unsigned char field_0x0;
    unsigned char pad_0x1[19];
    unsigned int field_0x14;
} GTMenuRecordLookupView;

unsigned int gtmenu_lookup_active_record_value(GtMenuRecord *rec)
{
    if (!*(signed char *)rec)
        return -1;
    return gtmenu_lookup_panel_key_value(rec->unk14);
}

extern int g_gtmenu_panel_entry_count;

static void *gtmenu_find_default_cursor_target(unsigned int arg1)
{
    int i;

    if (*(signed char *)arg1 == 0)
        return 0;
    for (i = 0;; i++) {
        GtMenuRecord *rec;

        if (i >= g_gtmenu_panel_entry_count)
            break;
        rec = GTMenuGetPanelEntry(i);
        if (((unsigned int)rec->unk8 >> 25) & 1)
            return rec;
    }
    return 0;
}


short g_gtmenu_cursor_direction_vectors[10][2] = {
    { 0, 0 }, { 0, 0 }, { 0, -4096 }, { 0, 4096 }, { -4096, 0 }, { 4096, 0 },
    { 2896, -2896 }, { -2896, -2896 }, { 2896, 2896 }, { -2896, 2896 },
};
extern int GTMenuCheckPanelCursorEligibility(void *);
extern int ComputeSquareRoot(int, int);

void *gtmenu_find_directional_cursor_target(unsigned char *list, int x, int y, int dir, void *exclude, int arg6)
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

static unsigned int gtmenu_find_item_at_point(unsigned int arg1, int x, int y)
{
    int i;

    if (*(signed char *)arg1 == 0)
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

typedef struct {
    unsigned short field_0x0;
    unsigned char pad_0x2[46];
    unsigned int field_0x30;
} GTMenuRecordTypePriceView;

void gtmenu_clear_record_type_and_price(GTMenuRecordTypePriceView *arg1)
{
    arg1->field_0x0 = 0;
    arg1->field_0x30 = 0;
}

void gtmenu_clear_record_type(GtMenuRecord *rec)
{
    rec->unk0 = 0;
}

typedef struct {
    unsigned short field_0x0;
    unsigned char pad_0x2[2];
    unsigned int field_0x4;
    unsigned char pad_0x8[40];
    unsigned int field_0x30;
} GTMenuGarageCarRecordView;
unsigned int GTMenu_GetCarSalePrice();

extern unsigned char g_race_block_base;
void gtmenu_set_garage_car_record(GtMenuRecord *rec, int index)
{
    struct GarageCar {
        int id;
        unsigned char pad[160];
    };
    struct Garage {
        int header;
        struct GarageCar cars[100];
        int unused;
        short current;
    };
    unsigned char *base = &g_race_block_base;
    struct Garage *garage = (struct Garage *)(15476 + base);

    rec->unk4 = index;
    rec->unk0 = 6;
    rec->unk30 = GTMenu_GetCarSalePrice(garage->cars[rec->unk4].id);
}

void gtmenu_set_type7_record(GtMenuRecord *rec, int value)
{
    rec->unk8 = value;
    rec->unk0 = 7;
}

typedef struct {
    unsigned short field_0x0;
    unsigned char pad_0x2[10];
    unsigned int field_0xc;
    unsigned char pad_0x10[32];
    unsigned int field_0x30;
} GTMenuCarPurchaseRecordView;

void gtmenu_set_car_purchase_record(GtMenuRecord *rec, unsigned int id, unsigned int value)
{
    rec->unk0 = 1;
    rec->unkC = id;
    if (!value)
        rec->unk30 = ((int (*)(unsigned int))GTMenu_GetCarPurchasePrice)(id);
    else
        rec->unk30 = value;
}

extern short g_gtmenu_current_garage_car_index;

void gtmenu_set_type5_record(GtMenuType5Record *arg1)
{
    unsigned int var1;

    var1 = (unsigned int)(int)g_gtmenu_current_garage_car_index;
    arg1->field_0x0 = 5;
    arg1->field_0x30 = 0;
    arg1->field_0x28 = var1;
}

void gtmenu_set_fixed_price_purchase_record(GtMenuRecord *rec, int value)
{
    rec->unk0 = 5;
    rec->unk2C = value;
    rec->unk30 = 2000;
}

typedef struct {
    unsigned short field_0x0;
    unsigned char pad_0x2[18];
    unsigned int field_0x14;
    unsigned int field_0x18;
    unsigned char pad_0x1c[20];
    unsigned int field_0x30;
} GTMenuCurrentCarPartRecordView;

void gtmenu_set_current_car_part_record(GtMenuRecord *rec, int value)
{
    struct GarageCar {
        int id;
        unsigned char pad[160];
    };
    struct Garage {
        int header;
        struct GarageCar cars[100];
        int unused;
        short current;
    };
    unsigned char *base = &g_race_block_base;
    struct Garage *garage = (struct Garage *)(15476 + base);

    rec->unk14 = garage->current;
    rec->unk18 = value;
    rec->unk0 = 3;
    rec->unk30 = GTMenu_GetCarPartPrice(garage->cars[rec->unk14].id, value);
}

unsigned short compute_car_max_power();
int GetCarPartOwnershipStatus();
extern void buildCarSettingsFromRecord();
int buildCarSettingsTable();

void gtmenu_compute_part_power_preview(GtMenuRecord *rec, int part)
{
    struct GarageCar {
        int id;
        unsigned char pad[160];
    };
    struct Garage {
        int header;
        struct GarageCar cars[100];
        int unused;
        short current;
    };
    struct CarSetup {
        int words[33];
    };
    unsigned char *base = &g_race_block_base;
    struct Garage *garage = (struct Garage *)(base + 15476);
    int index = garage->current;
    struct GarageCar *car = &garage->cars[index];
    unsigned char spec[448];
    unsigned short dyno[54];
    struct CarSetup setup;
    unsigned char refs[200];

    rec->unk30 = GTMenu_GetCarPartPrice(car->id, part);
    rec->unk24 = GetCarPartOwnershipStatus(car, part);
    setup = *(struct CarSetup *)GTMenu_GetCarSetup();
    buildCarSettingsFromRecord(&setup, spec);
    compute_car_max_power(spec, dyno);
    rec->unk1C = dyno[0];
    rec->unk20 = -1;
    if (rec->unk30 >= 0) {
        GTMenu_GetCarPartSettingRefs(index, part, 0, refs);
        buildCarSettingsTable(refs, spec);
        compute_car_max_power(spec, dyno);
        rec->unk20 = dyno[0];
    }
}

struct GTMenu;
extern struct GTMenu *g_current_gt_menu;

int gtmenu_reset_transaction_stage_and_check_sale(GtMenuRecord *rec)
{
    int result = 0;

    switch (rec->unk0) {
    case 0:
        break;
    case 6:
        rec->unk0 = 6;
        result = 1;
        break;
    case 7:
        rec->unk0 = 7;
        break;
    case 1:
    case 2:
        rec->unk0 = 1;
        break;
    case 3:
    case 4:
        rec->unk0 = 3;
        break;
    case 5:
        rec->unk0 = 5;
        break;
    }
    return result;
}

void gtmenu_reset_transaction_stage(GtMenuRecord *rec)
{
    switch (rec->unk0) {
    case 6:
        rec->unk0 = 6;
        break;
    case 1:
    case 2:
        rec->unk0 = 1;
        break;
    case 3:
    case 4:
        rec->unk0 = 3;
        break;
    case 5:
        rec->unk0 = 5;
        break;
    }
}

extern int GTMenu_PurchaseGarageCarSetup(int, unsigned int, int, int);

int gtmenu_execute_transaction_stage(GtMenuRecord *rec)
{
    unsigned char *base = &g_race_block_base;
    short *garage = (short *)(base + 0x3c74);
    int next = 0;
    int result = 0;
    int index;

    switch (rec->unk0) {
    case 6:
        GTMenu_SellGarageCar(rec->unk4, 0);
        next = 6;
        result = 0x8000001c;
        break;
    case 1:
        GTMenu_PurchaseCar(rec->unkC, rec->unk10, rec->unk30, 0);
        if (garage[0x200c] >= 0) {
            next = 2;
            result = 0x80000008;
        } else {
            index = garage[0];
            --index;
            garage[0x200c] = index;
            GTMenuLoadGarageCarByRow(index, 0);
            next = 1;
            result = 0x80000004;
        }
        break;
    case 2:
        index = garage[0];
        --index;
        garage[0x200c] = index;
        GTMenuLoadGarageCarByRow(index, 0);
        next = 1;
        result = 0x80000005;
        break;
    case 3:
        GTMenu_PurchaseCarPart(rec->unk14, rec->unk18, 0);
        switch (rec->unk18) {
        case 7: case 9: case 32:
            GTMenu_InstallCarPart(rec->unk14, rec->unk18, 0, rec->unk10);
            next = 3;
            result = 0x80000006;
            break;
        case 18: case 19: case 20: case 34:
            GTMenu_InstallCarPart(rec->unk14, rec->unk18, 0, rec->unk10);
            next = 3;
            result = 0x8000001f;
            break;
        default:
            next = 4;
            result = 0x80000007;
        }
        break;
    case 4:
        GTMenu_InstallCarPart(rec->unk14, rec->unk18, 0, rec->unk10);
        next = 3;
        switch (rec->unk18) {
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
        GTMenu_PurchaseGarageCarSetup(rec->unk28, rec->unk2C, rec->unk30, 0);
        result = 0;
        break;
    }
    GTMenuBuildCurrentCarSettings();
    rec->unk0 = next;
    return result;
}

int gtmenu_evaluate_transaction_action(GtMenuRecord *rec)
{
    unsigned char *base = &g_race_block_base;
    struct Garage { char pad[16408]; short current; } *garage = (struct Garage *)(15476 + base);
    int result = 0;

    switch (rec->unk0) {
    case 5:
        if (!rec->unk30)
            return 0;
        if (rec->unk28 < 0)
            result = 0x80000002;
        else {
            switch (GTMenu_CheckPurchaseAmount(rec->unk30, 0)) {
            case -1: result = 0x80000001; break;
            case 1: result = 0x80000020; break;
            }
        }
        break;
    case 6:
        result = rec->unk4 < 0 ? 0x80000002 : 0x8000000d;
        break;
    case 7: {
        int index = rec->unk8;
        result = 0x80000005;
        garage->current = index;
        GTMenuLoadGarageCarByRow(rec->unk8, 0);
        break;
    }
    case 1:
        switch (GTMenu_CheckCarPurchase(rec->unkC, rec->unk30, 0)) {
        case -2: result = 0x8000000e; break;
        case -1: result = 0x80000001; break;
        case 1: result = 0x80000000; break;
        }
        break;
    case 3:
        if (rec->unk14 < 0)
            result = 0x80000002;
        else {
            switch (GTMenu_CheckPartPurchase(rec->unk14, rec->unk18, 0)) {
            case -5: result = 0x8000000f; break;
            case -6: result = 0x80000010; break;
            case -7: result = 0x80000011; break;
            case -8: result = 0x80000019; break;
            case -3: result = 0x80000003; break;
            case -1: result = 0x80000001; break;
            case 1:
                switch (rec->unk18) {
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
    cursor->unk20 = 0;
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

extern int PlayMenuSound(int);

void gtmenu_update_cursor(MenuCursor *cursor, unsigned char *menu, int allow)
{
    int *input = (int *)(menu + 376);
    int buttons, held, dir;
    short *target;
    int ax, ay, vx, vy;

    if (++cursor->unk20 > 64)
        cursor->unk20 = 0;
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
                cursor->unk20 = 0;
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
                cursor->unk20 = 0;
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
    cursor->target = gtmenu_find_default_cursor_target((int)g_current_gt_menu + 764);
    if (cursor->target == 0) {
        cursor->target = (short *)gtmenu_find_item_at_point((int)g_current_gt_menu + 764, cursor->x, cursor->y);
    } else {
        cursor->prevX = cursor->x;
        cursor->prevY = cursor->y;
        cursor->x = (cursor->target[0] + cursor->target[2]) >> 1;
        cursor->y = (cursor->target[1] + cursor->target[3]) >> 1;
        cursor->state = 8;
    }
    cursor->unk20 = 0;
}

void gtmenu_set_cursor_target(MenuCursor *cursor, short *target)
{
    cursor->target = target;
    cursor->prevX = cursor->x;
    cursor->prevY = cursor->y;
    cursor->x = (cursor->target[0] + cursor->target[2]) >> 1;
    cursor->y = (cursor->target[1] + cursor->target[3]) >> 1;
    cursor->state = 8;
    cursor->unk20 = 0;
}

struct CursorImage {
    unsigned uv, size;
    unsigned short page;
};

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
