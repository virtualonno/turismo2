#include "gt2_config.h"
#include "gt2_timing.h"
#include <string.h>
#include "arcade_dispatch.h"
#include "race_game_state.h"
#include "car_prep_entry.h"
#include "arcade_slot_data.h"
#include "arcade_record_flags.h"
#include "arcade_entry.h"
#include "arcade_sequence.h"
#include "race.h"
#include "carprep_setup.h"
#include "arcade_channels.h"
#include "arcade_menu_support.h"

extern unsigned char g_arcade_car_load_buffer_2_p1[0x8000];

int get_car_variant_values_and_codes();

typedef struct {
    unsigned char pad[92];
    CarPrepEntry entries[1];
} CarPrepList;

char *get_car_variant_trailing_data(int id);
void build_packed_car_record(void *src, CarRecord *dst);
void buildCarSettingsFromRecord(CarRecord *rec, void *data);

typedef struct {
    int car_id;
    char pad_4, color_id;
    unsigned short color, model;
} CarPick;

static void arcade_load_selected_race_block_record(void);
extern void *arcade_construct_menu(void *arg1);
extern void arcade_menu_set_root_page(ArcadeMenuPageSetup *arg1, unsigned int arg2);
extern int exec__14ScreenViewLoop(void *);
extern void destroy_arcade_menu(void *, int) __asm__("_._10ArcadeMenu");
extern void __16ArcadeRacingMenu(void *);
extern void destroy_arcade_racing_menu(void *, int) __asm__("_._16ArcadeRacingMenu");
extern void overlay_return(int);
extern int disp_wait_vsync(int);
extern unsigned int next_seeded_random(int *);
extern void overlay_switch_to_entry(int, ...);
extern void ovl1_title_entry(void);
extern void movie_entry_ending();
extern void race_session_overlay_entry(int);
extern int g_arcade_entry_mode_stack_entry[];
extern signed char g_arcade_menu_exit_action;
extern unsigned char g_overlay_transition_state[];
extern unsigned char g_race_block_base;
typedef struct {
    char row, column, mode, pad3;
    short level, page, slot;
    char pad10[6];
    int id;
    char channel, pad21;
    short color;
    char flags, pad25[3];
    CarRecord record;
    short pages[2], slots[2];
    int ids[2];
    char channels[2];
    short colors[2];
    char carFlags[2];
    char name[256];
    int course;
    short option, pad446;
    CarRecord records[2];
    int field_712, setting, field_720;
} ArcadeRaceMenu;

typedef struct {
    int seed1, seed2;
#if GT2_STANDARD_LAYOUT
    short setting;
#endif
    short mode, count;
    char name[64];
    struct { int id; short color; } cars[6];
} ArcadeRoster;

typedef struct {
    int field_0, value;
    CarRecord rec;
    int car_id;
    char pad[20];
} ArcadeGarageCar;

typedef struct {
    int field_0;
    ArcadeGarageCar cars[100];
    char pad[20];
} ArcadeGaragePage;

typedef struct {
    unsigned char pad_0x0[2];
    unsigned char field_0x2;
    unsigned char pad_0x3[713];
    unsigned int field_0x2cc;
    unsigned int field_0x2d0;
} ArcadeRaceMenuSnapshot;
extern ArcadeRaceMenuSnapshot g_arcade_race_menu_snapshot;
extern ArcadeRoster g_arcadeRaceRoster;
extern int g_arcade_race_course_image_ptr, g_arcade_race_uses_garage_car;
unsigned char g_arcadeRecordDefaultPromptText[] = "";
static const char arcade_event_ids[][4] = {
    "A0S", "A0A", "A0B", "A0C",
    "A1S", "A1A", "A1B", "A1C",
    "A2S", "A2A", "A2B", "A2C",
    "A3S", "A3A", "A3B", "A3C",
};
const char *g_arcadeRaceCodeTable[][4] = {
    { arcade_event_ids[0], arcade_event_ids[1], arcade_event_ids[2], arcade_event_ids[3] },
    { arcade_event_ids[4], arcade_event_ids[5], arcade_event_ids[6], arcade_event_ids[7] },
    { arcade_event_ids[8], arcade_event_ids[9], arcade_event_ids[10], arcade_event_ids[11] },
    { arcade_event_ids[12], arcade_event_ids[13], arcade_event_ids[14], arcade_event_ids[15] },
};
char g_arcadeRaceOptionByRow[] = { 1, 2, 4, 1 };
#if GT2_EARLY_JP_ARCADE_LAYOUT
unsigned char g_arcadeEmptyGarageMessage[] = "\xa5\xac\xa5\xec\xa1\xbc\xa5\xb8\xa4\xcb\xbc\xd6\xa4\xcf\xa4\xa2\xa4\xea\xa4\xde\xa4\xbb\xa4\xf3\xa1\xa3";
#endif
const char g_arcadeTimeTrialRaceCode[] = "ATT";
const char g_arcadeTwoPlayerRaceCode[] = "A2P";
const char g_arcadeEmptyCarVariantText[8] = "";

