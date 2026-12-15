/*
 * Arcade course selection page, reverse-track toggles, movie handoff timers,
 * and the 15-entry ArcadeMenu page descriptor table (.data order matches retail).
 */
#include "arcade_hooks_internal.h"

extern short g_arcade_course_movie_delay_timer;
extern short g_arcade_course_pending_movie_command;

static void arcade_schedule_record_menu_selection_action(short arg1)
{
    *(unsigned short *)&g_arcade_course_pending_movie_command = arg1;
    *(unsigned short *)&g_arcade_course_movie_delay_timer = GT2_FADE_FRAMES;
}

extern short g_arcade_entry_table_0_count;
extern short g_arcade_entry_table_1_count;
extern short g_arcade_entry_table_2_count;
extern short g_arcade_entry_table_3_count;
extern short g_arcade_entry_table_4_count;
extern short g_arcade_entry_table_5_count;
extern short g_arcade_entry_table_6_count;

static void arcade_get_course_entry_tables(unsigned int *first, unsigned int *second, int *firstCount, int *secondCount)
{
    struct ArcadeEntry *a, *b;

    switch (*(short *)&g_arcade_selected_entry_mode) {
    case 0:
        a = gArcadeEntryTable0;
        b = gArcadeEntryTable1;
        *firstCount = g_arcade_entry_table_0_count;
        *secondCount = g_arcade_entry_table_1_count;
        break;
    case 1:
        a = gArcadeEntryTable2;
        b = gArcadeEntryTable3;
        *firstCount = g_arcade_entry_table_2_count;
        *secondCount = g_arcade_entry_table_3_count;
        break;
    case 2:
        a = b = gArcadeEntryTable4;
        *firstCount = g_arcade_entry_table_4_count;
        *secondCount = g_arcade_entry_table_4_count;
        break;
    case 3:
        a = b = gArcadeEntryTable5;
        *firstCount = g_arcade_entry_table_5_count;
        *secondCount = g_arcade_entry_table_5_count;
        break;
    case 4:
        a = b = gArcadeEntryTable6;
        *firstCount = g_arcade_entry_table_6_count;
        *secondCount = g_arcade_entry_table_6_count;
        break;
    }
    *first = (unsigned int)a;
    *second = (unsigned int)b;
}

static void *arcade_resolve_course_entry(void *base, void *alternate, int useAlternate, int index)
{
    struct Entry { char pad[28], flag, tail[3]; };
    struct Entry *entry = base;

    if (useAlternate)
        entry = alternate;
    entry += index;
    if (!entry->flag)
        entry = &((struct Entry *)base)[index];
    return entry;
}

extern int crt_strcat(char *, char *);
extern unsigned char g_arcade_course_text_fade_start_color[];
extern unsigned char g_arcade_course_name_color[];
extern unsigned char g_arcade_marked_course_name_color[];
extern int menu_interpolate_color(unsigned char *, unsigned char *, int, int);

static void arcade_draw_course_selection_item(void *arg1, int selected)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct ArcadeFontTable g_arcade_caption_font_table;
    struct MenuSliderTextContext {
        Vec3 font;
        unsigned int flags;
        void *draw;
        unsigned int color;
    } *text;
    struct Item {
        int pad;
        void *draw;
        short x, y, level, alternate, index;
        char *owner;
    } *item = arg1;
    struct Entry { int pad; char *name; int pad2; unsigned int flags; } *entry;
    char buf[128];
    char mark[8];
    unsigned int first, second;
    int firstCount, secondCount;
    char *list;
    struct { struct MenuSliderTextContext *text; } context[1];
    void *draw;
    int x, y, level, alternate, index;

    list = item->owner + 660;
    text = *(struct MenuSliderTextContext **)(item->owner + 452);
    draw = item->draw;
    x = item->x;
    y = item->y;
    level = item->level;
    bzero(buf, 128);
    mark[0] = 127;
    mark[1] = 0;
    context->text = text;
    index = item->index;
    alternate = item->alternate;
    if (selected < 0)
        return;
    applyFontStyle(&text->font, &g_arcade_caption_font_table);
    text->draw = draw;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    menu_interpolate_color(g_arcade_course_text_fade_start_color, g_arcade_course_name_color, level, 128);
    arcade_get_course_entry_tables(&first, &second, &firstCount, &secondCount);
    entry = arcade_resolve_course_entry((void *)first, (void *)second, alternate, index);
    crt_sprintf_gtos_alias(buf, "%d. ", index + 1);
    if ((entry->flags >> 4) & 1) {
        crt_strcat(buf, mark);
        menu_interpolate_color(g_arcade_course_text_fade_start_color, g_arcade_marked_course_name_color, level, 128);
        text->flags = (text->flags & ~0x600000) | 0x400000;
    }
    crt_strcat(buf, entry->name);
    text = context->text;
    text->color = level | level << 8 | level << 16 | 0x2000000;
    drawSpacedTextCentered(text, buf, x, y + 12, 1);
    if (selected == index)
        arcade_draw_list_image((void *)list, draw, x, y + 130, level);
}

