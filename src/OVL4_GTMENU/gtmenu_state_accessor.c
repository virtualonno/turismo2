#include "gtmenu_credit_format.h"
#include "garage_list.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "gtmenu_music.h"
#include "gtmenu_entries.h"
#include "gtmenu_hooks.h"
#include "gtmenu_lookup.h"
#include "gtmenu_state_accessor.h"
#include "gtmenu_storage.h"
#include <sys/types.h>
#include <libcd.h>
#include <memory.h>

short g_gtmenu_item_panel_list_state[26] = {
    1, 20, 9, 0, 416, 22, 2, 2568, 120, 120,
    GT2_TENTH_SECOND_FRAMES,
};
unsigned char g_gtmenu_item_row_fade_base_color[4] = { 0, 0, 0, 0 };
unsigned char g_gtmenu_car_row_name_color[4] = ",<P";
unsigned char g_gtmenu_car_row_price_color[4] = ",<P";
unsigned char g_gtmenu_item_row_background_color[4] = { 80, 40, 0, 2 };
#if GT2_EARLY_JP_ARCADE_LAYOUT
char g_gtmenu_power_ps_format[8] = "%dps";
char g_gtmenu_multiplied_displacement_format[8] = "%dx%dcc";
#endif
static int s_gtmenu_resource_page_index = 0;
#if GT2_EARLY_JP_ARCADE_LAYOUT
int g_gtmenu_page_resource_file_ids[14] = {
    6815846, 6750313, 7340142, 7274609, 5767254, 5701721, 6029402, 5963869, 6291550, 6226017,
    6553698, 6488165, 7077994, 7012461,
};
#elif GT2_US_ARCADE
int g_gtmenu_page_resource_file_ids[14] = {
    13107398, 13041865, 13631694, 13566161, 12058806, 11993273, 12320954, 12255421, 12583102,
    12517569, 12845250, 12779717, 13369546, 13304013,
};
#else
int g_gtmenu_page_resource_file_ids[14] = {
    14090453, 14024920, 14614749, 14549216, 13041861, 12976328, 13304009, 13238476, 13566157,
    13500624, 13828305, 13762772, 14352601, 14287068,
};
#endif
int g_gtmenu_panel_index_table = 0;
static int s_gtmenu_panel_key_value_table = 0;
int g_gtmenu_shared_resource_offsets = 0;
static int s_gtmenu_panel_resource_offsets = 0;
static int s_gtmenu_shared_resource_buffer = 0;
static int s_gtmenu_panel_load_buffer = 0;
int g_gtmenu_loaded_shared_resource_index = -1;
static int s_gtmenu_shared_resource_payload = 0;
static int s_gtmenu_panel_tile_table = 0;
static int s_gtmenu_panel_group_buffer = 0;



void GTMenuSetEntryPanelPosition(void *self, int a, int b)
{
    short *p = gtmenu_garage_list_config;
    p[8] = a;
    p[9] = b;
}

typedef struct { int id, variant; char rest[132]; int paint; char pad[8]; unsigned short flags; char tail[10]; } RowCar;
typedef struct { int count; RowCar cars[100]; int extra; short current; } RowGarage;
extern RowGarage g_gtmenu_garage;
void startMenuListOpen(short *list);

void GTMenuSetEntryPanelEntry(short *state, int arg)
{
    int count = (short)g_gtmenu_garage.count;

    *(int *)(state + 2) = arg;
    if (count > 0) {
        gtmenu_garage_list_config[0] = count;
        startMenuListOpen(gtmenu_garage_list_config);
        if (gtmenu_garage_list_config[3] >= count) {
            gtmenu_garage_list_config[3] = count - 1;
        }
    }
    state[0] = count;
}

extern short gtmenu_garage_highlight_timer;
extern unsigned char g_race_block_base;
int handleMenuListInput();
int PlayMenuSound();

int GTMenuHandleEntryPanelInput(short *state, int *pad, int active)
{
    int result = -1;
    int choice;
    const int frames = GT2_REFRESH_HZ;

    if (active != 0) {
        if (++gtmenu_garage_highlight_timer > frames) {
            gtmenu_garage_highlight_timer = 0;
        }
    } else {
        gtmenu_garage_highlight_timer = -1;
    }
    if (state[0] > 0) {
        choice = handleMenuListInput(gtmenu_garage_list_config, pad);
        switch (choice) {
        case -3:
            PlayMenuSound(6);
            break;
        case -2:
            if (pad[1] & 0x10000) {
                unsigned char *base = &g_race_block_base;
                gtmenu_move_car_entry((unsigned int)(base + 0x3c74), gtmenu_garage_list_config[3], 0);
                PlayMenuSound(1);
            }
            break;
        case -1:
            result = -2;
            break;
        case -4:
            break;
        default:
            state[1] = choice;
            result = choice;
            break;
        }
    }
    return result;
}