static void arcade_build_race_setup(int seed1, int seed2, ArcadeRaceMenu *menu)
{
    extern CarPrepEntry *GTMenuPreparePackedCarEntry(CarPrepList *, int, int, int, int, int, int, void *);
    extern RaceSetup *GTMenuCreateRaceSetupFromEvent(int, int, RaceDef *, void *, CarPick *, void *, CarPick *);
    extern RaceOpts g_race_options;
    extern char *g_license_test_table_directory;
    char *packed_directory_get_name_entry(void *, int);
    RaceDef *packed_directory_find_row_by_name(void *, const char *);
    void copy_string_to_second_16byte_field(RaceSetup *, const char *);
    void set_session_course_by_key(RaceSetup *, int);
    void *get_current_course_record(void);
    unsigned int get_car_variant_value_by_code(unsigned int, unsigned int);
    void *tables = g_license_test_table_directory;
    char *strings = g_license_test_table_directory;
    RaceSetup *setup;
    RaceDef *raceDef;
    CarRecord playerCarRecords[2];
    CarPick pick;
    int usesGarageCar = 0, playerOneUsesGarage = 0, playerTwoUsesGarage = 0;
    ArcadeGarageCar *playerOneGarageCar = 0, *playerTwoGarageCar = 0;
    int i, id, type, pageIndex;
    ArcadeRoster *roster;
    struct Flags { unsigned int enabled:1, mode:2; };

    switch (menu->mode) {
    case 0: {
        unsigned char *gs;
        int player;
        raceDef = packed_directory_find_row_by_name(tables, g_arcadeTimeTrialRaceCode);
        gs = (unsigned char *)&g_game_state;
        setup = (RaceSetup *)(gs + 0xbf7c);
        memset(setup, 0, sizeof(*setup));
        setup->tag = *(RaceTag *)(gs + 1);
        setup->kind[0] = 2;
        setup->kind[1] = 0;
        setup->kind[2] = 0;
        setup->b13 = 1;
        setup->b14 = 0;
        {
            int value = menu->level;
            setup->b15 = value;
        }
        copy_string_to_second_16byte_field(setup, g_arcadeTwoPlayerRaceCode);
        set_session_course_by_key(setup, menu->course);
        strcpy(setup->title, packed_directory_get_name_entry(tables, raceDef->title_id));
        setup->count = 2;
        setup->field_582 = -1;
        setup->field_584 = -1;
        setup->field_586 = 0;
        {
            struct Flags *flags = (struct Flags *)&setup->flags;
            int setting = menu->setting;
            setup->field_580 = 0;
            flags->enabled = setting != 1;
            flags->mode = 0;
        }
        for (player = 0; ; player++) {
            unsigned char *garageBase = (unsigned char *)&g_game_state;
            if (player >= 2) break;
            pageIndex = menu->pages[player];
            if (pageIndex < 0) {
                void *src = arcade_dispatch_channel((void *)menu->ids[player], menu->channels[player]);
                GTMenuPreparePackedCarEntry((CarPrepList *)setup, player, player, player + 3, menu->carFlags[player], menu->ids[player],
                              arcade_get_table_char(menu->ids[player], menu->colors[player]), src);
                build_packed_car_record(src, &playerCarRecords[player]);
            } else {
                ArcadeGaragePage *page = &((ArcadeGaragePage *)(garageBase + 15476))[pageIndex];
                {
                    unsigned long offset = menu->slots[player] * sizeof(ArcadeGarageCar) + sizeof(int);
                    playerCarRecords[player] = ((ArcadeGarageCar *)((char *)page + offset))->rec;
                }
                usesGarageCar = 1;
                if (player == 0) {
                    playerOneUsesGarage = 1;
                    playerOneGarageCar = &page->cars[menu->slots[player]];
                } else {
                    playerTwoUsesGarage = 1;
                    playerTwoGarageCar = &page->cars[menu->slots[player]];
                }
            }
        }
        g_race_options = raceDef->opts;
        break;
    }
    case 6: {
        unsigned char *gs;
        raceDef = packed_directory_find_row_by_name(tables, g_arcadeTimeTrialRaceCode);
        g_race_options = raceDef->opts;
        gs = (unsigned char *)&g_game_state;
        setup = (RaceSetup *)(gs + 0xbf7c);
        memset(setup, 0, sizeof(*setup));
        setup->tag = *(RaceTag *)(gs + 1);
        setup->kind[0] = 2;
        setup->kind[1] = 0;
        setup->kind[2] = 6;
        setup->b13 = 0;
        setup->b14 = 0;
        setup->b15 = 100;
        copy_string_to_second_16byte_field(setup, packed_directory_get_name_entry(strings, raceDef->name_id));
        set_session_course_by_key(setup, menu->course);
        strcpy(setup->title, packed_directory_get_name_entry(strings, raceDef->title_id));
        setup->count = 1;
        setup->field_582 = -1;
        setup->field_584 = -1;
        setup->field_586 = 0;
        {
            struct Flags *flags = (struct Flags *)&setup->flags;
            int setting = menu->setting;
            setup->field_580 = 0;
            flags->enabled = setting != 1;
            flags->mode = 0;
        }
        id = ((int *)get_current_course_record())[5];
        strcpy((char *)setup->pad_53c, g_arcadeEmptyCarVariantText);
        if (id)
            strcpy((char *)setup->pad_53c, get_car_variant_trailing_data(id));
        pageIndex = menu->page;
        if (pageIndex < 0) {
            void *src = arcade_dispatch_channel((void *)menu->id, menu->channel);
            GTMenuPreparePackedCarEntry((CarPrepList *)setup, 0, 0, 3, menu->flags, menu->id,
                          arcade_get_table_char(menu->id, menu->color), src);
            build_packed_car_record(src, &playerCarRecords[0]);
        } else {
            ArcadeGaragePage *page = &((ArcadeGaragePage *)(gs + 15476))[pageIndex];
            {
                unsigned long offset = menu->slot * sizeof(ArcadeGarageCar) + sizeof(int);
                playerCarRecords[0] = ((ArcadeGarageCar *)((char *)page + offset))->rec;
            }
            usesGarageCar = 1;
            playerOneUsesGarage = 1;
            playerOneGarageCar = &page->cars[menu->slot];
        }
        break;
    }
    case 4: {
        raceDef = packed_directory_find_row_by_name(tables, g_arcadeRaceCodeTable[(int)menu->row][(int)menu->column]);
        pageIndex = menu->page;
        if (pageIndex < 0) {
            void *src;
            pick.car_id = menu->id;
            pick.color_id = arcade_get_table_char(menu->id, menu->color);
            pick.pad_4 = menu->flags;
            src = arcade_dispatch_channel((void *)menu->id, menu->channel);
            setup = GTMenuCreateRaceSetupFromEvent(0, 0, raceDef, src, &pick, 0, 0);
            build_packed_car_record(src, &playerCarRecords[0]);
        } else {
            unsigned char *gs = (unsigned char *)&g_game_state;
            ArcadeGaragePage *page = &((ArcadeGaragePage *)(gs + 15476))[pageIndex];
            setup = GTMenuCreateRaceSetupFromEvent(0, 0, raceDef, 0, 0, 0, 0);
            {
                unsigned long offset = menu->slot * sizeof(ArcadeGarageCar) + sizeof(int);
                playerCarRecords[0] = ((ArcadeGarageCar *)((char *)page + offset))->rec;
            }
            usesGarageCar = 1;
            playerOneUsesGarage = 1;
            playerOneGarageCar = &page->cars[menu->slot];
        }
        setup->kind[1] = 0;
        {
            int value = menu->mode;
            setup->kind[2] = value;
        }
        {
            int value = menu->level;
            setup->b15 = value;
        }
        setup->count = 6;
        set_session_course_by_key(setup, menu->course);
        {
            int value = menu->option;
            setup->pad_57e[0] = value;
        }
        {
            int value = g_arcadeRaceOptionByRow[(int)menu->row];
            setup->pad_57e[1] = value;
        }
        break;
    }
    }
    ((ArcadeRaceMenu *)&g_arcade_race_menu_snapshot)->record = playerCarRecords[0];
    ((ArcadeRaceMenu *)&g_arcade_race_menu_snapshot)->records[0] = playerCarRecords[0];
    ((ArcadeRaceMenu *)&g_arcade_race_menu_snapshot)->records[1] = playerCarRecords[0];
    g_arcade_race_uses_garage_car = usesGarageCar;
    strcpy(g_arcadeRaceRoster.name, menu->name);
    i = 0;
#if GT2_STANDARD_LAYOUT
    g_arcadeRaceRoster.setting = menu->setting;
#endif
    {
        short mode = menu->mode;
        g_arcadeRaceRoster.seed1 = seed1;
        g_arcadeRaceRoster.seed2 = seed2;
        roster = &g_arcadeRaceRoster;
        roster->mode = mode;
    }
    roster->count = setup->count;
    for (;; i++) {
        CarPrepEntry *entry;
        int carId, value;
        roster = &g_arcadeRaceRoster;
        if (i >= setup->count) break;
        entry = &setup->entries[i];
        type = entry->type;
        switch (i) {
        case 0:
            if (!playerOneUsesGarage)
                goto use_entry;
            g_arcadeRaceRoster.cars[type].id = playerOneGarageCar->car_id;
            carId = playerOneGarageCar->car_id;
            value = playerOneGarageCar->value;
            roster->cars[type].color = get_car_variant_value_by_code(carId, value);
            break;
        case 1:
            if (!playerTwoUsesGarage)
                goto use_entry;
            g_arcadeRaceRoster.cars[type].id = playerTwoGarageCar->car_id;
            carId = playerTwoGarageCar->car_id;
            value = playerTwoGarageCar->value;
            roster->cars[type].color = get_car_variant_value_by_code(carId, value);
            break;
        default:
        use_entry:
            g_arcadeRaceRoster.cars[type].id = entry->car_id;
            carId = entry->car_id;
            value = entry->value;
            roster->cars[type].color = get_car_variant_value_by_code(carId, value);
        }
    }
    g_arcade_race_course_image_ptr = menu->field_720;
}

