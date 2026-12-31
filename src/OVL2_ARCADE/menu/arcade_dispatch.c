#include "menu/menu_draw.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gt2_timing.h"
#include <string.h>
#include "arcade/arcade_dispatch.h"
#include "arcade/arcade_race_menu.h"
#include "race/race_game_state.h"
#include "car/car_prep_entry.h"
#include "arcade/arcade_slot_data.h"
#include "arcade/arcade_record_flags.h"
#include "arcade/arcade_entry.h"
#include "arcade/arcade_sequence.h"
#include "race/race.h"
#include "race/race_block_base.h"
#include "car/carprep_setup.h"
#include "arcade/arcade_channels.h"
#include "arcade/arcade_menu_support.h"
#include "render/gradient_quad.h"
#include "render/gradient_rect.h"
#include "rect.h"
#include "game_state.h"
#include "../arcade_internal.h"

enum {
    ARCADE_RACE_MODE_TIME_TRIAL = 0,
    ARCADE_RACE_MODE_TWO_PLAYER = 6,
    ARCADE_RACE_MODE_SINGLE_PLAYER = 4,
    ARCADE_ROSTER_SLOT_FIRST = 0,
    ARCADE_ROSTER_SLOT_SECOND = 1,
    ARCADE_EXIT_TO_TITLE = 4,
    ARCADE_EXIT_RETURN = 0,
    ARCADE_EXIT_MOVIE_WITH_AUDIO = 2,
    ARCADE_EXIT_MOVIE_SILENT = 3,
    ARCADE_EXIT_START_RACE = 1
};

static void arcade_load_selected_race_block_record(void);
unsigned char g_arcadeRecordDefaultPromptText[] = "";
static const char arcade_event_ids[][4] = {
    "A0S", "A0A", "A0B", "A0C",
    "A1S", "A1A", "A1B", "A1C",
    "A2S", "A2A", "A2B", "A2C",
    "A3S", "A3A", "A3B", "A3C",
};
static const char *g_arcadeRaceCodeTable[][4] = {
    { arcade_event_ids[0], arcade_event_ids[1], arcade_event_ids[2], arcade_event_ids[3] },
    { arcade_event_ids[4], arcade_event_ids[5], arcade_event_ids[6], arcade_event_ids[7] },
    { arcade_event_ids[8], arcade_event_ids[9], arcade_event_ids[10], arcade_event_ids[11] },
    { arcade_event_ids[12], arcade_event_ids[13], arcade_event_ids[14], arcade_event_ids[15] },
};
static char g_arcadeRaceOptionByRow[] = { 1, 2, 4, 1 };
#if GT2_HAS_COMPACT_MENU_TEXT
unsigned char g_arcadeEmptyGarageMessage[] = "\xa5\xac\xa5\xec\xa1\xbc\xa5\xb8\xa4\xcb\xbc\xd6\xa4\xcf\xa4\xa2\xa4\xea\xa4\xde\xa4\xbb\xa4\xf3\xa1\xa3";
#endif
static const char g_arcadeTimeTrialRaceCode[] = "ATT";
static const char g_arcadeTwoPlayerRaceCode[] = "A2P";
static const char g_arcadeEmptyCarVariantText[8] = "";

/* Assembles the RaceSetup block for arcade single, two-player, or time-trial
 * runs from chosen player cars, course tables, and difficulty-scaled AI fields. */