int find_course_index(unsigned int, ...);

static void arcade_show_course_record_views(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned char *base;

    var1 = find_course_index(arg1, arg2, arg3, arg4);
    base = &g_race_block_base;
    arcade_lap_record_view_show(&g_arcade_course_lap_record_view, base + (var1 * 36 + 536));
    arcade_record_pair_view_show(&g_arcade_course_record_pair_view, (void *)arg2);
}

extern unsigned char g_arcade_course_selection_state[48];
extern unsigned char g_arcade_course_label_element_1[32];
extern unsigned char g_arcade_course_label_element_2[28];

void arcade_course_selection_init(unsigned int arg1)
{
    int arr[2];
    unsigned int a;
    unsigned int b;
    int count = 1;
    unsigned int sub = arg1 + 660;
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)((char *)arg1 + 456);

    arcade_get_course_entry_tables(&a, &b, &arr[0], &arr[1]);
    p->timer = GT2_MENU_DELAY_FRAMES;
    p->mode = 0;
    switch (*(short *)&g_arcade_selected_entry_mode) {
    case 2:
    case 3:
    case 4:
        break;
    default:
        if (arr[1] > 0) {
            count = 2;
        }
        break;
    }
    g_arcade_menu_dialog_3.callback = (void *)arcade_draw_course_selection_item;
    g_arcade_menu_dialog_3.arg = (void *)arg1;
    arr[1] = arr[0];
    arcade_selection_set_option_counts(&g_arcade_course_selection_state, count, arr);
    arcade_selection_init(&g_arcade_course_selection_state, &g_arcade_menu_dialog_3, 0);
    arcade_cancel_list_image_load((void *)sub, (void *)arg1);
    arcade_request_list_image(sub, arg1, *(unsigned int *)(a + 16));
    g_arcade_record_style_1_extra = -1;
    g_arcade_record_style_2_extra = -1;
    g_arcade_record_style_3_extra = -1;
    arcade_lap_record_view_reset(&g_arcade_course_lap_record_view);
    arcade_record_pair_view_reset(&g_arcade_course_record_pair_view);
    arcade_init_layer_element(&g_arcade_course_label_element_1, &g_arcade_label_style_1);
    arcade_init_layer_element(&g_arcade_course_label_element_2, &g_arcade_label_style_2);
    *(short *)&g_arcade_course_movie_delay_timer = -1;
}

/* Updates arcade course carousel navigation, background movie preview commands,
 * and lap-record panel refreshes when the highlighted track changes. */