static void arcade_load_selected_race_block_record(void);

void arcade_run_menu_and_dispatch(void)
{
    int menu[302];
    int seed;
    int loopStatus;
    unsigned char *raceBlockBase;
    int offset;

    arcade_load_selected_race_block_record();
    arcade_construct_menu(menu);
    arcade_menu_set_root_page((ArcadeMenuPageSetup *)menu, (unsigned int)g_arcade_entry_mode_stack_entry);
    for (;;) {
        loopStatus = exec__14ScreenViewLoop(menu);
        if (loopStatus >= 2)
            continue;
        if (loopStatus >= 0)
            break;
    }
    destroy_arcade_menu(menu, 2);
    switch (g_arcade_menu_exit_action) {
    case 4:
        overlay_switch_to_entry(1, ovl1_title_entry, 0);
        break;
    case 0:
        g_overlay_transition_state[1] = 0;
        g_overlay_transition_state[2] = 0;
        overlay_return(1);
        break;
    case 2:
        g_overlay_transition_state[1] = 0;
        g_overlay_transition_state[2] = 0;
        overlay_switch_to_entry(5, movie_entry_ending, 1);
        break;
    case 3:
        g_overlay_transition_state[1] = 0;
        g_overlay_transition_state[2] = 0;
        overlay_switch_to_entry(5, movie_entry_ending, 0);
        break;
    case 1:
        seed = disp_wait_vsync(0);
        arcade_build_race_setup(next_seeded_random(&seed), next_seeded_random(&seed), (ArcadeRaceMenu *)&g_arcade_race_menu_snapshot);
        __16ArcadeRacingMenu(menu);
        for (;;) {
            loopStatus = exec__14ScreenViewLoop(menu);
            if (loopStatus >= 2)
                continue;
            if (loopStatus >= 0)
                break;
        }
        destroy_arcade_racing_menu(menu, 2);
        g_overlay_transition_state[1] = 1;
        g_overlay_transition_state[2] = 1;
        raceBlockBase = &g_race_block_base;
        offset = 0xc6c0;
        *(ArcadeRaceMenuSnapshot *)((unsigned int)(raceBlockBase + offset) & ~3) = g_arcade_race_menu_snapshot;
        overlay_return(3);
        overlay_switch_to_entry(0, race_session_overlay_entry, 0);
        break;
    }
}
#if GT2_US_ARCADE
extern const char g_arcadeUsPackedTextRecords[2112];
#elif GT2_EARLY_JP_ARCADE_LAYOUT
extern const char g_arcadeEarlyJpPackedTextRecords[1444];
#else
extern const char g_arcadeExtendedPackedTextRecords[1948];
#endif

extern unsigned char g_race_block_base;
extern unsigned char g_arcade_text_record_buffer[];
extern void load_overlay_with_callback(const char *src, char *dest);

#if GT2_EXTENDED_EVENT_SET
#define ARCADE_TEXT_RECORD_SIZE 788
#define ARCADE_TEXT_SRC g_arcadeExtendedPackedTextRecords
#define ARCADE_TEXT_DST g_arcade_text_record_buffer
#define ARCADE_TEXT_INDEX g_race_block_base
#elif GT2_US_ARCADE
extern unsigned char g_arcade_text_record_index;
extern unsigned char g_arcade_us_text_record_buffer[];
#define ARCADE_TEXT_RECORD_SIZE 816
#define ARCADE_TEXT_SRC g_arcadeUsPackedTextRecords
#define ARCADE_TEXT_DST g_arcade_us_text_record_buffer
#define ARCADE_TEXT_INDEX g_arcade_text_record_index
#else
extern unsigned char g_title_confirmed_list_selection;
extern unsigned char g_arcade_early_jp_text_record_buffer[];
#define ARCADE_TEXT_RECORD_SIZE 641
#define ARCADE_TEXT_SRC g_arcadeEarlyJpPackedTextRecords
#define ARCADE_TEXT_DST g_arcade_early_jp_text_record_buffer
#define ARCADE_TEXT_INDEX g_title_confirmed_list_selection
#endif

static void arcade_load_selected_race_block_record(void)
{
    struct ArcadeTextRecord { char data[ARCADE_TEXT_RECORD_SIZE]; } records[8];

    load_overlay_with_callback(ARCADE_TEXT_SRC, (char *)records);
    *(struct ArcadeTextRecord *)ARCADE_TEXT_DST = records[ARCADE_TEXT_INDEX];
}

extern unsigned long *allocGradientQuad(unsigned long *ot);
void arcade_draw_band(void *orderingTable, void *bandRect)
{
    struct GradientRect {
        short x, y, w, h;
        unsigned long left, right;
    };
    struct GradientQuad {
        unsigned long color0;
        short x0, y0;
        unsigned long color1;
        short x1, y1;
        unsigned long color2;
        short x2, y2;
        unsigned long color3;
        short x3, y3;
    };
    struct GradientRect *rect = bandRect;
    unsigned long left = rect->left, right = rect->right;
    struct GradientQuad *quad = (struct GradientQuad *)allocGradientQuad((unsigned long *)orderingTable);
    quad->color0 = quad->color2 = left | (left << 8) | (left << 16) | 0x3a000000;
    quad->color1 = quad->color3 = right | (right << 8) | (right << 16);
    quad->x0 = quad->x2 = rect->x;
    quad->x1 = quad->x3 = rect->x + rect->w;
    quad->y0 = quad->y1 = rect->y;
    quad->y2 = quad->y3 = rect->y + rect->h;
}