#if GT2_US_ARCADE
#define RECORD_SIZE 159
#elif GT2_EARLY_JP_ARCADE_LAYOUT
#define RECORD_SIZE 114
#else
#define RECORD_SIZE 136
#endif
typedef struct { unsigned char bytes[RECORD_SIZE]; } Record;
#if GT2_EARLY_JP_ARCADE_LAYOUT
const unsigned char g_gtmenu_compressed_text_records[200] = {
    31, 139, 8, 8, 42, 80, 65, 56, 2, 3, 100, 97, 116, 97, 45, 103, 116, 46, 116,
    120, 100, 0, 243, 203, 47, 201, 200, 204, 75, 103, 128, 1, 199, 156, 162, 212, 196, 148,
    74, 48, 187, 78, 53, 165, 160, 152, 33, 47, 95, 33, 39, 51, 55, 179, 36, 53, 133,
    1, 196, 87, 208, 87, 80, 77, 41, 42, 200, 5, 114, 244, 84, 83, 178, 211, 115, 129,
    2, 96, 182, 129, 81, 74, 118, 174, 126, 6, 3, 76, 54, 23, 68, 36, 39, 51, 184,
    5, 49, 184, 185, 49, 152, 132, 187, 48, 248, 6, 49, 4, 5, 49, 248, 233, 59, 50,
    32, 131, 128, 210, 162, 228, 140, 196, 98, 160, 241, 195, 7, 4, 101, 166, 230, 33, 243,
    93, 62, 158, 166, 177, 141, 126, 153, 201, 25, 37, 10, 101, 169, 69, 105, 211, 79, 36,
    37, 22, 49, 4, 39, 103, 228, 231, 41, 148, 229, 23, 101, 232, 209, 204, 198, 212, 188,
    146, 84, 4, 223, 61, 147, 214, 161, 234, 151, 152, 146, 136, 204, 143, 76, 164, 117, 146,
    1, 0, 222, 14, 220, 47, 30, 3, 0, 0,
};
#elif GT2_US_ARCADE
const unsigned char g_gtmenu_compressed_text_records[472] = {
    31, 139, 8, 8, 254, 74, 82, 56, 2, 3, 100, 97, 116, 97, 45, 103, 116, 46, 116,
    120, 100, 0, 157, 147, 77, 78, 195, 48, 16, 133, 231, 40, 222, 116, 73, 131, 160, 23,
    40, 173, 74, 55, 141, 170, 254, 192, 58, 117, 220, 216, 106, 236, 68, 142, 91, 21, 22,
    92, 131, 43, 33, 33, 113, 23, 150, 236, 152, 177, 147, 52, 32, 168, 16, 145, 50, 242,
    76, 94, 60, 95, 158, 39, 113, 225, 164, 50, 25, 52, 215, 48, 183, 34, 73, 31, 252,
    250, 169, 151, 150, 21, 128, 41, 88, 174, 180, 114, 34, 197, 26, 149, 88, 196, 122, 169,
    45, 117, 120, 163, 151, 246, 123, 233, 46, 211, 88, 173, 179, 203, 171, 116, 167, 35, 73,
    73, 71, 165, 53, 69, 206, 41, 155, 44, 40, 76, 48, 12, 238, 199, 48, 195, 108, 177,
    168, 55, 167, 120, 108, 116, 16, 71, 67, 232, 94, 243, 189, 229, 50, 169, 60, 10, 226,
    201, 18, 96, 107, 133, 104, 159, 83, 233, 7, 188, 124, 115, 177, 117, 4, 88, 227, 233,
    82, 194, 127, 240, 168, 223, 57, 188, 155, 98, 159, 73, 7, 141, 123, 36, 223, 27, 43,
    42, 103, 21, 39, 255, 206, 227, 193, 25, 60, 101, 60, 222, 254, 2, 23, 127, 198, 91,
    40, 97, 186, 120, 227, 247, 215, 118, 141, 120, 28, 187, 168, 220, 159, 109, 211, 134, 75,
    143, 231, 108, 164, 169, 99, 192, 139, 235, 179, 253, 126, 184, 29, 21, 15, 238, 233, 107,
    26, 161, 195, 240, 64, 193, 194, 224, 56, 128, 89, 98, 97, 104, 49, 9, 253, 2, 158,
    215, 65, 172, 184, 116, 236, 32, 236, 246, 249, 101, 131, 178, 37, 151, 133, 97, 135, 194,
    202, 62, 225, 177, 249, 18, 214, 102, 35, 50, 43, 204, 163, 243, 109, 176, 228, 249, 216,
    58, 116, 246, 120, 140, 248, 58, 120, 204, 243, 157, 68, 180, 196, 211, 197, 200, 9, 115,
    50, 109, 221, 35, 60, 204, 166, 211, 102, 115, 138, 71, 86, 43, 99, 116, 207, 157, 70,
    11, 110, 21, 116, 221, 27, 221, 1, 84, 72, 150, 132, 191, 67, 1, 149, 60, 93, 166,
    172, 242, 173, 9, 168, 53, 239, 187, 123, 29, 213, 47, 179, 135, 120, 163, 104, 14, 115,
    188, 33, 244, 251, 58, 123, 227, 47, 179, 55, 42, 116, 105, 147, 180, 168, 241, 24, 234,
    43, 101, 88, 254, 241, 166, 252, 87, 248, 82, 112, 175, 158, 171, 224, 158, 238, 239, 178,
    254, 233, 215, 104, 221, 107, 134, 175, 227, 30, 102, 171, 21, 133, 113, 227, 222, 8, 96,
    182, 106, 54, 15, 120, 65, 7, 159, 187, 130, 47, 211, 89, 4, 0, 0,
};
#else
const unsigned char g_gtmenu_compressed_text_records[328] = {
    31, 139, 8, 8, 174, 250, 95, 56, 2, 3, 100, 97, 116, 97, 45, 103, 116, 46, 116,
    120, 100, 0, 173, 146, 193, 78, 132, 48, 16, 134, 231, 81, 184, 112, 20, 140, 225, 5,
    16, 130, 92, 216, 16, 36, 241, 204, 210, 66, 235, 82, 74, 74, 33, 235, 197, 103, 245,
    234, 59, 120, 112, 138, 176, 178, 107, 204, 154, 96, 19, 154, 254, 116, 40, 95, 190, 233,
    78, 106, 198, 219, 26, 150, 225, 55, 138, 22, 228, 101, 90, 191, 218, 164, 235, 161, 149,
    86, 195, 5, 215, 148, 128, 201, 150, 107, 217, 68, 117, 2, 131, 99, 147, 67, 45, 240,
    5, 214, 154, 116, 123, 71, 14, 194, 101, 176, 236, 11, 51, 149, 37, 68, 25, 22, 68,
    17, 78, 222, 83, 8, 9, 166, 44, 155, 62, 193, 211, 109, 114, 156, 106, 118, 174, 15,
    235, 145, 14, 170, 100, 69, 143, 63, 157, 56, 88, 7, 149, 162, 116, 222, 52, 249, 156,
    163, 217, 223, 84, 218, 144, 204, 28, 162, 99, 240, 119, 14, 60, 253, 55, 142, 123, 57,
    212, 76, 195, 226, 227, 26, 199, 54, 31, 43, 142, 140, 211, 118, 205, 17, 190, 63, 191,
    45, 235, 47, 142, 92, 14, 253, 54, 14, 127, 244, 71, 51, 41, 240, 142, 30, 36, 133,
    2, 95, 97, 56, 247, 193, 75, 166, 173, 145, 170, 234, 163, 222, 99, 197, 99, 201, 100,
    107, 141, 82, 49, 103, 230, 136, 20, 229, 27, 125, 196, 39, 31, 134, 3, 83, 28, 255,
    232, 11, 250, 208, 244, 219, 199, 3, 63, 233, 88, 124, 12, 90, 59, 255, 213, 23, 228,
    8, 220, 20, 82, 124, 46, 239, 71, 120, 118, 63, 2, 41, 58, 85, 16, 185, 226, 32,
    114, 99, 95, 242, 28, 11, 242, 112, 241, 17, 0, 36, 249, 165, 143, 79, 113, 244, 127,
    20, 184, 3, 0, 0,
};
#endif
const short g_gtmenu_free_race_battle_params[4][2] = {
    { 50, 20 },
    { 80, 50 },
    { 120, 80 },
    { 120, 80 },
};

extern Record g_gtmenu_panel_text_record;
void draw_ui_list(void *, unsigned long *);