unsigned int arcade_course_selection_update(char *menu)
{
    extern int g_arcade_post_course_selection_entry[];
    extern void arcade_selection_begin_fade_in(void *), arcade_start_layer_element(unsigned int);
    extern void menu_advance_gauge_transition(void *), arcade_update_layer_element(unsigned int);
    extern void arcade_menu_forward_movie_command(unsigned int, int), arcade_menu_request_movie_stop(int);
    extern int arcade_selection_update(void *, void *);
    extern void arcade_begin_layer_element_exit(void *);
    extern void arcade_stop_default_sequence(void), strcpy(char *, char *);
    short *selection;
    struct Panel { short pad[2], level, rest[9], state; };
    struct Entry {
        int pad;
        char *name;
        short *data;
        int pad2;
        unsigned int id;
        int pad3, value;
    };
    int count1, count2;
    unsigned int first, second;
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(menu + 456);
    char *sub = menu + 660;
    int result = 0;
    int action, index;
    struct Entry *entry;

    arcade_get_course_entry_tables(&first, &second, &count1, &count2);
    if (p->timer > 0 && --p->timer == 0) {
        arcade_selection_begin_fade_in(&g_arcade_course_selection_state);
        ((void (*)())arcade_show_course_record_views)(((struct Entry *)first)->id, ((struct Entry *)first)->data);
        arcade_schedule_record_menu_selection_action(((struct Entry *)first)->data[3]);
        g_arcade_record_style_1_extra = 0;
        g_arcade_record_style_2_extra = 0;
        g_arcade_record_style_3_extra = 0;
        arcade_start_layer_element((unsigned int)&g_arcade_course_label_element_1);
        arcade_start_layer_element((unsigned int)&g_arcade_course_label_element_2);
    }
    arcade_record_pair_view_update(&g_arcade_course_record_pair_view);
    menu_advance_gauge_transition(&g_arcade_record_style_1);
    menu_advance_gauge_transition(&g_arcade_record_style_2);
    menu_advance_gauge_transition(&g_arcade_record_style_3);
    arcade_lap_record_view_update(&g_arcade_course_lap_record_view);
    arcade_update_layer_element((unsigned int)&g_arcade_course_label_element_1);
    arcade_update_layer_element((unsigned int)&g_arcade_course_label_element_2);
    if (!p->mode && *(short *)&g_arcade_course_movie_delay_timer >= 0 && --*(short *)&g_arcade_course_movie_delay_timer == 0)
        arcade_menu_forward_movie_command((unsigned int)menu, *(short *)&g_arcade_course_pending_movie_command);
    selection = (short *)&g_arcade_course_selection_state;
    action = arcade_selection_update(&g_arcade_course_selection_state, menu + 420);
    index = selection[5];
    switch (action) {
    case -3:
        play_menu_sfx(7);
        arcade_menu_request_movie_stop((int)menu);
        entry = arcade_resolve_course_entry((void *)first, (void *)second, selection[4], index);
        arcade_request_list_image((unsigned int)sub, (unsigned int)menu, entry->id);
        arcade_schedule_record_menu_selection_action(entry->data[3]);
        ((void (*)())arcade_show_course_record_views)(entry->id, entry->data);
        break;
    case -2:
        break;
    case -1:
        play_menu_sfx(4);
        p->mode = 1;
        arcade_menu_request_movie_stop((int)menu);
        *(short *)&g_arcade_course_movie_delay_timer = -1;
        arcade_cancel_list_image_load(sub, menu);
        arcade_selection_begin_fade_out(&g_arcade_course_selection_state);
        arcade_record_pair_view_fade_out(&g_arcade_course_record_pair_view);
        {
            struct Panel *panel = (struct Panel *)&g_arcade_record_style_1;
            panel->state = ~panel->level;
        }
        {
            struct Panel *panel = (struct Panel *)&g_arcade_record_style_2;
            panel->state = ~panel->level;
        }
        {
            struct Panel *panel = (struct Panel *)&g_arcade_record_style_3;
            panel->state = ~panel->level;
        }
        arcade_lap_record_view_fade_out(&g_arcade_course_lap_record_view);
        arcade_begin_layer_element_exit(&g_arcade_course_label_element_1);
        arcade_begin_layer_element_exit(&g_arcade_course_label_element_2);
        result = 2;
        break;
    default:
        if (sub[24]) {
            int id, value;
            short *current;
            arcade_stop_default_sequence();
            p->mode = 1;
            arcade_menu_request_movie_stop((int)menu);
            arcade_cancel_list_image_load(sub, menu);
            play_menu_sfx(3);
            current = (short *)&g_arcade_course_selection_state;
            arcade_selection_begin_fade_out(&g_arcade_course_selection_state);
            arcade_record_pair_view_fade_out(&g_arcade_course_record_pair_view);
            {
                struct Panel *panel = (struct Panel *)&g_arcade_record_style_1;
                panel->state = ~panel->level;
            }
            {
                struct Panel *panel = (struct Panel *)&g_arcade_record_style_2;
                panel->state = ~panel->level;
            }
            {
                struct Panel *panel = (struct Panel *)&g_arcade_record_style_3;
                panel->state = ~panel->level;
            }
            arcade_lap_record_view_fade_out(&g_arcade_course_lap_record_view);
            arcade_begin_layer_element_exit(&g_arcade_course_label_element_1);
            arcade_begin_layer_element_exit(&g_arcade_course_label_element_2);
            arcade_push_stack_entry((struct ArcadeStack *)menu, (int)g_arcade_post_course_selection_entry);
            entry = arcade_resolve_course_entry((void *)first, (void *)second, current[4], index);
            id = entry->id;
            value = entry->value;
            strcpy(g_arcade_race_menu_snapshot.name, entry->name);
            g_arcade_race_menu_snapshot.course = id;
            g_arcade_race_menu_snapshot.option = value;
            g_arcade_race_menu_snapshot.course_image = *(int *)(sub + 12);
            result = 1;
        } else {
            play_menu_sfx(0);
        }
        break;
    }
    return result;
}