extern unsigned long *allocGradientQuad(unsigned long *ot);
void arcade_draw_gradient(unsigned long *orderingTable, void *gradientRect)
{
    struct GradientRect {
        short x, y, w, h;
        unsigned long left, right;
    };
    struct GradientQuad {
        unsigned long color0;
        short x0, y0;
        unsigned long color1;
        short x1, y1;
        unsigned long color2;
        short x2, y2;
        unsigned long color3;
        short x3, y3;
    };
    struct GradientRect *rect = gradientRect;
    struct GradientQuad *quad = (struct GradientQuad *)allocGradientQuad((unsigned long *)orderingTable);
    quad->color0 = quad->color2 = rect->left | 0x3a000000;
    quad->color1 = quad->color3 = rect->right;
    quad->x0 = quad->x2 = rect->x;
    quad->x1 = quad->x3 = rect->x + rect->w;
    quad->y0 = quad->y1 = rect->y;
    quad->y2 = quad->y3 = rect->y + rect->h;
}

void arcade_format_power_text(char *dst, int remainingValue)
{
    static int divisors[8] = {
        1, 10, 100, 1000, 10000, 100000, 1000000, 10000000
    };
    int highestPlace;

    for (highestPlace = 7; highestPlace > 0; highestPlace--) {
        if (remainingValue >= divisors[highestPlace])
            break;
    }
    if (highestPlace > 0) {
        int place;
        for (place = highestPlace; place > 0; place--) {
            int digit = remainingValue / divisors[place];
            remainingValue -= digit * divisors[place];
            *dst++ = digit + '0';
        }
    }
    dst[0] = remainingValue + '0';
    dst[1] = '\0';
}

extern struct PairQuad { unsigned color; short x0,y0; unsigned char u0,v0; unsigned short clut; short x1,y1; unsigned char u1,v1; unsigned short tpage; short x2,y2; unsigned char u2,v2; unsigned short pad1; short x3,y3; unsigned char u3,v3; unsigned short pad2; } *allocSpritePrim(void *, unsigned);

void arcade_draw_scaled_image(void *draw, void *image, int x, int y, int shade, int scale)
{
    struct {
        unsigned char u, v;
        unsigned short clut;
        short width, height;
        unsigned short page;
    } *src = image;
    int scaledWidth = src->width * scale;
    int scaledHeight = src->height * scale;
    struct PairQuad *quad = allocSpritePrim(draw, shade | (shade << 8) | (shade << 16));

    quad->x0 = quad->x2 = x - (scaledWidth >> 8);
    quad->x1 = quad->x3 = x + (scaledWidth >> 8);
    quad->y0 = quad->y1 = y - (scaledHeight >> 8);
    quad->y2 = quad->y3 = y + (scaledHeight >> 8);
    quad->u0 = quad->u2 = src->u;
    quad->u1 = quad->u3 = src->u + src->width - 1;
    quad->v0 = quad->v1 = src->v;
    quad->v2 = quad->v3 = src->v + src->height - 1;
    quad->clut = src->clut;
    quad->tpage = src->page;
}

void arcade_draw_image_xy_scaled(void *draw, void *image, int x, int y, int shade, int scale, int blend)
{
    struct {
        unsigned char u, v;
        unsigned short clut;
        short width, height;
        unsigned short page;
    } *src = image;
    int scaledWidth = src->width * scale;
    int scaledHeight = src->height * scale;
    struct PairQuad *quad = allocSpritePrim(draw, shade | (shade << 8) | (shade << 16) | 0x02000000);

    quad->x0 = quad->x2 = x - (scaledWidth >> 8);
    quad->x1 = quad->x3 = x + (scaledWidth >> 8);
    quad->y0 = quad->y1 = y - (scaledHeight >> 8);
    quad->y2 = quad->y3 = y + (scaledHeight >> 8);
    quad->u0 = quad->u2 = src->u;
    quad->u1 = quad->u3 = src->u + src->width - 1;
    quad->v0 = quad->v1 = src->v;
    quad->v2 = quad->v3 = src->v + src->height - 1;
    quad->clut = src->clut;
    quad->tpage = src->page | blend;
}

typedef struct {
    unsigned short frame;
    unsigned char pad_0x2[4];
    unsigned short field_0x6;
    unsigned short field_0x8;
    unsigned short duration;
    unsigned short field_0xc;
    unsigned char pad_0xe[2];
    unsigned int field_0x10;
    unsigned int field_0x14;
    unsigned int field_0x18;
} ArcadeLayerElement;
typedef struct {
    unsigned short field_0x0;
    unsigned short field_0x2;
    unsigned int field_0x4;
    unsigned int field_0x8;
    unsigned int field_0xc;
    unsigned short duration;
    unsigned short field_0x12;
} ArcadeLayerElementConfig;

void arcade_init_layer_element(ArcadeLayerElement *dst, ArcadeLayerElementConfig *src)
{
    dst->field_0x6 = src->field_0x0;
    dst->field_0x8 = src->field_0x2;
    dst->field_0x10 = src->field_0x4;
    dst->field_0x14 = src->field_0x8;
    dst->field_0x18 = src->field_0xc;
    dst->field_0xc = src->field_0x12;
    dst->duration = src->duration;
    *(short *)&dst->frame = -1;
}

void arcade_start_layer_element(unsigned int element)
{
    *(unsigned short *)(void *)element = 0;
}

typedef struct {
    unsigned short frame;
    unsigned char pad_0x2[8];
    unsigned short duration;
} ArcadeLayerAnimationState;

void arcade_begin_layer_element_exit(ArcadeLayerAnimationState *element)
{
    unsigned short exitStartFrame;

    exitStartFrame = ~element->duration;
    element->frame = exitStartFrame;
}

void arcade_update_layer_element(unsigned int element)
{
    int frame;
    unsigned short frameBits;
    short nextFrame;
    unsigned int durationAddress;
    unsigned char beforeEnd;
    unsigned short duration;

    frame = *(short *)(void *)element;
    frameBits = *(unsigned short *)(void *)element;
    if (frame < 0) {
        if (frame > -2) {
        return;
    }
    *(unsigned short *)(void *)element = (unsigned int)frameBits + 1;
    } else {
        nextFrame = frameBits + 1;
        *(short *)(void *)element = nextFrame;
        durationAddress = element + 10;
        beforeEnd = nextFrame < *(short *)(void *)durationAddress;
        duration = *(unsigned short *)(void *)durationAddress;
        if (!beforeEnd) {
            *(unsigned short *)(void *)element = duration;
        }
        return;
    }
}