void GTMenuDrawEntryPanel(short *state, unsigned long *ot)
{
    if (*state <= 0) {
        gtmenu_draw_buffer_text(ot, (const char *)g_gtmenu_panel_text_record.bytes, gtmenu_garage_list_config[8] - 152, gtmenu_garage_list_config[9] + 64, 0xf0780a);
    } else {
        draw_ui_list(gtmenu_garage_list_config, ot);
    }
}

extern unsigned int menu_interpolate_color(unsigned char *, unsigned char *, int, int);
extern int GTMenu_GetSecondaryCarText(int);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern int get_car_variant_value_by_code(int,int);
extern unsigned char g_gtmenu_item_row_background_color[];
extern int g_gtmenu_item_highlight_frame;
extern int g_gtmenu_item_panel_car_entries;

static unsigned int gtmenu_item_row_callback(unsigned int event, struct InputStream *input, unsigned int index)
{
    typedef struct { short x,y,w,h; } RowRect;
    typedef struct { RowRect rect; int color, color2; } RowBox;
    struct Context { short *list; void *draw; int field8; short x,y,alpha; } *ctx = (void *)input;
    struct Entry { int id; unsigned int value; } *entry;
    extern void drawAnimatedKeyBoxHighlight(void *, RowBox *, int);
    extern void menu_draw_gradient_box(void *, RowBox *, int);
    extern void DrawColoredBox(void *, int, RowRect *);
    short *list = ctx->list;
    int alpha = ctx->alpha;
    void *draw = ctx->draw;
    int x = ctx->x, y = ctx->y;
    RowBox box;
    union { RowRect rect; unsigned short text[64]; } buf;
    int id, price, variant, a, b, color, left, pos, width;

    y += 4;
    switch (event) {
    case 4:
        if ((index == list[3]) & (*(short *)&g_gtmenu_item_highlight_frame >= 0)) {
            box.rect.x = x;
            box.rect.y = y - 16;
            box.rect.w = 416;
            box.rect.h = 24;
            box.color = 0x141414;
            box.color2 = 0x505050;
            drawAnimatedKeyBoxHighlight(draw, &box, *(short *)&g_gtmenu_item_highlight_frame * 128 / GT2_REFRESH_HZ);
            gpu_alloc_draw_mode(draw, 544);
        }
        entry = (struct Entry *)g_gtmenu_item_panel_car_entries + index;
        id = entry->id;
        price = entry->value & 0xffffff;
        variant = ((char *)entry)[7];
        a = GTMenu_GetPrimaryCarText(id);
        b = GTMenu_GetSecondaryCarText(id);
        color = menu_interpolate_color(g_gtmenu_item_row_fade_base_color, g_gtmenu_car_row_name_color, alpha, 128);
        left = x - 188;
        pos = left + gtmenu_draw_garage_text_run(draw, a, left, y, color);
#if GT2_EARLY_JP_ARCADE_LAYOUT
        gtmenu_draw_garage_text_run(draw, b, pos + 16, y, color);
#else
        gtmenu_draw_garage_text_run(draw, b, pos + 5, y, color);
#endif
        box.rect.x = x - 201;
        box.rect.y = y - 9;
        box.rect.w = 9;
        box.rect.h = 12;
        box.color = get_car_variant_value_by_code(id, variant);
        menu_draw_gradient_box(draw, &box, alpha);
        color = menu_interpolate_color(g_gtmenu_item_row_fade_base_color, g_gtmenu_car_row_price_color, alpha, 128);
        gtmenu_format_credits(buf.text, price);
        width = gtmenu_measure_wtext(buf.text) - 200;
        gtmenu_draw_garage_text_run(draw, (int)buf.text, x - width, y, color);
        buf.rect.x = x - 208;
        buf.rect.w = 416;
        buf.rect.y = y - 16;
        buf.rect.h = 24;
        DrawColoredBox(draw, menu_interpolate_color(g_gtmenu_item_row_fade_base_color, g_gtmenu_item_row_background_color, alpha, 128), &buf.rect);
        break;
    case 6:
        *(short *)&g_gtmenu_item_highlight_frame = 0;
        break;
    }
    return 1;
}

extern void initMenuList();

void GTMenuInitItemPanel(short *state, unsigned int unused)
{
    extern int g_gtmenu_item_highlight_frame;

    initMenuList(g_gtmenu_item_panel_list_state, gtmenu_item_row_callback, 0);
    state[0] = 0;
    *(short *)&g_gtmenu_item_highlight_frame = -1;
}

void GTMenuSetItemPanelPosition(void *self, int a, int b)
{
    short *p = (short *)g_gtmenu_item_panel_list_state;
    p[8] = a;
    p[9] = b;
}

void GTMenuSetItemPanelItem(short *state, unsigned int value, unsigned int index)
{
    extern int g_gtmenu_item_panel_car_entries;
    short *list;
    int count;
    int rows;
    int current;
    int limit;

    *(unsigned int *)(state + 2) = value;
    gtmenu_get_car_list(index, (unsigned int *)&count, (unsigned int *)&g_gtmenu_item_panel_car_entries);
    rows = count;
    if (rows > 0) {
        list = (short *)g_gtmenu_item_panel_list_state;
        list[0] = rows;
        startMenuListOpen(list);
        current = list[3];
        limit = count;
        if (current >= limit) {
            list[3] = limit - 1;
        }
    }
    state[0] = count;
}

typedef struct {
    short field_0x0;
    unsigned short field_0x2;
} GTMenuItemPanelSelectionState;
extern int g_gtmenu_item_highlight_frame;
int PlayMenuSound();
int handleMenuListInput();

unsigned int GTMenuHandleItemPanelInput(GTMenuItemPanelSelectionState *state, unsigned int arg2, unsigned int active, unsigned int arg4)
{
    int result = -1;
    int choice;
    const int frames = GT2_REFRESH_HZ;

    if (active != 0) {
        if (++*(short *)&g_gtmenu_item_highlight_frame > frames) {
            *(short *)&g_gtmenu_item_highlight_frame = 0;
        }
    } else {
        *(short *)&g_gtmenu_item_highlight_frame = result;
    }
    if (state->field_0x0 > 0) {
        choice = handleMenuListInput(g_gtmenu_item_panel_list_state, arg2, active, arg4);
        switch (choice) {
        case -3:
            PlayMenuSound(6);
            break;
        case -2:
            break;
        case -1:
            result = -2;
            break;
        case -4:
            break;
        default:
            state->field_0x2 = choice;
            result = choice;
            break;
        }
    }
    return result;
}

void GTMenuDrawItemPanel(short *state, unsigned long *ot)
{
    if (*state <= 0) {
        gtmenu_draw_buffer_text(ot, (const char *)g_gtmenu_panel_text_record.bytes, g_gtmenu_item_panel_list_state[8] - 188, g_gtmenu_item_panel_list_state[9] + 64, 0xf0780a);
    } else {
        draw_ui_list(g_gtmenu_item_panel_list_state, ot);
    }
}