extern void arcade_menu_draw_movie_sprite(int, int, int, int, int);
extern int menu_get_gauge_transition_level(void *);
extern void menu_draw_transition_gauge(void *, unsigned long *, int, int);
extern void arcade_record_pair_view_draw(void *, unsigned long *, void *, int, int, int);
extern void arcade_lap_record_view_draw(void *, unsigned long *, void *, int, int);
extern unsigned char g_arcade_course_record_label_color[];
extern char g_arcade_record_pair_labels[], g_arcade_lap_record_label[];
extern int g_arcade_early_jp_lap_record_label;
extern char g_arcade_early_jp_record_pair_labels[];
void arcade_course_selection_draw(char *stack, char *page)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct ArcadeFontTable g_arcade_ui_font_table;
    struct MenuSliderTextContext {
        Vec3 font;
        unsigned int flags;
        unsigned long *draw;
        unsigned int color;
    };
    unsigned long *ot = *(unsigned long **)(8 + page);
    struct MenuSliderTextContext *text = *(struct MenuSliderTextContext **)(stack + 452);
    struct MenuSliderTextContext *context;
    int level;

    context = text;
    arcade_selection_draw(&g_arcade_course_selection_state, ot + 2);
    arcade_menu_draw_movie_sprite((int)stack, (int)ot, 24, 250, 128);
    level = menu_get_gauge_transition_level(&g_arcade_record_style_1);
    if (level > 0) {
        applyFontStyle(&text->font, &g_arcade_ui_font_table);
        text->draw = ot;
        text->flags = (text->flags & ~0x600000) | 0x200000;
        text->color = menu_interpolate_color(g_arcade_course_text_fade_start_color, g_arcade_course_record_label_color, level, 128);
#if GT2_HAS_COMPACT_MENU_TEXT
        drawSpacedText(text, g_arcade_early_jp_record_pair_labels, 28, 170, 1);
        drawSpacedText(text, g_arcade_early_jp_record_pair_labels + 20, 28, 218, 1);
#else
        drawSpacedText(text, g_arcade_record_pair_labels, 28, 170, 1);
        drawSpacedText(text, g_arcade_record_pair_labels + 27, 28, 218, 1);
#endif
    }
    menu_draw_transition_gauge(&g_arcade_record_style_1, ot, 24, 150);
    menu_draw_transition_gauge(&g_arcade_record_style_2, ot, 24, 198);
    arcade_record_pair_view_draw(&g_arcade_course_record_pair_view, ot, text, 130, 190, 48);
    level = menu_get_gauge_transition_level(&g_arcade_record_style_3);
    if (level > 0) {
        applyFontStyle(&text->font, &g_arcade_ui_font_table);
        text->draw = ot;
        text->flags = (text->flags & ~0x600000) | 0x200000;
        text->color = menu_interpolate_color(g_arcade_course_text_fade_start_color, g_arcade_course_record_label_color, level, 128);
#if GT2_HAS_COMPACT_MENU_TEXT
        drawSpacedText(text, &g_arcade_early_jp_lap_record_label, 42, 390, 1);
#else
        drawSpacedText(text, g_arcade_lap_record_label, 42, 390, 1);
#endif
    }
    menu_draw_transition_gauge(&g_arcade_record_style_3, ot, 38, 370);
    arcade_lap_record_view_draw(&g_arcade_course_lap_record_view, ot, context, 80, 380);
    arcade_draw_layer_element(&g_arcade_course_label_element_1, ot + 1, 352, 372);
    gpu_alloc_draw_mode(ot + 1, 512);
    arcade_draw_layer_element(&g_arcade_course_label_element_2, ot + 4, 0, 106);
    gpu_alloc_draw_mode(ot + 4, 512);
}

int arcade_course_confirm_delay_init(struct ArcadeStack *s)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)((char *)s + 456);
    p->timer = GT2_MENU_DELAY_FRAMES;
    return p->timer;
}

int arcade_course_confirm_delay_update(struct ArcadeStack *s)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(456 + (char *)s);
    int result = 0;

    if (p->timer > 0 && --p->timer == 0) {
        result = 3;
    }
    return result;
}

void arcade_course_confirm_delay_draw_noop(void)
{
}

extern unsigned int g_arcade_record_menu_config[];
extern int g_arcade_title_ctx_ptr;
extern int g_title_ctx_ptr;
unsigned int arcade_get_work_buffer(void);

void arcade_record_menu_init_hook(void)
{
    struct {
        unsigned int a;
        int b;
        void *c;
    } *p = (void *)g_arcade_record_menu_config;

    p->a = arcade_get_work_buffer();
    p->b = g_arcade_title_ctx_ptr;
    p->c = &g_title_ctx_ptr;
    arcade_record_menu_configure(p);
    arcade_record_menu_init();
}