void arcade_draw_layer_element(fade, arg2, x, y)
    struct GradientFade {
        short step, pad2, pad4, w, h, count;
        unsigned short flags, pad_e;
        unsigned char from0[4], from1[4], to[4];
    } *fade;
    void *arg2;
    int x, y;
{
    struct GradientQuad {
        unsigned long color0;
        short x0, y0;
        unsigned long color1;
        short x1, y1;
        unsigned long color2;
        short x2, y2;
        unsigned long color3;
        short x3, y3;
    };
    struct GradientQuad *v;
    int w = fade->w, h = fade->h, count = fade->count;
    int step = fade->step;
    int left, right, dw, k;
    int r0, g0, b0, r1, g1, b1, code;

    if (step == -1)
        return;
    if (step < 0)
        k = count + (step + 1);
    else
        k = count - step;
    if (fade->flags & 1) {
        left = x - w;
        right = x;
    } else {
        left = x;
        right = x + w;
    }
    dw = w * k / count;
    r0 = fade->from0[0] + (fade->to[0] - fade->from0[0]) * k / count;
    g0 = fade->from0[1] + (fade->to[1] - fade->from0[1]) * k / count;
    b0 = fade->from0[2] + (fade->to[2] - fade->from0[2]) * k / count;
    r1 = fade->from1[0] + (fade->to[0] - fade->from1[0]) * k / count;
    g1 = fade->from1[1] + (fade->to[1] - fade->from1[1]) * k / count;
    b1 = fade->from1[2] + (fade->to[2] - fade->from1[2]) * k / count;
    left -= dw;
    right += dw;
    code = fade->from0[3];
    v = (struct GradientQuad *)allocGradientQuad((unsigned long *)arg2);
    v->color0 = v->color2 = ((code | 0x38) << 24) | (r0 | (g0 << 8) | (b0 << 16));
    v->color1 = v->color3 = r1 | (g1 << 8) | (b1 << 16);
    v->x0 = v->x2 = left;
    v->x1 = v->x3 = right;
    v->y0 = v->y1 = y;
    v->y2 = v->y3 = y + h;
}

typedef struct {
    unsigned char field_0x0;
    unsigned char field_0x1;
    unsigned char pad_0x2[4];
    unsigned short field_0x6;
    unsigned short field_0x8;
    unsigned char field_0xa;
    unsigned char field_0xb;
    unsigned char field_0xc;
    unsigned char pad_0xd[3];
    unsigned int field_0x10;
    unsigned int field_0x14;
    unsigned int field_0x18;
    unsigned int field_0x1c;
    unsigned short field_0x20;
    unsigned short field_0x22;
    unsigned short field_0x24;
    unsigned char pad_0x26[10];
    unsigned short field_0x30;
    unsigned char pad_0x32[16];
    unsigned short field_0x42;
} ArcadeGraphPanelItem;
typedef struct {
    unsigned short field_0x0;
    unsigned short field_0x2;
    unsigned char field_0x4;
    unsigned char field_0x5;
    unsigned char field_0x6;
    unsigned char pad_0x7;
    unsigned short field_0x8;
    unsigned short field_0xa;
    unsigned short field_0xc;
    unsigned char pad_0xe[2];
    unsigned int field_0x10;
    unsigned int field_0x14;
    unsigned int field_0x18;
    unsigned int field_0x1c;
} ArcadeGraphPanelItemConfig;

void arcade_init_graph_panel_item(void *item, const void *params)
{
    struct ArcadeParams {
        short x, y;
        signed char bytes[3];
        short shorts[3];
        int values[3];
        int font;
    };
    struct ArcadeEntry {
        signed char state, delay;
        char pad[4];
        short x, y;
        signed char bytes[3];
        char pad_d[3];
        int font;
        int values[3];
        short shorts[3];
        char pad_26[10];
        short frame;
        char pad_32[16];
        short loopEndFrame;
    } *dst = item;
    const struct ArcadeParams *src = params;
    int value;

    if (src) {
        value = src->x;
        dst->x = value;
        value = src->y;
        dst->y = value;
        dst->font = src->font;
        value = src->bytes[0];
        dst->bytes[0] = value;
        value = src->bytes[1];
        dst->bytes[1] = value;
        value = src->bytes[2];
        dst->bytes[2] = value;
        value = src->shorts[0];
        dst->shorts[0] = value;
        value = src->shorts[1];
        dst->shorts[1] = value;
        value = src->shorts[2];
        dst->shorts[2] = value;
        dst->values[0] = src->values[0];
        dst->values[1] = src->values[1];
        dst->values[2] = src->values[2];
    }
    dst->state = 1;
    dst->delay = 20;
    dst->frame = -1;
    dst->loopEndFrame = dst->delay + GT2_GRAPH_PANEL_HOLD_FRAMES;
}

typedef struct {
    unsigned char pad_0x0;
    signed char revealDuration;
    unsigned char pad_0x2[46];
    unsigned short frame;
    unsigned char pad_0x32[16];
    unsigned short loopEndFrame;
} ArcadeGraphPanelItemState;
static void arcade_compute_graph_axis_scales(short *graph);

typedef struct {
    unsigned char field_0x0;
    unsigned char field_0x1;
    unsigned char pad_0x2[4];
    unsigned short field_0x6;
    unsigned short field_0x8;
    unsigned char field_0xa;
    unsigned char field_0xb;
    unsigned char field_0xc;
    unsigned char pad_0xd[3];
    unsigned int field_0x10;
    unsigned int field_0x14;
    unsigned int field_0x18;
    unsigned int field_0x1c;
    unsigned short field_0x20;
    unsigned short field_0x22;
    unsigned short field_0x24;
    unsigned char pad_0x26[10];
    unsigned short field_0x30;
    unsigned char pad_0x32[16];
    unsigned short field_0x42;
} ArcadeGraphPanelItemLayout;
typedef struct {
    unsigned short field_0x0;
    unsigned short field_0x2;
    unsigned char field_0x4;
    unsigned char field_0x5;
    unsigned char field_0x6;
    unsigned char pad_0x7;
    unsigned short field_0x8;
    unsigned short field_0xa;
    unsigned short field_0xc;
    unsigned char pad_0xe[2];
    unsigned int field_0x10;
    unsigned int field_0x14;
    unsigned int field_0x18;
    unsigned int field_0x1c;
} ArcadeGraphPanelItemParams;

void arcade_start_graph_panel_item(ArcadeGraphPanelItemState *item)
{
    char revealDuration;

    arcade_compute_graph_axis_scales((short *)item);
    revealDuration = item->revealDuration;
    item->frame = 0;
    item->loopEndFrame = (int)revealDuration + GT2_GRAPH_PANEL_HOLD_FRAMES;
}