extern int g_gtmenu_item_panel_car_entries;

unsigned int GTMenuGetSelectedItemCarId(short *list)
{
    unsigned int var1;
    unsigned int var2;

    var1 = (unsigned int)(int)g_gtmenu_item_panel_list_state[3] << 3;
    var2 = *(unsigned int *)(void *)(var1 + *(unsigned int *)&g_gtmenu_item_panel_car_entries);
    return var2;
}

unsigned int GTMenuGetSelectedItemCarVariant(short *list)
{
    unsigned int var1;
    unsigned int var2;

    var1 = (unsigned int)(int)g_gtmenu_item_panel_list_state[3] << 3;
    var2 = (unsigned int)(int)*(char *)(void *)(var1 + *(unsigned int *)&g_gtmenu_item_panel_car_entries + 7);
    return var2;
}

unsigned int GTMenuGetSelectedRecordValue24(short *list)
{
    unsigned int var1;
    unsigned int var2;

    var1 = (unsigned int)(int)g_gtmenu_item_panel_list_state[3] << 3;
    var2 = *(unsigned int *)(void *)(var1 + *(unsigned int *)&g_gtmenu_item_panel_car_entries + 4) & 0xffffff;
    return var2;
}


extern unsigned char g_race_block_base;
void load_overlay_with_callback(void *src, void *dst);

void GTMenuLoadRaceBlockRecord(void)
{
    Record table[8];

    load_overlay_with_callback(g_gtmenu_compressed_text_records, table);
    g_gtmenu_panel_text_record = table[g_race_block_base];
}

int GTMenuGetPanelRecordTable(void)
{
    return s_gtmenu_panel_key_value_table;
}


void GTMenuSetPanelResourceBuffers(int arg, int base)
{
    s_gtmenu_shared_resource_buffer = base;
    s_gtmenu_panel_load_buffer = arg;
    s_gtmenu_shared_resource_payload = base + 4;
    s_gtmenu_panel_tile_table = base + 0x6000;
    s_gtmenu_panel_group_buffer = s_gtmenu_panel_tile_table + 0x2800;
}

extern unsigned char g_race_block_base;
static unsigned int gtmenu_load_panel_index_and_records(char *buffer, unsigned int capacity);
int race_load_arc_data();

unsigned int GTMenuLoadPanelResourceTables(unsigned int buffer, unsigned int capacity)
{
    struct Page { unsigned short a, b, file, second; };
    struct Page *pages;
    unsigned int used, bytes;

    g_gtmenu_loaded_shared_resource_index = -1;
    s_gtmenu_resource_page_index = g_race_block_base;
    used = gtmenu_load_panel_index_and_records((char *)buffer, 5120);
    buffer += used;
    g_gtmenu_shared_resource_offsets = buffer;
#if GT2_US_ARCADE
    race_load_arc_data(181, buffer);
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    race_load_arc_data(85, buffer);
#else
    race_load_arc_data(196, buffer);
#endif
    bytes = *(unsigned int *)buffer * 4 + 8;
    used += bytes;
    pages = (struct Page *)&g_gtmenu_page_resource_file_ids[0];
    buffer += bytes;
    s_gtmenu_panel_resource_offsets = buffer;
    race_load_arc_data(pages[s_gtmenu_resource_page_index].second, buffer);
    bytes = *(unsigned int *)buffer * 4 + 8;
    return used + bytes;
}

extern void volume_read_file_alt(int, char *);
static unsigned int gtmenu_load_panel_index_and_records(char *buffer, unsigned int capacity)
{
    struct Page { unsigned short a, b, file, d; };
    struct Page *pages = (struct Page *)&g_gtmenu_page_resource_file_ids[0];
    unsigned int bytes;

    volume_read_file_alt(pages[s_gtmenu_resource_page_index].file, buffer);
    g_gtmenu_panel_index_table = (int)buffer;
    bytes = *(unsigned int *)buffer + 1;
    bytes = (bytes & ~1) << 1;
    buffer += bytes + 4;
    bytes += 8;
    s_gtmenu_panel_key_value_table = (int)buffer;
    return bytes + *(unsigned int *)buffer * 8;
}

extern int g_gtmenu_panel_entry_count;
extern int g_gtmenu_panel_flags;
void gpu_dma_sync(void);
void gpu_load_image();

extern int g_gtmenu_page_resource_file_ids[14];
void GTMenuLoadRaceBlockTexturePage(void *pixels)
{
    struct Page { unsigned short fields[4]; };
    struct Page *pages = (struct Page *)&g_gtmenu_page_resource_file_ids[0];
    short rect[4];
    unsigned int page;

    g_gtmenu_panel_entry_count = 0;
    page = pages[s_gtmenu_resource_page_index].fields[1];
    g_gtmenu_panel_flags = 0;
    volume_read_file_alt(page, pixels);
    rect[0] = 704;
    rect[2] = 64;
    rect[1] = 0;
    rect[3] = 256;
    gpu_load_image(rect, pixels, 0);
    gpu_dma_sync();
}

unsigned int gtmenu_lookup_panel_key_value(key)
unsigned int key;
{
    struct Entry {
        unsigned int key;
        unsigned int value;
    } *e;
    int *table = (int *)s_gtmenu_panel_key_value_table;
    int lo = -1;
    int hi = *table++;
    int mid;

    do {
        mid = (lo + hi) >> 1;
        e = &((struct Entry *)table)[mid];
        if (e->key == key)
            return e->value;
        if (e->key < key)
            lo = mid;
        else
            hi = mid;
    } while (lo + 1 != hi);
    return 0;
}

static int gtmenu_stream_panel_resource_entry();

static unsigned int gtmenu_stream_shared_panel_resource(unsigned int arg1, unsigned int arg2)
{
#if GT2_US_ARCADE
    enum { volumeFile = 180 };
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    enum { volumeFile = 84 };
#else
    enum { volumeFile = 195 };
#endif
    unsigned int var1;
    unsigned int var2;

    var1 = *(unsigned int *)&g_gtmenu_shared_resource_offsets;
    var2 = gtmenu_stream_panel_resource_entry(volumeFile, arg1, var1, arg2);
    return var2;
}
static int gtmenu_read_panel_resource_entry();
static unsigned int gtmenu_seek_panel_resource_entry();

static unsigned int gtmenu_read_or_seek_panel_event(unsigned int index, unsigned int dest)
{
    struct Page { unsigned short file, fields[3]; };

    if (!dest) {
        struct Page *pages = (struct Page *)&g_gtmenu_page_resource_file_ids[0];
        gtmenu_seek_panel_resource_entry(pages[s_gtmenu_resource_page_index].file, index, s_gtmenu_panel_resource_offsets);
        return 0;
    } else {
        struct Page *pages = (struct Page *)&g_gtmenu_page_resource_file_ids[0];
        return gtmenu_read_panel_resource_entry(pages[s_gtmenu_resource_page_index].file, index, s_gtmenu_panel_resource_offsets, dest);
    }
}