unsigned int arcade_record_menu_update_hook(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    int ret = 0;
    unsigned int p = arg1 + 420;

    if (arg2 == 0)
        p = 0;
    switch (((int (*)(unsigned int, unsigned int, unsigned int, unsigned int))arcade_record_menu_update)(p, arg2, arg3, arg4)) {
    case 0:
        break;
    case 3:
    {
        unsigned char *base = &g_race_block_base;
        arcade_build_car_summary_table(&g_arcade_slot1_car_summary_table, base + 0x7c9c);
        break;
    }
    case 1:
        play_menu_sfx(4);
        ret = 2;
        break;
    }
    return ret;
}

void arcade_record_menu_draw_hook(unsigned int arg1, unsigned int *arg2)
{
    arcade_record_menu_draw(arg2[2] + 16);
}

/* Arcade menu page descriptors and course-selection palette colors (0x80052194..0x80052603). */
unsigned char g_arcade_course_text_fade_start_color[] = { 0, 0, 0, 2 };
unsigned char g_arcade_course_name_color[] = { 96, 96, 96, 0 };
unsigned char g_arcade_marked_course_name_color[] = { 96, 96, 96, 0 };
unsigned char g_arcade_course_record_label_color[] = { 96, 96, 96, 2 };
unsigned int g_arcade_record_menu_config[] = {
    0, 0, 0, (unsigned int)&g_arcade_small_font_table, (unsigned int)&g_arcade_ui_font_table, (unsigned int)&g_arcade_caption_font_table, 30
};
int g_arcade_entry_mode_stack_entry[21] = {
    (int)arcade_init_entry_mode, (int)arcade_update_stack_countdown, (int)arcade_noop_hook,
};
int g_arcade_countdown_next_entry[21] = {
    (int)arcade_init_main_menu, (int)arcade_update_main_menu, (int)arcade_draw_main_menu,
    0x0010a0ff, (int)g_arcade_text_record_buffer
};
int g_arcade_race_menu_entry[21] = {
    (int)arcade_init_race_menu, (int)arcade_update_race_menu, (int)arcade_draw_race_menu,
    0x0010a0ff, (int)g_arcade_page_heading_2
};
int g_arcade_pair_menu_entry[21] = {
    (int)arcade_init_pair_menu, (int)arcade_update_pair_menu, (int)arcade_draw_pair_menu,
    0x0010a0ff, (int)g_arcade_page_heading_2
};
int g_arcade_level_menu_entry[21] = {
    (int)arcade_init_level_menu, (int)arcade_update_level_menu, (int)arcade_draw_level_menu,
    0x0010a0ff, (int)g_arcade_page_heading_3
};
int g_arcade_class_menu_entry[21] = {
    (int)arcade_init_class_menu, (int)arcade_update_class_menu, (int)arcade_draw_class_menu,
    0x0010a0ff, (int)g_arcade_page_heading_4
};
int g_arcade_dirt_menu_entry[21] = {
    (int)arcade_init_dirt_menu, (int)arcade_update_dirt_menu, (int)arcade_draw_dirt_menu,
    0x0010a0ff, (int)g_arcade_page_heading_4
};
int g_arcade_class_car_selection_entry[21] = {
    (int)arcade_init_car_selection_menu, (int)arcade_update_car_selection_menu, (int)arcade_draw_car_selection_menu,
    0x0010a0ff, (int)g_arcade_page_heading_5
};
int g_arcade_group_car_selection_entry[21] = {

    (int)arcade_init_saved_car_selection_menu,
    (int)arcade_update_saved_car_selection_menu, (int)arcade_draw_single_player_car_selection,
    0x00e8ac5c, (int)g_arcade_page_heading_6
};
int g_arcade_pair_car_selection_entry[21] = {
    (int)arcade_init_two_player_car_selection, (int)arcade_update_two_player_car_selection, (int)arcade_draw_two_player_car_selection,
    0x0010a0ff, (int)g_arcade_pair_car_selection_heading
};
int g_arcade_course_selection_entry[21] = {
    (int)arcade_course_selection_init,
    (int)arcade_course_selection_update,

    (int)arcade_course_selection_draw,
    0x0010a0ff, (int)g_arcade_record_view_heading
};
int g_arcade_post_course_selection_entry[21] = {
    (int)arcade_course_confirm_delay_init, (int)arcade_course_confirm_delay_update, (int)arcade_course_confirm_delay_draw_noop,
};
int g_arcade_record_menu_entry[21] = {
    (int)arcade_record_menu_init_hook, (int)arcade_record_menu_update_hook, (int)arcade_record_menu_draw_hook,
    0x000ab4dc, (int)g_arcade_page_heading_9
};