void arcade_hide_graph_panel_item(unsigned int item)
{
    *(short *)(void *)(48 + item) = 0xffff;
}

void arcade_begin_graph_panel_item_exit(unsigned int item)
{
    short *state = (short *)item;

    if (state[24] > 0) {
        state[24] = -GT2_FADE_OUT_FRAMES;
    }
}

void arcade_update_graph_panel_item(void *item)
{
    enum { delay = GT2_QUARTER_SECOND_FRAMES };

    if (((short *)item)[24] < 0) {
        if (((short *)item)[24] < -1)
            ((short *)item)[24]++;
    } else if (++((short *)item)[24] > ((short *)item)[33]) {
        ((short *)item)[24] = ((signed char *)item)[1] + delay;
    }
}

static void arcade_compute_graph_axis_scales(short *graph)
{
    int tickStep, divisionCount, value;

    tickStep = graph[17] > 300 ? 50 : 20;
    divisionCount = graph[17] * 11 / 10 / tickStep + 1;
    graph[27] = tickStep;
    graph[26] = divisionCount;
    graph[25] = divisionCount * tickStep;

    tickStep = graph[18] > 400 ? 5 : 2;
    value = graph[18] * 12 / 10;
    divisionCount = value * 11 / 10 / (tickStep * 10) + 1;
    graph[30] = tickStep;
    graph[29] = divisionCount;
    graph[28] = divisionCount * tickStep;

    divisionCount = graph[16] * 11 / 10000 + 1;
    graph[31] = divisionCount;
    graph[32] = divisionCount * 4;
}

static void arcade_draw_graph_vertical_axis(unsigned int graph, unsigned int ot, unsigned int text, unsigned int rightSide)
{
    extern char g_arcade_power_unit_text[], g_arcade_torque_unit_text[];
    extern void applyFontStyle(void *, void *);
    extern int measureSpacedText(void *, char *, int);
    extern void *menu_alloc_clip(void *, unsigned int);
    extern int drawSpacedText(void *, char *, int, int, int);
    extern int measureTextWithFixedWidthDigits(void *, char *, int, int);
    extern void drawTextWithFixedWidthDigits(void *, char *, int, int, int, int, int);
    struct Graph {
        char mode, duration;
        short x, y, w, h;
        char gap, spacing, size, pad[3];
        void *font;
        unsigned char left[4], right[4], unused[20];
        short frame, maxLeft, countLeft, stepLeft, maxRight, countRight, stepRight;
    };
    struct MenuSliderTextContext { int pad[3]; unsigned int unused:21, mode:2, rest:9; void *ot; int color; };
    struct Rect { short x,y,w,h; } *rect;
    char buf[256];
    int tickStep, tickCount, axisMaximum, graphHeight, r, g, b, x, color, dimColor, tickHeight, bottom, top, i;
    char *unit;
    enum { delay = GT2_QUARTER_SECOND_FRAMES };
    graphHeight = ((struct Graph *)graph)->h;
    if (rightSide) {
        unit = g_arcade_torque_unit_text;
        r = ((struct Graph *)graph)->right[0];
        g = ((struct Graph *)graph)->right[1];
        b = ((struct Graph *)graph)->right[2];
        tickCount = ((struct Graph *)graph)->countRight;
        tickStep = ((struct Graph *)graph)->stepRight;
        axisMaximum = ((struct Graph *)graph)->maxRight;
        x = ((struct Graph *)graph)->x + ((struct Graph *)graph)->w - 2;
    } else {
        unit = g_arcade_power_unit_text;
        r = ((struct Graph *)graph)->left[0];
        g = ((struct Graph *)graph)->left[1];
        b = ((struct Graph *)graph)->left[2];
        tickCount = ((struct Graph *)graph)->countLeft;
        tickStep = ((struct Graph *)graph)->stepLeft;
        axisMaximum = ((struct Graph *)graph)->maxLeft;
        x = ((struct Graph *)graph)->x;
    }
    top = ((struct Graph *)graph)->y + (((struct Graph *)graph)->size >> 1);
    ((struct MenuSliderTextContext *)text)->ot = (void *)ot;
    applyFontStyle((void *)text, ((struct Graph *)graph)->font);
    ((struct MenuSliderTextContext *)text)->mode = ((struct Graph *)graph)->mode;
    tickHeight = graphHeight / tickCount - 2;
    if (tickHeight < 1) tickHeight = 1;
    bottom = ((struct Graph *)graph)->y + graphHeight;
    for (i = 1; ; i++) {
        int startOrY, ageOrX, scale, redOrTickX, green, blue, y, offset, value;
        if (i > tickCount) break;
        startOrY = ((struct Graph *)graph)->duration * i / tickCount;
        ageOrX = ((struct Graph *)graph)->frame - startOrY;
        if (ageOrX < 0) break;
        scale = delay - ageOrX;
        if (scale < 0) scale = 0;
        value = tickStep * i;
        offset = graphHeight * value / axisMaximum;
        redOrTickX = r + (255 - r) * scale / delay;
        green = g + (255 - g) * scale / delay;
        blue = b + (255 - b) * scale / delay;
        color = redOrTickX | (green << 8) | (blue << 16) | 0x2000000;
        dimColor = (redOrTickX >> 1) | ((green >> 1) << 8) | ((blue >> 1) << 16) | 0x2000000;
        y = ((struct Graph *)graph)->y + graphHeight - offset;
        rect = menu_alloc_clip((void *)ot, color);
        rect->x = x;
        rect->y = y;
        rect->w = 2;
        rect->h = tickHeight;
        scale = ((struct Graph *)graph)->size;
        startOrY = y + (scale >> 1);
        if ((startOrY < bottom) & (startOrY > top + scale + (scale >> 2))) {
            arcade_format_power_text(buf, value);
            if (rightSide) {
                ageOrX = x + 4;
                redOrTickX = x + 2;
            } else {
                int width = measureTextWithFixedWidthDigits((void *)text, buf, 1, 0) + 4;
                ageOrX = x - width;
                redOrTickX = x - 2;
            }
            ((struct MenuSliderTextContext *)text)->color = dimColor;
            drawTextWithFixedWidthDigits((void *)text, buf, ageOrX, startOrY, 1, ((struct Graph *)graph)->spacing, 0);
            rect = menu_alloc_clip((void *)ot, color);
            rect->x = redOrTickX;
            rect->y = y;
            rect->w = 2;
            rect->h = 1;
            bottom = startOrY - scale - ((struct Graph *)graph)->gap;
        }
        if (i == tickCount) {
            if (rightSide) ageOrX = x + 3;
            else {
                int width = measureSpacedText((void *)text, unit, 1) + 2;
                ageOrX = x - width;
            }
            ((struct MenuSliderTextContext *)text)->color = dimColor;
            drawSpacedText((void *)text, unit, ageOrX, top, 1);
        }
    }
}