extern unsigned short g_archive_file_offset_indices[];
extern struct { unsigned int header[4]; unsigned int offsets[1]; } g_volume_directory;
extern int volume_read_at_offset_alt();
static int gtmenu_read_panel_resource_entry(file, index, table, dest)
int file, index;
unsigned int *table;
void *dest;
{
    unsigned int start, size;
    table++;
    start = table[index];
    size = table[index + 1] - start;
    volume_read_at_offset_alt(dest, (start & ~3) + (g_volume_directory.offsets[g_archive_file_offset_indices[file]] & ~2047), size);
    return size;
}

extern unsigned short g_cd_stream_sector_byte_offset;
extern void cd_stream_prepare_buffer_read(int file, int sector, int size, int flags);
extern int cd_stream_cmd(int);
static unsigned int gtmenu_seek_panel_resource_entry(file, index, table)
int file, index;
unsigned int *table;
{
    unsigned int pos;
    table++;
    pos = (table[index] & ~3) + (g_volume_directory.offsets[g_archive_file_offset_indices[file]] & ~2047);
    cd_stream_prepare_buffer_read(0, pos >> 11, 0, 0);
    g_cd_stream_sector_byte_offset = 0;
    return cd_stream_cmd(9);
}

static int gtmenu_stream_panel_texture_data(unsigned char *, unsigned int, int);
static int gtmenu_stream_panel_resource_entry(file, index, table, dest)
int file, index;
unsigned int *table;
void *dest;
{
    unsigned int start, size;
    table++;
    start = table[index];
    size = table[index + 1] - start;
    gtmenu_stream_panel_texture_data(dest, (start & ~3) + (g_volume_directory.offsets[g_archive_file_offset_indices[file]] & ~2047), size);
    return size;
}

static void gtmenu_apply_panel_event_data(unsigned char *p);

void GTMenuSetPanelEvent(int index, int event)
{
    int previous;

    if (index < 0)
        index = ((unsigned short *)g_gtmenu_panel_index_table)[index + 2];
    gpu_dma_sync();
    gtmenu_read_or_seek_panel_event(index, s_gtmenu_panel_load_buffer);
    previous = g_gtmenu_loaded_shared_resource_index;
    gtmenu_apply_panel_event_data((unsigned char *)s_gtmenu_panel_load_buffer);
    if (previous != g_gtmenu_loaded_shared_resource_index)
        gtmenu_read_or_seek_panel_event(index, 0);
}

int crt_memcpy();

static unsigned char *gtmenu_load_panel_tile_data(unsigned int *data)
{
    unsigned int size, count;
    unsigned char *palette;
    struct { short x, y, w, h; } rect, *r;

    unsigned int *header = data++;
    size = (header[1] + 1) * 4;
    crt_memcpy(s_gtmenu_panel_tile_table, data, size);
    palette = (unsigned char *)data + size;
    r = &rect;
    rect.x = 576;
    rect.y = 248;
    rect.w = 64;
    rect.h = 8;
    gpu_load_image(r, palette, 0);
    data = (unsigned int *)(palette + 1028);
    count = *(unsigned int *)(palette + 1024);
    rect.x = 640;
    rect.y = 256;
    rect.w = 128;
    rect.h = (count / 32) * 8;
    if (count % 32)
        rect.h += 8;
    gpu_load_image(r, data, 0);
    gpu_dma_sync();
    return palette;
}

static unsigned char *gtmenu_upload_shared_panel_image_strip(unsigned char *data)
{
    struct { short x, y, w, h; } rect;
    unsigned char *pixels = data + 0x1f84;

    rect.x = 0;
    rect.y = 504;
    rect.w = 512;
    rect.h = 8;
    gpu_load_image(&rect, pixels, 0);
    gpu_dma_sync();
    return pixels;
}

extern int g_gtmenu_active_panel_ptr;
static void gtmenu_append_panel_entries(void *, int);

static void gtmenu_apply_panel_event_data(unsigned char *p)
{
    unsigned char *start;
    unsigned int groups, i, count, index;

    g_gtmenu_panel_entry_count = 0;
    start = p + 4;
    groups = *(unsigned int *)(p + 4);
    p += 8;
    i = 0;
next_group:
    if (i < groups) {
        unsigned short n = ((unsigned short *)p)[1];
        i++;
        p += 4 + *(unsigned short *)p * 12;
        gtmenu_append_panel_entries(p, n);
        p += n * 76;
        goto next_group;
    }
    crt_memcpy(s_gtmenu_panel_group_buffer, start, p - start);
    count = *(unsigned int *)p;
    p += 4;
    gtmenu_append_panel_entries(p, count);
    p += count * 76;
    g_gtmenu_panel_flags = *(int *)p;
    p += 4;
    g_gtmenu_active_panel_ptr = *(int *)p;
    p += 4;
    index = *(unsigned int *)p;
    p += 4;
    gtmenu_load_panel_tile_data((unsigned int *)p);
    if (index != g_gtmenu_loaded_shared_resource_index) {
        gtmenu_stream_shared_panel_resource(index, s_gtmenu_shared_resource_buffer);
        gtmenu_upload_shared_panel_image_strip((unsigned char *)s_gtmenu_shared_resource_buffer);
    }
    g_gtmenu_loaded_shared_resource_index = index;
}

extern char g_gtmenu_panel_entries[][76];

static void gtmenu_append_panel_entries(void *src, int count)
{
    struct Entry { int words[19]; };
    struct Entry *entries = src;

    while (count > 0) {
        if (g_gtmenu_panel_entry_count >= 64)
            break;
        *(struct Entry *)g_gtmenu_panel_entries[g_gtmenu_panel_entry_count] = *entries++;
        g_gtmenu_panel_entry_count++;
        count--;
    }
}

void GTMenuDrawEventPanels(unsigned int ot, unsigned int first, unsigned int last)
{
    unsigned int link;
    __asm__ ("lwl %0, 2(%1)" : "=r"(link) : "r"(ot), "m"(*(unsigned int *)ot));
    __asm__ ("swl %1, 2(%2)" : "=m"(*(unsigned int *)last) : "r"(link), "r"(last));
    __asm__ ("swl %1, 2(%2)" : "=m"(*(unsigned int *)ot) : "r"(first << 8), "r"(ot));
}

extern char g_gtmenu_panel_entries[][76];

void *GTMenuGetPanelEntry(index)
int index;
{
    if (index >= g_gtmenu_panel_entry_count)
        return 0;
    return g_gtmenu_panel_entries[index];
}