static void arcade_build_race_setup(int seed1, int seed2, ArcadeRaceMenu *menu)
{
    struct PackedTableDirectory *tables = (struct PackedTableDirectory *)g_license_test_table_directory;
    struct PackedTableDirectory *strings = (struct PackedTableDirectory *)g_license_test_table_directory;
    RaceSetup *setup;
    RaceDef *raceDef;
    CarRecord playerCarRecords[2];
    CarPick pick;
    int usesGarageCar = 0, playerOneUsesGarage = 0, playerTwoUsesGarage = 0;
    ArcadeGarageCar *playerOneGarageCar = 0, *playerTwoGarageCar = 0;
    int i, id, type, pageIndex;
    ArcadeRoster *roster;

    switch (menu->mode) {
    case ARCADE_RACE_MODE_TIME_TRIAL: {
        unsigned char *gs;
        int player;
        raceDef = packed_directory_find_row_by_name(tables, g_arcadeTimeTrialRaceCode);
        gs = (unsigned char *)&g_game_state;
        setup = (RaceSetup *)(gs + 0xbf7c);
        memset(setup, 0, sizeof(*setup));
        setup->tag = ((struct RaceBlockBase *)gs)->tag;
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
        setup->garage_slot_a = -1;
        setup->garage_slot_b = -1;
        setup->power_limit = 0;
        {
            struct ArcadeSetupFlags *flags = (struct ArcadeSetupFlags *)&setup->flags;
            int setting = menu->setting;
            setup->is_gtw_event = 0;
            flags->enabled = setting != 1;
            flags->mode = 0;
        }
        for (player = 0; ; player++) {
            unsigned char *garageBase = (unsigned char *)&g_game_state;
            if (player >= 2) break;
            pageIndex = menu->pages[player];
            if (pageIndex < 0) {
                unsigned char *src = (unsigned char *)arcade_dispatch_channel((unsigned char *)menu->ids[player], menu->channels[player]);
                GTMenuPreparePackedCarEntry((CarPrepList *)setup, player, player, player + 3, menu->carFlags[player], menu->ids[player],
                              arcade_get_table_char(menu->ids[player], menu->colors[player]), src);
                build_packed_car_record(src, &playerCarRecords[player]);
            } else {
                ArcadeGaragePage *page = &((ArcadeGarageSave *)garageBase)->slots[pageIndex];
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
    case ARCADE_RACE_MODE_TWO_PLAYER: {
        unsigned char *gs;
        raceDef = packed_directory_find_row_by_name(tables, g_arcadeTimeTrialRaceCode);
        g_race_options = raceDef->opts;
        gs = (unsigned char *)&g_game_state;
        setup = (RaceSetup *)(gs + 0xbf7c);
        memset(setup, 0, sizeof(*setup));
        setup->tag = ((struct RaceBlockBase *)gs)->tag;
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
        setup->garage_slot_a = -1;
        setup->garage_slot_b = -1;
        setup->power_limit = 0;
        {
            struct ArcadeSetupFlags *flags = (struct ArcadeSetupFlags *)&setup->flags;
            int setting = menu->setting;
            setup->is_gtw_event = 0;
            flags->enabled = setting != 1;
            flags->mode = 0;
        }
        id = ((int *)get_current_course_record())[5];
        strcpy(setup->record_car_name, g_arcadeEmptyCarVariantText);
        if (id)
            strcpy(setup->record_car_name, get_car_variant_trailing_data(id));
        pageIndex = menu->page;
        if (pageIndex < 0) {
            unsigned char *src = (unsigned char *)arcade_dispatch_channel((unsigned char *)menu->id, menu->channel);
            GTMenuPreparePackedCarEntry((CarPrepList *)setup, 0, 0, 3, menu->flags, menu->id,
                          arcade_get_table_char(menu->id, menu->color), src);
            build_packed_car_record(src, &playerCarRecords[0]);
        } else {
            ArcadeGaragePage *page = &((ArcadeGarageSave *)gs)->slots[pageIndex];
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
    case ARCADE_RACE_MODE_SINGLE_PLAYER: {
        raceDef = packed_directory_find_row_by_name(tables, g_arcadeRaceCodeTable[(int)menu->row][(int)menu->column]);
        pageIndex = menu->page;
        if (pageIndex < 0) {
            unsigned char *src;
            pick.car_id = menu->id;
            pick.color_id = arcade_get_table_char(menu->id, menu->color);
            pick.entry_flags = menu->flags;
            src = (unsigned char *)arcade_dispatch_channel((unsigned char *)menu->id, menu->channel);
            setup = GTMenuCreateRaceSetupFromEvent(0, 0, raceDef, src, &pick, 0, 0);
            build_packed_car_record(src, &playerCarRecords[0]);
        } else {
            unsigned char *gs = (unsigned char *)&g_game_state;
            ArcadeGaragePage *page = &((ArcadeGarageSave *)gs)->slots[pageIndex];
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
            setup->arcade_course_options[0] = value;
        }
        {
            int value = g_arcadeRaceOptionByRow[(int)menu->row];
            setup->arcade_course_options[1] = value;
        }
        break;
    }
    }
    g_arcade_race_menu_snapshot.record = playerCarRecords[0];
    g_arcade_race_menu_snapshot.records[0] = playerCarRecords[0];
    g_arcade_race_menu_snapshot.records[1] = playerCarRecords[0];
    g_arcade_race_uses_garage_car = usesGarageCar;
    strcpy(g_arcadeRaceRoster.name, menu->name);
    i = 0;
#if GT2_HAS_ROSTER_VARIANT
    g_arcadeRaceRoster.setting = menu->setting;
#endif
    {
        short mode = menu->mode;
        g_arcadeRaceRoster.primary_seed = seed1;
        g_arcadeRaceRoster.secondary_seed = seed2;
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
        case ARCADE_ROSTER_SLOT_FIRST:
            if (!playerOneUsesGarage)
                goto use_entry;
            g_arcadeRaceRoster.cars[type].id = playerOneGarageCar->car_id;
            carId = playerOneGarageCar->car_id;
            value = playerOneGarageCar->value;
            roster->cars[type].color = get_car_variant_value_by_code(carId, value);
            break;
        case ARCADE_ROSTER_SLOT_SECOND:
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
    g_arcade_race_course_image_ptr = menu->course_image;
}

void arcade_run_menu_and_dispatch(void)
{
    int menu[302];
    int seed;
    int loopStatus;
    unsigned char *raceBlockBase;
    int offset;

    arcade_load_selected_race_block_record();
    arcade_construct_menu(menu);
    arcade_menu_set_root_page(menu, (unsigned int)g_arcade_entry_mode_stack_entry);
    for (;;) {
        loopStatus = exec__14ScreenViewLoop(menu);
        if (loopStatus >= 2)
            continue;
        if (loopStatus >= 0)
            break;
    }
    arcade_delete_menu(menu, 2);
    switch (g_arcade_menu_exit_action) {
    case ARCADE_EXIT_TO_TITLE:
        overlay_switch_to_entry(1, ovl1_title_entry, 0);
        break;
    case ARCADE_EXIT_RETURN:
        g_overlay_transition_state[1] = 0;
        g_overlay_transition_state[2] = 0;
        overlay_return(1);
        break;
    case ARCADE_EXIT_MOVIE_WITH_AUDIO:
        g_overlay_transition_state[1] = 0;
        g_overlay_transition_state[2] = 0;
        overlay_switch_to_entry(5, movie_entry_ending, 1);
        break;
    case ARCADE_EXIT_MOVIE_SILENT:
        g_overlay_transition_state[1] = 0;
        g_overlay_transition_state[2] = 0;
        overlay_switch_to_entry(5, movie_entry_ending, 0);
        break;
    case ARCADE_EXIT_START_RACE:
        seed = disp_wait_vsync(0);
        arcade_build_race_setup(next_seeded_random(&seed), next_seeded_random(&seed), &g_arcade_race_menu_snapshot);
        arcade_construct_racing_menu(menu);
        for (;;) {
            loopStatus = exec__14ScreenViewLoop(menu);
            if (loopStatus >= 2)
                continue;
            if (loopStatus >= 0)
                break;
        }
        arcade_delete_racing_menu(menu, 2);
        g_overlay_transition_state[1] = 1;
        g_overlay_transition_state[2] = 1;
        raceBlockBase = g_race_block_base;
        offset = 0xc6c0;
        {
            ArcadeRaceMenu *slot = (ArcadeRaceMenu *)((unsigned int)(raceBlockBase + offset) & ~3);
            *slot = g_arcade_race_menu_snapshot;
        }
        overlay_return(3);
        overlay_switch_to_entry(0, race_session_overlay_entry, 0);
        break;
    }
}

#if GT2_HAS_COMPACT_MENU_TEXT
#define ARCADE_TEXT_SRC g_arcadeEarlyJpPackedTextRecords
#define ARCADE_TEXT_DST g_arcade_early_jp_text_record_buffer
#define ARCADE_TEXT_INDEX g_title_confirmed_list_selection
#elif GT2_HAS_WIDE_MENU_TEXT
#define ARCADE_TEXT_SRC g_arcadeUsPackedTextRecords
#define ARCADE_TEXT_DST g_arcade_us_text_record_buffer
#define ARCADE_TEXT_INDEX g_arcade_text_record_index
#else
#define ARCADE_TEXT_SRC g_arcadeExtendedPackedTextRecords
#define ARCADE_TEXT_DST g_arcade_text_record_buffer
#define ARCADE_TEXT_INDEX g_race_block_base[0]
#endif

static void arcade_load_selected_race_block_record(void)
{
    struct ArcadeTextRecord { char data[GT2_ARCADE_RECORD_BYTES]; } records[8];

    load_overlay_with_callback(ARCADE_TEXT_SRC, (char *)records);
    *(struct ArcadeTextRecord *)ARCADE_TEXT_DST = records[ARCADE_TEXT_INDEX];
}

void arcade_draw_band(unsigned long *orderingTable, struct GradientRect *rect)
{
    unsigned long left = rect->left, right = rect->right;
    struct GradientQuad *quad = (struct GradientQuad *)allocGradientQuad(orderingTable);
    quad->top_left_color = quad->bottom_left_color = left | (left << 8) | (left << 16) | 0x3a000000;
    quad->top_right_color = quad->bottom_right_color = right | (right << 8) | (right << 16);
    quad->x0 = quad->x2 = rect->x;
    quad->x1 = quad->x3 = rect->x + rect->w;
    quad->y0 = quad->y1 = rect->y;
    quad->y2 = quad->y3 = rect->y + rect->h;
}

void arcade_draw_gradient(unsigned long *orderingTable, struct GradientRect *rect)
{
    struct GradientQuad *quad = (struct GradientQuad *)allocGradientQuad(orderingTable);
    quad->top_left_color = quad->bottom_left_color = rect->left | 0x3a000000;
    quad->top_right_color = quad->bottom_right_color = rect->right;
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

void arcade_draw_scaled_image(unsigned long *draw, struct ArcadeScaledImage *src, int x, int y, int shade, int scale)
{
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

void arcade_draw_image_xy_scaled(unsigned long *draw, struct ArcadeScaledImage *src, int x, int y, int shade, int scale, int blend)
{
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

void arcade_init_layer_element(ArcadeLayerElement *dst, ArcadeLayerElementConfig *src)
{
    dst->w = src->width;
    dst->h = src->height;
    dst->leftColor = src->leftColor;
    dst->rightColor = src->rightColor;
    dst->fadeColor = src->fadeColor;
    dst->flags = src->flags;
    dst->count = src->duration;
    dst->step = -1;
}

void arcade_start_layer_element(unsigned int element)
{
    *(unsigned short *)element = 0;
}

void arcade_begin_layer_element_exit(ArcadeLayerElement *element)
{
    unsigned short exitStartFrame;

    exitStartFrame = ~(unsigned short)element->count;
    element->step = exitStartFrame;
}

void arcade_update_layer_element(unsigned int element)
{
    int frame;
    unsigned short frameBits;
    short nextFrame;
    unsigned int durationAddress;
    unsigned char beforeEnd;
    unsigned short duration;

    frame = *(short *)element;
    frameBits = *(unsigned short *)element;
    if (frame < 0) {
        if (frame > -2) {
        return;
    }
    *(unsigned short *)element = (unsigned int)frameBits + 1;
    } else {
        nextFrame = frameBits + 1;
        *(short *)element = nextFrame;
        durationAddress = element + 10;
        beforeEnd = nextFrame < *(short *)durationAddress;
        duration = *(unsigned short *)durationAddress;
        if (!beforeEnd) {
            *(unsigned short *)element = duration;
        }
        return;
    }
}

void arcade_draw_layer_element(struct ArcadeGradientFade *fade, unsigned long *orderingTable, int x, int y)
{
    struct GradientQuad *v;
    int w = ((struct ArcadeGradientFade *)fade)->w, h = ((struct ArcadeGradientFade *)fade)->h, count = ((struct ArcadeGradientFade *)fade)->count;
    int step = ((struct ArcadeGradientFade *)fade)->step;
    int left, right, dw, k;
    int r0, g0, b0, r1, g1, b1, code;

    if (step == -1)
        return;
    if (step < 0)
        k = count + (step + 1);
    else
        k = count - step;
    if (((struct ArcadeGradientFade *)fade)->flags & 1) {
        left = x - w;
        right = x;
    } else {
        left = x;
        right = x + w;
    }
    dw = w * k / count;
    r0 = ((struct ArcadeGradientFade *)fade)->from0[0] + (((struct ArcadeGradientFade *)fade)->to[0] - ((struct ArcadeGradientFade *)fade)->from0[0]) * k / count;
    g0 = ((struct ArcadeGradientFade *)fade)->from0[1] + (((struct ArcadeGradientFade *)fade)->to[1] - ((struct ArcadeGradientFade *)fade)->from0[1]) * k / count;
    b0 = ((struct ArcadeGradientFade *)fade)->from0[2] + (((struct ArcadeGradientFade *)fade)->to[2] - ((struct ArcadeGradientFade *)fade)->from0[2]) * k / count;
    r1 = ((struct ArcadeGradientFade *)fade)->from1[0] + (((struct ArcadeGradientFade *)fade)->to[0] - ((struct ArcadeGradientFade *)fade)->from1[0]) * k / count;
    g1 = ((struct ArcadeGradientFade *)fade)->from1[1] + (((struct ArcadeGradientFade *)fade)->to[1] - ((struct ArcadeGradientFade *)fade)->from1[1]) * k / count;
    b1 = ((struct ArcadeGradientFade *)fade)->from1[2] + (((struct ArcadeGradientFade *)fade)->to[2] - ((struct ArcadeGradientFade *)fade)->from1[2]) * k / count;
    left -= dw;
    right += dw;
    code = ((struct ArcadeGradientFade *)fade)->from0[3];
    v = (struct GradientQuad *)allocGradientQuad((unsigned long *)orderingTable);
    v->top_left_color = v->bottom_left_color = ((code | 0x38) << 24) | (r0 | (g0 << 8) | (b0 << 16));
    v->top_right_color = v->bottom_right_color = r1 | (g1 << 8) | (b1 << 16);
    v->x0 = v->x2 = left;
    v->x1 = v->x3 = right;
    v->y0 = v->y1 = y;
    v->y2 = v->y3 = y + h;
}

void arcade_init_graph_panel_item(struct ArcadeGraphInitEntry *dst, const struct ArcadeGraphInitParams *src)
{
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

static void arcade_compute_graph_axis_scales(short *graph);

void arcade_start_graph_panel_item(struct ArcadeGraph *item)
{
    char revealDuration;

    arcade_compute_graph_axis_scales((short *)item);
    revealDuration = item->duration;
    item->frame = 0;
    item->loopEndFrame = (int)revealDuration + GT2_GRAPH_PANEL_HOLD_FRAMES;
}

void arcade_hide_graph_panel_item(unsigned int item)
{
    ((struct ArcadeGraph *)item)->frame = -1;
}

void arcade_begin_graph_panel_item_exit(unsigned int item)
{
    short *state = (short *)item;

    if (state[24] > 0) {
        state[24] = -GT2_FADE_OUT_FRAMES;
    }
}

void arcade_update_graph_panel_item(struct ArcadeGraph *item)
{
    enum { delay = GT2_QUARTER_SECOND_FRAMES };

    if (item->frame < 0) {
        if (item->frame < -1)
            item->frame++;
    } else if (++item->frame > item->loopEndFrame) {
        item->frame = item->duration + delay;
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

static void arcade_draw_graph_vertical_axis(struct ArcadeGraph * graph, unsigned int ot, unsigned int text, unsigned int rightSide)
{
    struct Rect *rect;
    char buf[256];
    int tickStep, tickCount, axisMaximum, graphHeight, r, g, b, x, color, dimColor, tickHeight, bottom, top, i;
    char *unit;
    enum { delay = GT2_QUARTER_SECOND_FRAMES };
    graphHeight = ((struct ArcadeGraph *)graph)->h;
    if (rightSide) {
        unit = g_arcade_torque_unit_text;
        r = ((struct ArcadeGraph *)graph)->right[0];
        g = ((struct ArcadeGraph *)graph)->right[1];
        b = ((struct ArcadeGraph *)graph)->right[2];
        tickCount = ((struct ArcadeGraph *)graph)->countRight;
        tickStep = ((struct ArcadeGraph *)graph)->stepRight;
        axisMaximum = ((struct ArcadeGraph *)graph)->maxRight;
        x = ((struct ArcadeGraph *)graph)->x + ((struct ArcadeGraph *)graph)->w - 2;
    } else {
        unit = g_arcade_power_unit_text;
        r = ((struct ArcadeGraph *)graph)->left[0];
        g = ((struct ArcadeGraph *)graph)->left[1];
        b = ((struct ArcadeGraph *)graph)->left[2];
        tickCount = ((struct ArcadeGraph *)graph)->countLeft;
        tickStep = ((struct ArcadeGraph *)graph)->stepLeft;
        axisMaximum = ((struct ArcadeGraph *)graph)->maxLeft;
        x = ((struct ArcadeGraph *)graph)->x;
    }
    top = ((struct ArcadeGraph *)graph)->y + (((struct ArcadeGraph *)graph)->size >> 1);
    ((RaceBitfieldKeyText *)text)->orderingTable = (unsigned long *)ot;
    applyFontStyle((Vec3 *)text, ((struct ArcadeGraph *)graph)->font);
    ((RaceBitfieldKeyText *)text)->mode = ((struct ArcadeGraph *)graph)->mode;
    tickHeight = graphHeight / tickCount - 2;
    if (tickHeight < 1) tickHeight = 1;
    bottom = ((struct ArcadeGraph *)graph)->y + graphHeight;
    for (i = 1; ; i++) {
        int startOrY, ageOrX, scale, redOrTickX, green, blue, y, offset, value;
        if (i > tickCount) break;
        startOrY = ((struct ArcadeGraph *)graph)->duration * i / tickCount;
        ageOrX = ((struct ArcadeGraph *)graph)->frame - startOrY;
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
        y = ((struct ArcadeGraph *)graph)->y + graphHeight - offset;
        rect = menu_alloc_clip((unsigned long *)ot, color);
        rect->x = x;
        rect->y = y;
        rect->w = 2;
        rect->h = tickHeight;
        scale = ((struct ArcadeGraph *)graph)->size;
        startOrY = y + (scale >> 1);
        if ((startOrY < bottom) & (startOrY > top + scale + (scale >> 2))) {
            arcade_format_power_text(buf, value);
            if (rightSide) {
                ageOrX = x + 4;
                redOrTickX = x + 2;
            } else {
                int width = measureTextWithFixedWidthDigits((KeyText *)text, buf, 1, 0) + 4;
                ageOrX = x - width;
                redOrTickX = x - 2;
            }
            ((RaceBitfieldKeyText *)text)->color = dimColor;
            drawTextWithFixedWidthDigits((KeyText *)text, buf, ageOrX, startOrY, 1, ((struct ArcadeGraph *)graph)->spacing, 0);
            rect = menu_alloc_clip((unsigned long *)ot, color);
            rect->x = redOrTickX;
            rect->y = y;
            rect->w = 2;
            rect->h = 1;
            bottom = startOrY - scale - ((struct ArcadeGraph *)graph)->label_margin;
        }
        if (i == tickCount) {
            if (rightSide) ageOrX = x + 3;
            else {
                int width = measureSpacedText((KeyText *)text, unit, 1) + 2;
                ageOrX = x - width;
            }
            ((RaceBitfieldKeyText *)text)->color = dimColor;
            drawSpacedText((KeyText *)text, unit, ageOrX, top, 1);
        }
    }
}

static void arcade_draw_graph_rpm_axis(struct ArcadeGraph *g, unsigned long *ot, KeyText *text)
{
    struct Rect *rect;
    struct ArcadeLineSegment *line;
    char buf[256];
    int divisionCount, r, green, b, labelColor, gridColor, tickWidth, y, lastLabelRight, i, offset, age, scaledStartFrame, axisY;
    enum { delay = GT2_QUARTER_SECOND_FRAMES };
    divisionCount = g->count;
    ((RaceBitfieldKeyText *)text)->orderingTable = ot;
    applyFontStyle((Vec3 *)text, g->font);
    ((RaceBitfieldKeyText *)text)->mode = g->mode;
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
        labelWidth = measureSpacedText((KeyText *)text, buf, g->spacing);
        start = x - (labelWidth >> 1) - 1;
        if (lastLabelRight < start) {
            ((RaceBitfieldKeyText *)text)->color = labelColor;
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
            ((RaceBitfieldKeyText *)text)->color = labelColor;
            age = measureSpacedText((KeyText *)text, g_arcadeRpmAxisUnitText, 1);
            age = g->x + g->w - age - 5;
            label_x = age;
            age = g->y + g->h - 2;
            drawSpacedText(text, g_arcadeRpmAxisUnitText, label_x, age, 1);
        }
    }
}

static void arcade_draw_graph_curve(struct ArcadeGraph *g, unsigned long *ot, KeyText *text, int useRightAxis)
{
    struct ArcadeLineSegment *line;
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

void arcade_draw_graph_panel_item(struct ArcadeGraph *item, unsigned long *orderingTable, KeyText *textContext)
{
    struct ArcadeGraph *box = (struct ArcadeGraph *)item;
    int t = box->frame;
    enum { delay = GT2_QUARTER_SECOND_FRAMES };

    if (t == -1) {
        return;
    }
    if (t < -1) {
        struct GradientRect rect;
        int exitFramesRemaining = -1 - t;
        int dx, half_h, dy, bandIntensity;

        dx = box->w * (delay - exitFramesRemaining) / delay;
        half_h = (box->h + box->size) >> 1;
        dy = half_h * exitFramesRemaining / delay;
        bandIntensity = exitFramesRemaining * 192 / delay;

        rect.x = box->x + (dx >> 1);
        rect.w = box->w + dx - (dx >> 1);
        rect.y = box->y + half_h - dy;
        rect.h = dy * 2;
        rect.left = 0;
        rect.right = bandIntensity;
        arcade_draw_band(orderingTable, &rect);

        rect.x = box->x - dx;
        rect.left = bandIntensity;
        rect.right = 0;
        arcade_draw_band(orderingTable, &rect);

        gpu_alloc_draw_mode((unsigned long *)orderingTable, 32);
    } else {
        arcade_draw_graph_vertical_axis((unsigned int)box, (unsigned int)orderingTable, (unsigned int)textContext, 0);
        arcade_draw_graph_vertical_axis((unsigned int)box, (unsigned int)orderingTable, (unsigned int)textContext, 1);
        arcade_draw_graph_rpm_axis(box, (unsigned long *)orderingTable, (KeyText *)textContext);
        arcade_draw_graph_curve(box, (unsigned long *)orderingTable, (KeyText *)textContext, 0);
        arcade_draw_graph_curve(box, (unsigned long *)orderingTable, (KeyText *)textContext, 1);
        gpu_alloc_draw_mode((unsigned long *)orderingTable, box->mode);
    }
}

void arcade_build_garage_name_order(struct ArcadeGarageRawPage *garagePage, short *order)
{
    int sortedCount = 0, carIndex, offset, lo, hi, insertionIndex, j;

    for (offset = carIndex = 0; ; offset += 164, carIndex++) {
        char *name;

        if (carIndex >= garagePage->count)
            break;
        name = get_car_variant_trailing_data(((GarageEntry *)&garagePage->cars[0][offset])->model_id);
        lo = 0;
        insertionIndex = hi = sortedCount;
        if (sortedCount > 0) {
            for (;;) {
                insertionIndex = (hi + lo) >> 1;
                if ((int)crt_strcmp(name, get_car_variant_trailing_data(((GarageEntry *)garagePage->cars[order[insertionIndex]])->model_id)) < 0) {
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

static void arcade_init_garage_car_record(struct ArcadeGarageRawRecord * dst, unsigned int carId, unsigned int variantCode,ArcadeGarageCarModel * src)
{
    struct ArcadeGarageRawRecord *record = (struct ArcadeGarageRawRecord *)dst;

    record->first = carId;
    record->second = variantCode;
    record->data = *(ArcadeGarageCarModel *)src;
}

static int arcade_append_garage_car(struct ArcadeGarageRawPage *list, unsigned int carId, unsigned int variantCode, unsigned int src)
{
    if (list->count >= 100)
        return 0;

    arcade_init_garage_car_record((struct ArcadeGarageRawRecord *)list->cars[list->count], carId, variantCode, (ArcadeGarageCarModel *)src);
    list->count++;
    return 1;
}

void arcade_populate_empty_garage(void)
{
    enum { LICENSE_TABLE_DIRECTORY_OVERRIDE_MODE = 2 };
    unsigned int buf[34];
    unsigned short *variantValues;
    unsigned char *variantCodes;
    struct RaceGameState *gs = &g_game_state;
    struct ArcadeGarageRawPage *page0 = (struct ArcadeGarageRawPage *)&gs->pages[0];
    struct ArcadeGarageRawPage *page1 = (struct ArcadeGarageRawPage *)&gs->pages[1];
    unsigned short *table;
    int carTableCount;
    int i, car_id, variantCount, invalidCar;
    unsigned char variantCode;
    unsigned short **variantValuesOut;
    unsigned char **variantCodesOut;

    if (page0->count != 0)
        return;

    {
        char *base = g_license_test_table_directory;
        unsigned short *selected;
        if (table_directory_mode == LICENSE_TABLE_DIRECTORY_OVERRIDE_MODE)
            selected = (unsigned short *)((char *)override_table_directory + 16);
        else
            selected = (unsigned short *)(base + 256);
        table = selected;
    }

    carTableCount = table[3];
    i = 1;
    variantValuesOut = &variantValues;
    variantCodesOut = &variantCodes;
    for (; ; i++) {
        int primaryCarSlot;
        if (i >= 102)
            break;
        primaryCarSlot = (i % carTableCount) + 1;
        car_id = *(int *)stride_table_get_row((struct StrideTable *)table, primaryCarSlot - 1);
        variantCount = get_car_variant_values_and_codes(car_id, variantValuesOut, variantCodesOut);
        invalidCar = (get_car_variant_trailing_data(car_id) == 0) | (variantCount <= 0);
        if (!invalidCar) {
            variantCode = variantCodes[i % variantCount];
            build_packed_car_record(resolve_packed_event_row(primaryCarSlot), (CarRecord *)buf);
            arcade_append_garage_car(&g_game_state.pages[0], car_id, (signed char)variantCode, (unsigned int)buf);
        }
        if (i < 4) {
            int secondaryCarSlot = 18 - (i % 18);
            car_id = *(int *)stride_table_get_row((struct StrideTable *)table, secondaryCarSlot - 1);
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