static void arcade_draw_graph_rpm_axis(void *graph, void *ot, void *text)
{
    extern char g_arcadeRpmAxisUnitText[];
    extern void applyFontStyle(void *, void *);
    extern int measureSpacedText(void *, char *, int);
    extern void *menu_alloc_clip(void *, unsigned int);
    extern void *gpu_alloc_flat_line_vertices(void *, unsigned int);
    extern int drawSpacedText(void *, char *, int, int, int);
    struct Graph {
        char mode, duration;
        short x, y, w, h;
        char gap, spacing, size, pad[3];
        void *font;
        unsigned char left[4], right[4], bottom[4], unused[16];
        short frame, maxLeft, countLeft, stepLeft, maxRight, countRight, stepRight, count;
    } *g = graph;
    struct MenuSliderTextContext { int pad[3]; unsigned int unused:21, mode:2, rest:9; void *ot; int color; };
    struct Rect { short x,y,w,h; } *rect;
    struct Line { short x0,y0,x1,y1; } *line;
    char buf[256];
    int divisionCount, r, green, b, labelColor, gridColor, tickWidth, y, lastLabelRight, i, offset, age, scaledStartFrame, axisY;
    enum { delay = GT2_QUARTER_SECOND_FRAMES };
    divisionCount = g->count;
    ((struct MenuSliderTextContext *)text)->ot = ot;
    applyFontStyle(text, g->font);
    ((struct MenuSliderTextContext *)text)->mode = g->mode;
    tickWidth = g->w / divisionCount - 1;
    r = g->bottom[0];
    green = g->bottom[1];
    b = g->bottom[2];
    lastLabelRight = g->x;
    axisY = g->y;
    axisY += g->h;
    offset = g->size + 3;
    y = axisY + offset;
    for (i = 0; ; i++) {
        int start, red, tickGreen, blue, color, x, labelWidth;
        if (i >= divisionCount) break;
        scaledStartFrame = g->duration * i;
        start = scaledStartFrame / divisionCount;
        age = g->frame - start;
        if (age < 0) break;
        if (age > delay) age = delay;
        red = r * age / delay;
        tickGreen = green * age / delay;
        blue = b * age / delay;
        color = red | (tickGreen << 8) | (blue << 16);
        labelColor = (red >> 1) | ((tickGreen >> 1) << 8) | ((blue >> 1) << 16) | 0x2000000;
        gridColor = (red >> 2) | ((tickGreen >> 2) << 8) | ((blue >> 2) << 16) | 0x2000000;
        x = g->x + g->w * i / divisionCount;
        rect = menu_alloc_clip(ot, color);
        rect->x = x;
        rect->y = g->y + g->h;
        rect->w = tickWidth;
        rect->h = 2;
        arcade_format_power_text(buf, i);
        labelWidth = measureSpacedText(text, buf, g->spacing);
        start = x - (labelWidth >> 1) - 1;
        if (lastLabelRight < start) {
            ((struct MenuSliderTextContext *)text)->color = labelColor;
            drawSpacedText(text, buf, start, y, g->spacing);
            lastLabelRight = start + labelWidth + 1;
            age = delay - age;
            age = age * age / delay;
            line = gpu_alloc_flat_line_vertices(ot, gridColor);
            line->x0 = line->x1 = x;
            line->y0 = g->y + g->h * age / delay;
            line->y1 = g->y + g->h;
        }
        if (i == divisionCount - 1) {
            int label_x;
            ((struct MenuSliderTextContext *)text)->color = labelColor;
            age = measureSpacedText(text, g_arcadeRpmAxisUnitText, 1);
            age = g->x + g->w - age - 5;
            label_x = age;
            age = g->y + g->h - 2;
            drawSpacedText(text, g_arcadeRpmAxisUnitText, label_x, age, 1);
        }
    }
}

struct ArcadeGraph {
    char mode, duration;
    short x, y, w, h;
    char pad[10];
    unsigned char left[4], right[4], bottom[4];
    short limit, unused[3];
    short *leftData, *rightData;
    short frame, maxLeft, countLeft, stepLeft, maxRight, countRight, stepRight, count, samples;
};

static void arcade_draw_graph_curve(struct ArcadeGraph *g, void *ot, void *text, int useRightAxis)
{
    extern void *gpu_alloc_flat_line_vertices(void *, unsigned int);

    struct Line { short x0, y0, x1, y1; } *line;
    int x, y, sampleValid, i, r, green, b, axisMaximum, height;
    short *curveSamples;
    enum { delay = GT2_QUARTER_SECOND_FRAMES };
    sampleValid = x = y = 0;
    height = g->h;
    if (useRightAxis) {
        r = g->right[0];
        green = g->right[1];
        b = g->right[2];
        axisMaximum = g->maxRight * 10;
        curveSamples = g->rightData;
    } else {
        r = g->left[0];
        green = g->left[1];
        b = g->left[2];
        axisMaximum = g->maxLeft;
        curveSamples = g->leftData;
    }
    for (i = 0; i < g->samples; i++) {
        int red, curveGreen, blue, age, fade, color, oldX, oldY, previousSampleValid, riseFactor, dx, dy;
        age = g->frame - g->duration * i / g->samples;
        if (age < 0) break;
        fade = delay - age;
        if (fade < 0) fade = 0;
        red = r + (255 - r) * fade / delay;
        curveGreen = green + (255 - green) * fade / delay;
        blue = b + (255 - b) * fade / delay;
        color = red | (curveGreen << 8) | (blue << 16);
        if (i * 250 <= g->limit) {
            dx = g->w * i / g->samples;
            dy = height * curveSamples[i] / axisMaximum;
            riseFactor = delay - fade;
            riseFactor = riseFactor * riseFactor / delay;
            dy *= riseFactor;
            previousSampleValid = sampleValid;
            oldX = x;
            oldY = y;
            sampleValid = curveSamples[i] >= 0;
            x = g->x + dx;
            y = g->y + height - dy / delay;
            if (i > 0 && (sampleValid & previousSampleValid)) {
                line = gpu_alloc_flat_line_vertices(ot, color);
                line->x0 = oldX;
                line->x1 = x;
                line->y0 = oldY;
                line->y1 = y;
            }
        }
    }
}