typedef struct {
    unsigned char *buf0;
    unsigned char *arg0;
    unsigned char *buf1;
    unsigned int field_0c;
    int offset;
    int arg2;
    unsigned int field_18;
    short field_1c;
    short field_1e;
    short field_20;
    short field_22;
    unsigned char field_24;
    unsigned char field_25;
} StreamState;
typedef struct StreamDriver {
    unsigned char pad_00[44];
    unsigned int (*callback)();
    unsigned char pad_30[8];
    short offset;
    unsigned char pad_3a[10];
    volatile unsigned int sector;
    unsigned char pad_48[24];
    unsigned int previous;
    unsigned char pad_64[259];
    unsigned char active;
} StreamDriver;
StreamState g_gtmenu_texture_stream_state GTMENU_BSS;
extern struct StreamDriver g_cd_stream_state;
extern unsigned int g_volume_base_lba;
void cd_stream_prepare_buffer_read(int file, int sector, int size, int flags);
int cd_stream_wait_until_idle();
extern void processTextureRect(void *, void *, int);
extern void gpu_dma_sync(void);

static unsigned int gtmenu_process_texture_stream_sector(StreamState *s)
{
    unsigned char *src = s->buf0;
    unsigned char *dst = s->arg0;
    unsigned char *buf = s->buf1;
    unsigned int extra;

    s->field_25 = 1;
    switch (s->field_24) {
    case 0:
        src += s->offset;
        s->field_0c = 2048 - s->offset;
        bcopy(src, dst, 2048 - s->offset);
        s->field_24 = 1;
        break;
    case 1:
        memcpy(dst + s->field_0c, src, 2048);
        s->field_0c += 2048;
        if (s->field_0c >= 16384) {
            extra = s->field_0c - 16384;
            bcopy(src + (2048 - extra), buf, extra);
            s->field_18 = extra;
            s->field_24 = 2;
        }
        break;
    case 2:
        memcpy(buf + s->field_18, src, 2048);
        s->field_0c += 2048;
        s->field_18 += 2048;
        if (s->field_18 >= 4096) {
            processTextureRect(&s->field_1c, s->buf1, 0);
            gpu_dma_sync();
            s->field_1e += 8;
            s->field_18 -= 4096;
            bcopy(s->buf1 + 4096, s->buf1, s->field_18);
        }
        if (s->field_0c >= s->arg2)
            s->field_24 = 3;
        break;
    case 3:
        return 1;
    }
    return 0;
}

static void gtmenu_reset_texture_stream_progress(void)
{
    StreamState *s = &g_gtmenu_texture_stream_state;

    s->field_0c = 0;
    s->field_24 = 0;
    s->field_25 = 0;
    s->field_18 = 0;
    s->field_1e = 0;
}

extern unsigned int gtmenu_texture_stream_sector_callback(unsigned int sector, unsigned int arg2);
__asm__(".text\n"
        ".align 2\n"
        ".globl gtmenu_texture_stream_sector_callback\n"
        "gtmenu_texture_stream_sector_callback:\n"
        "\taddu $6, $5, $0\n"
        "\taddu $5, $4, $0\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static unsigned int gtmenu_texture_stream_sector_callback_body(StreamDriver *driver, unsigned int sector, unsigned int arg2)
    __asm__(".L_gtmenu_texture_stream_sector_callback_body_body");
static unsigned int gtmenu_texture_stream_sector_callback_body(StreamDriver *driver, unsigned int sector, unsigned int arg2)
{
    unsigned int result = 8;
    StreamState *s = &g_gtmenu_texture_stream_state;
    unsigned int next = sector + 1;
    unsigned int current = driver->sector;

    driver->previous = current;
    if (sector == current) {
        result = 0;
        driver->sector = next;
        CdGetSector(s->buf0, 512);
        if (gtmenu_process_texture_stream_sector(s)) {
            driver->active = 0;
            result = 2;
        }
    }
    return result;
}

static int gtmenu_stream_panel_texture_data(unsigned char *arg0, unsigned int pos, int arg2)
{
    unsigned char buf0[2048];
    unsigned char buf1[6144];
    unsigned int offset;
    StreamState *s = &g_gtmenu_texture_stream_state;

    s->arg0 = arg0;
    s->buf0 = buf0;
    s->buf1 = buf1;
    s->field_1c = 768;
    s->field_20 = 256;
    s->field_22 = 8;
    s->field_24 = 0;
    s->field_25 = 0;
    s->field_18 = 0;
    s->field_1e = 0;
    s->arg2 = arg2;
    pos = ((g_volume_base_lba + (pos >> 11)) << 11) | (pos & 0x7ff);
    cd_stream_prepare_buffer_read(0, pos >> 11, arg2, 0);
    offset = pos & 0x7ff;
    g_cd_stream_state.offset = offset;
    g_cd_stream_state.callback = gtmenu_texture_stream_sector_callback;
    s->offset = offset;
    cd_stream_wait_until_idle(gtmenu_reset_texture_stream_progress);
    return arg2;
}

extern struct TableDirectory *g_car_data_table_directory;
int table_directory_find_index_by_key(unsigned int, unsigned int, unsigned int);

struct StrideTable {
    char *base;
    unsigned short stride;
};
struct TableDirectory {
    char header[6];
    unsigned short selector;
    struct StrideTable tables[1];
};
extern struct TableDirectory *override_table_directory;
signed char *call_skip_packed_entries(struct TableDirectory *group, int table, int row);
int crt_strcmp(const char *, const char *);
void *table_directory_get_entry(struct TableDirectory *group, int table, int index);

static void *gtmenu_get_event_table_entry(int index)
{
    return table_directory_get_entry(override_table_directory, 0, index);
}

unsigned short *GTMenuLookupEvent(char *name)
{
    struct TableDirectory *directory = override_table_directory;
    int count = ((unsigned short *)directory)[7];
    unsigned short *entry;
    int i;

    for (i = 0; i < count; i++) {
        entry = gtmenu_get_event_table_entry(i);
        if (crt_strcmp(name, (char *)call_skip_packed_entries(directory, 0, *entry)) == 0) {
            return entry;
        }
    }
    return 0;
}

int GTMenuLookupCarDataById(unsigned int id)
{
    return table_directory_find_index_by_key((unsigned int)g_car_data_table_directory, 29, id);
}

struct MenuTable29Entry {
    unsigned int id;
    unsigned short field_4;
    unsigned char field_6;
    unsigned char field_7;
};


struct MenuCarData {
    unsigned int id;
    unsigned char pad_4[24];
    unsigned short row;
    unsigned char pad_1e[26];
    unsigned short index;
};

void GTMenuLoadCarData(struct MenuCarData *dest, int index)
{
    struct TableDirectory *directory = g_car_data_table_directory;
    struct MenuTable29Entry *entry = table_directory_get_entry(directory, 29, index);
    unsigned int id = entry->id;
    unsigned int value = entry->field_7;

    if (id == 0) {
        unsigned char *row = table_directory_get_entry(directory, 5, dest->row);
        if (row[14] != 0) {
            value = entry->field_6;
        }
    }
    dest->id = id | ((value & 31) << 8);
    dest->index = index;
}

unsigned int GTMenuGetCarTable29Value(unsigned int id, unsigned int alternate)
{
    int index = GTMenuLookupCarDataById(id);
    struct MenuTable29Entry *entry = table_directory_get_entry(g_car_data_table_directory, 29, index);
    unsigned int value = entry->field_7;

    if (alternate) {
        value = entry->field_6;
    }
    return value;
}

int g_gtmenu_last_packet_command = 0;
static int s_gtmenu_packet_word_count = 0;
int g_gtmenu_packet_chain_head GTMENU_BSS;
unsigned int g_gtmenu_car_list_table_buffer[GTMENU_ITEM_BUFFER_WORDS] GTMENU_BSS8;

static unsigned int gtmenu_begin_panel_packet_chain(unsigned int arg1)
{
    *(unsigned int *)&g_gtmenu_packet_chain_head = arg1;
    *(unsigned char *)&s_gtmenu_packet_word_count = 0;
    *(unsigned int *)&g_gtmenu_last_packet_command = 0xffffffff;
    return arg1 + 4;
}

static void *gtmenu_reserve_panel_packet_words(unsigned int arg1, int arg2)
{
    unsigned int p = arg1;
    int len = *(unsigned char *)&s_gtmenu_packet_word_count;

    if (len + arg2 > 16) {
        ((unsigned char *)g_gtmenu_packet_chain_head)[3] = len;
        __asm__ ("swl %1, 2(%2)" : "=m"(*(unsigned int *)g_gtmenu_packet_chain_head) : "r"(p << 8), "r"(g_gtmenu_packet_chain_head));
        len = 0;
        g_gtmenu_packet_chain_head = p;
        p += 4;
        *(unsigned char *)&s_gtmenu_packet_word_count = 0;
    }
    *(unsigned char *)&s_gtmenu_packet_word_count = len + arg2;
    return (void *)p;
}

static unsigned int gtmenu_emit_draw_mode_if_changed(unsigned int arg1, unsigned int arg2)
{
    unsigned char var1;
    unsigned int var2;

    var1 = *(unsigned int *)&g_gtmenu_last_packet_command == arg2;
    if (var1) {
        return arg1;
    }
    *(unsigned int *)&g_gtmenu_last_packet_command = arg2;
    var2 = gtmenu_reserve_panel_packet_words(arg1, 1);
    *(unsigned int *)(void *)var2 = arg2;
    return var2 + 4;
}

static unsigned int *gtmenu_finish_panel_packet_chain(void)
{
    ((unsigned char *)g_gtmenu_packet_chain_head)[3] = *(unsigned char *)&s_gtmenu_packet_word_count;
    __asm__ ("swl %1, 2(%2)" : "=m"(*(unsigned int *)g_gtmenu_packet_chain_head) : "r"(-256), "r"(g_gtmenu_packet_chain_head));
    return (unsigned int *)g_gtmenu_packet_chain_head;
}

static unsigned int gtmenu_emit_solid_glyph_tile(unsigned int packet, unsigned int glyph)
{
    struct GlyphTile {
        unsigned int tag, color;
        short x, y, w, h;
    } *tile;
    int x = (glyph & 63) << 4;
    int y = (glyph >> 5) & 0x7f8;
    int attr = (glyph >> 16) & 0x7fff;
    int r = (attr & 31) << 3;
    int g = (attr >> 2) & 0xf8;
    int b = (attr >> 7) & 0xf8;
    unsigned int color = r | (g << 8) | (b << 16);

    if (!(g_gtmenu_panel_flags & 0x200) || color) {
        packet = (unsigned int)gtmenu_reserve_panel_packet_words(packet, 3);
        tile = (struct GlyphTile *)(packet - 4);
        tile->color = color | 0x60000000;
        tile->x = x;
        tile->y = y;
        tile->w = 16;
        tile->h = 8;
        return (unsigned int)(tile + 1);
    }
    return packet;
}

static unsigned int gtmenu_emit_4bpp_glyph_sprite(unsigned int packet, unsigned int glyph)
{
    unsigned int attr = glyph >> 16;
    unsigned int page;
    unsigned short cx, cy;
    struct GlyphSprite {
        unsigned int tag, color;
        short x0, y0;
        unsigned char u0, v0;
        unsigned short clut;
        short w, h;
    } *sprt;

    packet = gtmenu_emit_draw_mode_if_changed(packet, 0xe100001a | (attr & 16) >> 4);
    sprt = (struct GlyphSprite *)((unsigned int)gtmenu_reserve_panel_packet_words(packet, 4) - 4);
    sprt->color = 0x64808080;
    sprt->x0 = (glyph & 0xff) << 4;
    sprt->y0 = (glyph >> 5) & 0x7f8;
    sprt->u0 = (attr << 4) & 0xf0;
    sprt->v0 = (glyph >> 18) & 0xf8;
    page = glyph >> 27;
    cx = (page & 3) | 36;
    cy = (page & 28) | 992;
    sprt->clut = cx | (cy << 4);
    sprt->w = 16;
    sprt->h = 8;
    return (unsigned int)(sprt + 1);
}

static unsigned int gtmenu_emit_8bpp_glyph_sprite(unsigned int packet, unsigned int glyph);

#include <libgte.h>
#include <libgpu.h>

static unsigned int gtmenu_emit_8bpp_glyph_sprite(unsigned int packet, unsigned int glyph)
{
    unsigned int attr = glyph >> 16;
    unsigned int page;
    SPRT *sprt;

    packet = gtmenu_emit_draw_mode_if_changed(packet, 0xe1000080 | (attr & 0x400) >> 6 | (attr & 0x10) >> 3 | 0xc);
    sprt = (SPRT *)((unsigned int)gtmenu_reserve_panel_packet_words(packet, 4) - 4);
    *(unsigned int *)&sprt->r0 = 0x64808080;
    sprt->x0 = (glyph & 0xff) << 4;
    sprt->y0 = (glyph >> 5) & 0x7f8;
    sprt->u0 = (attr << 4) & 0xf0;
    sprt->v0 = (glyph >> 18) & 0xf8;
    page = glyph >> 28;
    sprt->clut = (page & 1) << 4 | ((page & 0xe) | 0x3f0) << 5;
    sprt->w = 16;
    sprt->h = 8;
    return (unsigned int)(sprt + 1);
}

static unsigned int gtmenu_emit_panel_glyph_grid(unsigned int *glyphs, unsigned int packet)
{
    unsigned int **cursor;
    unsigned int glyph;
    int row;
    int col;

    row = 0;
    for (;;) {
        if (row >= 63)
            goto done;
        col = 0;
        cursor = &glyphs;
        for (;; col++) {
            if (col >= 32)
                goto end_row;
            glyph = *(*cursor)++;
            if (glyph & 0x80)
                packet = gtmenu_emit_solid_glyph_tile(packet, glyph);
            else
                packet = gtmenu_emit_8bpp_glyph_sprite(packet, glyph);
        }
    end_row:
        row++;
    }
done:
    return packet;
}

static unsigned int gtmenu_emit_panel_glyph_list(unsigned int *data, unsigned int out)
{
    int i = 0;
    unsigned int **cursor = &data;
    unsigned int size = **cursor;
    int count;
    (*cursor)++;
    count = size;
next:
    if (i < count) {
        unsigned int value = *(*cursor)++;
        if (value & 128)
            out = gtmenu_emit_solid_glyph_tile(out, value);
        else
            out = gtmenu_emit_4bpp_glyph_sprite(out, value);
        i++;
        goto next;
    }
    return out;
}

static unsigned int gtmenu_emit_panel_sprite_groups(unsigned int *data, unsigned int packet)
{
    int count;
    int i = 0;
    unsigned int **cursor = &data;
    unsigned int size = **cursor;
    (*cursor)++;
    count = size;
    for (;;) {
        if (i >= count) goto done;
        {
            unsigned short **header = (unsigned short **)&data;
            unsigned short n = **header;
            unsigned short skip, **p;
            unsigned int left, extra;
            (*header)++;
            skip = **header;
            (*header)++;
            p = (unsigned short **)&data;
            left = n;
            extra = skip;
    item:
            if (left) {
                struct Sprite {
                    unsigned int tag, color, xy;
                    unsigned short uv, clut;
                    unsigned int wh;
                } *s;
                unsigned short x, y, uv, wh, page, clut;
                unsigned int px, py, dims;
                x = **p;
                (*p)++;
                y = **p;
                (*p)++;
                uv = **p;
                (*p)++;
                wh = **p;
                (*p)++;
                page = **p;
                (*p)++;
                clut = **p;
                (*p)++;
                px = x;
                py = y;
                dims = wh;
                packet = gtmenu_emit_draw_mode_if_changed(packet, 0xe1000000 | (page & 31));
                packet = (unsigned int)gtmenu_reserve_panel_packet_words(packet, 4);
                s = (struct Sprite *)(packet - 4);
                s->color = 0x64808080;
                s->xy = (py << 16) | px;
                s->uv = uv;
                s->clut = clut;
                s->wh = ((dims & 0xff00) << 8) | (dims & 255);
                packet = (unsigned int)(s + 1);
                left--;
                goto item;
            }
            data += extra * 19;
            i++;
        }
    }
done:
    return packet;
}

extern int g_gtmenu_car_variant_text_indices;
extern int g_gtmenu_car_variant_text_table;
extern int g_gtmenu_car_variant_text_is_byte_encoded;
int get_asset_pack_size();

unsigned int *GTMenuEvaluatePanelEvent(int event, unsigned int packet)
{
    unsigned int *data;
    packet = gtmenu_begin_panel_packet_chain(packet);
    packet = gtmenu_emit_panel_glyph_grid((unsigned int *)s_gtmenu_shared_resource_payload, packet);
    packet = gtmenu_emit_panel_glyph_list((unsigned int *)s_gtmenu_panel_tile_table, packet);
    data = (unsigned int *)s_gtmenu_panel_group_buffer;
    if (*data) {
        ((void (*)())gtmenu_emit_panel_sprite_groups)(data, packet);
    }
    return gtmenu_finish_panel_packet_chain();
}

unsigned int GTMenuLoadCarVariantTextTables(unsigned int mode, unsigned int base)
{
    unsigned int id;
    g_gtmenu_car_variant_text_is_byte_encoded = mode;
    g_gtmenu_car_variant_text_indices = base;
    race_load_arc_data(0, base);
    base += (get_asset_pack_size(0) + 3) & ~3;
#if GT2_EARLY_JP_ARCADE_LAYOUT
    id = 3;
    if (!mode)
        id = 2;
#else
    id = 5;
    if (!mode)
        id = 4;
#endif
    g_gtmenu_car_variant_text_table = base;
    race_load_arc_data(id, base);
    return g_gtmenu_car_variant_text_indices;
}

static unsigned int gtmenu_get_car_variant_text_indices(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;

    var1 = arg1 + (unsigned int)*(unsigned short *)(void *)(arg1 + (arg2 << 1) + 8);
    return var1;
}

static unsigned int gtmenu_get_text_by_relative_offset(unsigned int base, unsigned int index);

static void *gtmenu_lookup_car_variant_text(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;

    var1 = *(unsigned int *)&g_gtmenu_car_variant_text_table;
    var2 = *(unsigned short *)(void *)(arg1 + (arg2 << 1));
    var3 = gtmenu_get_text_by_relative_offset(var1, var2);
    return (void *)var3;
}

static unsigned int gtmenu_get_text_by_relative_offset(unsigned int base, unsigned int index)
{
    return base + *(unsigned short *)(base + (index << 1));
}

unsigned int find_car_table_entry_index(unsigned int arg1);
unsigned int find_car_variant_index(unsigned int table, unsigned int ch);

unsigned int GTMenuCopyCarVariantText(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;
    unsigned int var4;
    void *var5;

    var1 = find_car_table_entry_index(arg2);
    var2 = find_car_variant_index(arg2, arg3);
    var3 = *(unsigned int *)&g_gtmenu_car_variant_text_indices;
    var4 = gtmenu_get_car_variant_text_indices(var3, var1);
    var5 = gtmenu_lookup_car_variant_text(var4, var2);
    if (!g_gtmenu_car_variant_text_is_byte_encoded) {
        unsigned short *src = var5, *dst = (unsigned short *)arg1;
        while ((*dst++ = *src++) != 0) {}
    } else {
        unsigned char *src = var5;
        unsigned short *dst = (unsigned short *)arg1;
        while ((*dst++ = *src++) != 0) {}
    }
    return arg1;
}

unsigned int GTMenuGetItemTableEntry(unsigned int table, int index)
{
    unsigned int var1;

    var1 = table + (unsigned int)*(unsigned short *)(void *)(table + ((unsigned int)index << 2));
    return var1;
}

void *GTMenuGetItemCountPtr(unsigned int arg1, unsigned int arg2)
{
    return (void *)(arg1 + (arg2 << 2) + 2);
}

unsigned int GTMenuGetItemTable(void)
{
    return (unsigned int)&g_gtmenu_car_list_table_buffer;
}