void arcade_draw_graph_panel_item(void *item, void *orderingTable, void *textContext)
{
    extern unsigned long *gpu_alloc_draw_mode(unsigned long *, int);
    struct ArcadeBox {
        signed char drawMode;
        signed char revealDuration;
        short x;
        short y;
        short w;
        short h;
        signed char gap;
        signed char textSpacing;
        signed char textSize;
        signed char pad0d[35];
        short frame;
    };
    struct FadeRect {
        short x;
        short y;
        short w;
        short h;
        int leftIntensity;
        int rightIntensity;
    };
    struct ArcadeBox *box = (struct ArcadeBox *)item;
    int t = box->frame;
    enum { delay = GT2_QUARTER_SECOND_FRAMES };

    if (t == -1) {
        return;
    }
    if (t < -1) {
        struct FadeRect rect;
        int exitFramesRemaining = -1 - t;
        int dx, half_h, dy, bandIntensity;

        dx = box->w * (delay - exitFramesRemaining) / delay;
        half_h = (box->h + box->textSize) >> 1;
        dy = half_h * exitFramesRemaining / delay;
        bandIntensity = exitFramesRemaining * 192 / delay;

        rect.x = box->x + (dx >> 1);
        rect.w = box->w + dx - (dx >> 1);
        rect.y = box->y + half_h - dy;
        rect.h = dy * 2;
        rect.leftIntensity = 0;
        rect.rightIntensity = bandIntensity;
        arcade_draw_band(orderingTable, &rect);

        rect.x = box->x - dx;
        rect.leftIntensity = bandIntensity;
        rect.rightIntensity = 0;
        arcade_draw_band(orderingTable, &rect);

        gpu_alloc_draw_mode((unsigned long *)orderingTable, 32);
    } else {
        arcade_draw_graph_vertical_axis((unsigned int)box, (unsigned int)orderingTable, (unsigned int)textContext, 0);
        arcade_draw_graph_vertical_axis((unsigned int)box, (unsigned int)orderingTable, (unsigned int)textContext, 1);
        arcade_draw_graph_rpm_axis(box, orderingTable, textContext);
        ((void (*)(void *, void *, void *, int))arcade_draw_graph_curve)(box, orderingTable, textContext, 0);
        ((void (*)(void *, void *, void *, int))arcade_draw_graph_curve)(box, orderingTable, textContext, 1);
        gpu_alloc_draw_mode((unsigned long *)orderingTable, box->drawMode);
    }
}

extern int crt_strcmp(const char *, const char *);

void arcade_build_garage_name_order(void *garagePage, short *order)
{
    struct List {
        short count;
        char pad[2];
        unsigned char cars[100][164];
    };
    int sortedCount = 0, carIndex, offset, lo, hi, insertionIndex, j;

    for (offset = carIndex = 0; ; offset += 164, carIndex++) {
        char *name;

        if (carIndex >= ((struct List *)garagePage)->count)
            break;
        name = get_car_variant_trailing_data(*(int *)(144 + (char *)(offset + (unsigned)garagePage)));
        lo = 0;
        insertionIndex = hi = sortedCount;
        if (sortedCount > 0) {
            for (;;) {
                insertionIndex = (hi + lo) >> 1;
                if (crt_strcmp(name, get_car_variant_trailing_data(*(int *)(((struct List *)garagePage)->cars[order[insertionIndex]] + 140))) < 0) {
                    hi = insertionIndex;
                    if (lo == insertionIndex)
                        break;
                } else {
                    if (lo == insertionIndex) {
                        insertionIndex = hi;
                        break;
                    }
                    lo = insertionIndex;
                }
            }
        }
        for (j = sortedCount; j > insertionIndex; j--)
            order[j] = order[j - 1];
        order[insertionIndex] = carIndex;
        sortedCount++;
    }
}

unsigned int arcade_get_work_buffer(void)
{
    return (unsigned int)&g_arcade_car_load_buffer_2_p1;
}

static void arcade_init_garage_car_record(unsigned int dst, unsigned int carId, unsigned int variantCode, unsigned int src)
{
    struct Data { unsigned int words[33]; };
    struct Record { unsigned int first, second; struct Data data; };
    struct Record *record = (struct Record *)dst;

    record->first = carId;
    record->second = variantCode;
    record->data = *(struct Data *)src;
}

static int arcade_append_garage_car(void *garagePage, unsigned int carId, unsigned int variantCode, unsigned int src)
{
    struct RecordList {
        short count;
        short pad;
        unsigned char entries[100][164];
    };
    struct RecordList *list = garagePage;

    if (list->count >= 100)
        return 0;

    arcade_init_garage_car_record((unsigned int)list->entries[list->count], carId, variantCode, src);
    list->count++;
    return 1;
}

extern int table_directory_mode;
extern char *override_table_directory;
extern char *g_license_test_table_directory;
extern char *stride_table_get_row(void *, int);
extern void *resolve_packed_event_row(int);

void arcade_populate_empty_garage(void)
{
    unsigned int buf[34];
    unsigned short *variantValues;
    unsigned char *variantCodes;
    struct RaceGameState *gs = &g_game_state;
    void *page0 = &gs->pages[0];
    void *page1 = &gs->pages[1];
    void *table;
    int carTableCount;
    int i, car_id, variantCount, invalidCar;
    unsigned char variantCode;
    unsigned short **variantValuesOut;
    unsigned char **variantCodesOut;

    if (*(short *)page0 != 0)
        return;

    {
        char *base = g_license_test_table_directory;
        void *selected;
        if (table_directory_mode == 2)
            selected = override_table_directory + 16;
        else
            selected = base + 256;
        table = selected;
    }

    carTableCount = ((unsigned short *)table)[3];
    i = 1;
    variantValuesOut = &variantValues;
    variantCodesOut = &variantCodes;
    for (; ; i++) {
        int primaryCarSlot;
        if (i >= 102)
            break;
        primaryCarSlot = (i % carTableCount) + 1;
        car_id = *(int *)stride_table_get_row(table, primaryCarSlot - 1);
        variantCount = get_car_variant_values_and_codes(car_id, variantValuesOut, variantCodesOut);
        invalidCar = (get_car_variant_trailing_data(car_id) == 0) | (variantCount <= 0);
        if (!invalidCar) {
            variantCode = variantCodes[i % variantCount];
            build_packed_car_record(resolve_packed_event_row(primaryCarSlot), (CarRecord *)buf);
            arcade_append_garage_car(&g_game_state.pages[0], car_id, (signed char)variantCode, (unsigned int)buf);
        }
        if (i < 4) {
            int secondaryCarSlot = 18 - (i % 18);
            car_id = *(int *)stride_table_get_row(table, secondaryCarSlot - 1);
            variantCount = get_car_variant_values_and_codes(car_id, variantValuesOut, variantCodesOut);
            invalidCar = (get_car_variant_trailing_data(car_id) == 0) | (variantCount <= 0);
            if (!invalidCar) {
                variantCode = variantCodes[i % variantCount];
                build_packed_car_record(resolve_packed_event_row(secondaryCarSlot), (CarRecord *)buf);
                arcade_append_garage_car(page1, car_id, (signed char)variantCode, (unsigned int)buf);
            }
        }
    }
}
