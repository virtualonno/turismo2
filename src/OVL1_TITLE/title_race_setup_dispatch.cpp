#include "gt2_config.h"
#include "menu_race_data.h"

/* The font pack reuses the race data and TIM work area. */
u_long g_title_font_pack[0xc8000 / sizeof(u_long)] __attribute__((common));

extern "C" RaceSetup *title_prepare_event_race_setup(void);
extern "C" RaceSetup *title_prepare_license_race_setup(void);
extern "C" int title_prepare_arcade_race_setup(void);
extern "C" void title_prepare_garage_race_entries(void);

extern "C" void title_dispatch_race_setup(void)
{
    unsigned long base = (unsigned long)&g_game_state;
    RaceSetup *setup = (RaceSetup *)(base + 0xbf7c);

    switch (setup->kind[1]) {
    case 0:
        g_license_test_table_directory = load_mode1_combined_table_directory(g_title_race_table_buffer, 0x30000);
        if (title_prepare_arcade_race_setup() != 0) {
            g_license_test_table_directory = load_car_data_table_directory(g_title_font_pack, 0xc8000);
            title_prepare_garage_race_entries();
        }
        break;
    case 1:
        switch (setup->kind[2]) {
        case 1:
        case 2:
        case 7:
        case 8:
        case 9:
        case 10:
            g_gtmenu_event_directory = load_gtmenu_event_directory(g_title_race_table_buffer, 0x30000);
            g_license_test_table_directory = load_car_data_table_directory(g_title_font_pack, 0xc8000);
            title_prepare_event_race_setup();
            break;
        case 11:
            {
                int i;

#if GT2_EARLY_JP_ARCADE_LAYOUT
                volume_read_file(GTMenuLookupValueByName(setup->name), g_title_race_table_buffer);
#else
                volume_read_file_alt(GTMenuLookupValueByName(setup->name), (signed char *)g_title_race_table_buffer);
#endif
                copy_replay_data_to_second_slot(g_title_race_table_buffer);
                g_gtmenu_event_directory = load_gtmenu_event_directory(g_title_race_table_buffer, 0x30000);
                g_license_test_table_directory = load_car_data_table_directory(g_title_font_pack, 0xc8000);
                title_prepare_event_race_setup();
                setup->count = 1;
                for (i = 0; ; i++) {
                    CarPrepEntry *entry;

                    if (i >= setup->count)
                        break;
                    entry = &setup->entries[i];
                    buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, i));
                }
            }
            break;
        default:
            g_license_test_table_directory = load_mode3_combined_table_directory(g_title_race_table_buffer, 0x30000);
            title_prepare_license_race_setup();
            break;
        }
        break;
    }
}

extern "C" void title_read_asset_pack(void *data, int index)
{
    volume_read_file(index, data);
    get_asset_pack_size(index);
}

extern "C" void gpu_upload_tim_block_to_rect(u_long *p, RECT *r);
extern "C" void gpu_dma_sync(void);

extern "C" void title_upload_tim_to_texture_page(u_long *tim, int tpage)
{
    u_long *p = tim + 2;
    RECT rect;

    if ((tim[1] >> 3) & 1) {
        p = (u_long *)((char *)p + *p);
    }
    rect.x = (tpage & 0xf) << 6;
    rect.y = (tpage & 0x10) << 4;
    rect.w = ((u_short *)p)[4];
    rect.h = ((u_short *)p)[5];
    gpu_upload_tim_block_to_rect(p, &rect);
    gpu_dma_sync();
}

extern "C" void initialize_regional_car_table(void *, int);

#if GT2_US_GT_MODE
short g_title_tpage14_tim_indices[22] = {
    66, 69, 68, 63, 64, 65, 67, 0, 58, 0, 59, 0, 58, 0, 58, 0, 58, 0, 58, 0, 58, 0,
};
#elif GT2_PAL_ARCADE
short g_title_tpage14_tim_indices[8] = { 66, 69, 68, 63, 64, 65, 67, 0 };
#elif GT2_EARLY_JP_ARCADE_LAYOUT
short g_title_tpage14_tim_indices[8] = { 39, 42, 41, 36, 37, 38, 40, 0 };
#elif GT2_DISC_ARCADE
short g_title_tpage14_tim_indices[8] = { 51, 54, 53, 48, 49, 50, 52, 0 };
#else
short g_title_tpage14_tim_indices[22] = { 66, 69, 68, 63, 64, 65, 67, 0, 58, 0, 59, 0, 58, 0, 58, 0, 58, 0, 58, 0, 58, 0 };
#endif

#if GT2_STANDARD_LAYOUT
#if GT2_PAL_ARCADE
int g_title_tpage6_tim_indices[14] = { 58, 59, 58, 58, 58, 58, 58, 60, 61, 60, 60, 60, 60, 60 };
#elif GT2_DISC_ARCADE
int g_title_tpage6_tim_indices[14] = { 43, 44, 43, 43, 43, 43, 43, 45, 46, 45, 45, 45, 45, 45 };
#else
int g_title_tpage6_tim_indices[7] = { 60, 61, 60, 60, 60, 60, 60 };
#endif

#endif

unsigned char g_title_regional_car_table_buffer[0xc800] = { 0 };

extern "C" void title_initialize_textures_and_car_table(void)
{
#if GT2_EARLY_JP_ARCADE_LAYOUT
    u_long *tim = g_title_font_pack;
    u_long *clut, *image;
    RECT rect;

    volume_read_file_alt(35, (signed char *)tim);
    title_upload_tim_to_texture_page(tim, 13);
    volume_read_file_alt(33, (signed char *)tim);

    clut = tim + 2;
    rect.x = 384;
    rect.y = 511;
    rect.w = ((u_short *)clut)[4];
    rect.h = ((u_short *)clut)[5];
    gpu_upload_tim_block_to_rect(clut, &rect);

    image = (u_long *)((char *)clut + *clut);
    rect.x = 384;
    rect.y = 0;
    rect.w = ((u_short *)image)[4];
    rect.h = ((u_short *)image)[5];
    gpu_upload_tim_block_to_rect(image, &rect);

    title_read_asset_pack(tim, 12);
    title_upload_tim_to_texture_page(tim, 29);
    title_read_asset_pack(tim, 9);
    title_upload_tim_to_texture_page(tim, 30);
    initialize_regional_car_table(g_title_regional_car_table_buffer, sizeof(g_title_regional_car_table_buffer));
#else
#if GT2_US_ARCADE
    title_read_asset_pack(g_title_font_pack, 17);
#else
    title_read_asset_pack(g_title_font_pack, 22);
#endif
    title_upload_tim_to_texture_page(g_title_font_pack, 29);
    title_read_asset_pack(g_title_font_pack, 13);
    title_upload_tim_to_texture_page(g_title_font_pack, 30);
    initialize_regional_car_table(g_title_regional_car_table_buffer, sizeof(g_title_regional_car_table_buffer));
#endif
}

#if GT2_EARLY_JP_ARCADE_LAYOUT
extern "C" void title_load_localized_textures(void)
{
    u_long *tim = g_title_font_pack;
    int index = *(unsigned char *)&g_game_state;

    title_read_asset_pack(tim, g_title_tpage14_tim_indices[index]);
    title_upload_tim_to_texture_page(tim, 14);
}
#else
extern "C" void volume_read_file_alt(int, signed char *);

extern "C" void title_load_localized_textures(void)
{
    u_long *tim = g_title_font_pack;
    u_long *clut, *image;
    RECT rect;
    int index = *(unsigned char *)&g_game_state;

    title_read_asset_pack(tim, g_title_tpage14_tim_indices[index]);
    title_upload_tim_to_texture_page(tim, 14);
#if GT2_US_ARCADE
    volume_read_file_alt(47, (signed char *)tim);
#else
    volume_read_file_alt(62, (signed char *)tim);
#endif
    title_upload_tim_to_texture_page(tim, 12);
    volume_read_file_alt(g_title_tpage6_tim_indices[index], (signed char *)tim);

    clut = tim + 2;
    rect.x = 384;
    rect.y = 511;
    rect.w = ((u_short *)clut)[4];
    rect.h = ((u_short *)clut)[5];
    gpu_upload_tim_block_to_rect(clut, &rect);

    image = (u_long *)((char *)clut + *clut);
    rect.x = 384;
    rect.y = 0;
    rect.w = ((u_short *)image)[4];
    rect.h = ((u_short *)image)[5];
    gpu_upload_tim_block_to_rect(image, &rect);
}

extern "C" void volume_read_file_alt(int, signed char *);

extern "C" void title_load_language_menu_textures(void)
{
    u_long *tim = g_title_font_pack;
    u_long *clut, *image;
    RECT rect;

#if GT2_US_ARCADE
    volume_read_file_alt(37, (signed char *)tim);
#else
    volume_read_file_alt(47, (signed char *)tim);
#endif
    clut = tim + 2;
    rect.x = 384;
    rect.y = 511;
    rect.w = ((u_short *)clut)[4];
    rect.h = ((u_short *)clut)[5];
    gpu_upload_tim_block_to_rect(clut, &rect);

    image = (u_long *)((char *)clut + *clut);
    rect.x = 384;
    rect.y = 0;
    rect.w = ((u_short *)image)[4];
    rect.h = ((u_short *)image)[5];
    gpu_upload_tim_block_to_rect(image, &rect);

#if GT2_US_ARCADE
    volume_read_file_alt(38, (signed char *)tim);
#else
    volume_read_file_alt(48, (signed char *)tim);
#endif
    title_upload_tim_to_texture_page(tim, 28);
}
#endif

extern "C" void title_load_active_record();
extern "C" void __8BaseMenu(void *);
extern "C" void set_root_page__8BaseMenuP12BaseMenuPage(void *, void *);
extern "C" void destroy_base_menu(void *, int) __asm__("_._8BaseMenu");
extern "C" int exec__14ScreenViewLoop(void *);
extern "C" void title_apply_pad_level_calibrations(const unsigned char *);
extern "C" void overlay_switch_to_entry(int, ...);
extern "C" void title_load_next_car_and_switch_overlay();
extern "C" void race_session_overlay_entry(int);
extern "C" void gpu_set_display_disable(int);
extern "C" void overlay_return(int);
extern "C" int title_load_read_selected_file(void *);
extern "C" void title_unpack_replay_from_entry_blocks(void *, void *, int);
struct TitleFade;
extern unsigned char g_overlay_transition_state[];
extern struct TitlePageData g_title_load_and_language_pages[];
extern struct TitlePageData g_title_menu_list_page;
extern struct TitlePageData g_title_choice3_root_page;
extern struct TitlePageData g_title_choice4_root_page;
extern struct TitlePageData g_title_selection_transition_pages[];
extern struct TitlePageData g_title_menu_page_pair[];
extern struct TitlePageData g_title_hook_menu_entry_page_data;

extern "C" void title_run_main_menu(int arg1)
{
    struct State { char ready, mode, flag, choice, pad[10]; short count; char cycle; };
    char task[544];
    int result;

    title_initialize_textures_and_car_table();
    if (!((State *)&g_overlay_transition_state)->ready) {
        title_load_active_record();
#if GT2_LOCALE_EU
        title_load_language_menu_textures();
#endif
        ((State *)&g_overlay_transition_state)->ready = 1;
        __8BaseMenu(task);
        set_root_page__8BaseMenuP12BaseMenuPage(task, g_title_load_and_language_pages);
        do {
            result = exec__14ScreenViewLoop(task);
            if (result >= 2)
                continue;
            if (result >= 0)
                break;
        } while (1);
        destroy_base_menu(task, 2);
    }
    title_load_active_record();
    {
        unsigned char *base = (unsigned char *)&g_game_state;
        title_apply_pad_level_calibrations(base);
        title_load_localized_textures();
        short *p = (short *)(base + 184);
        p[34] = 0;
        p[35] = 0;
    }
    switch (((State *)&g_overlay_transition_state)->flag) {
    case 2: goto resume;
    case 0: break;
    case 3:
    default: overlay_switch_to_entry(1, title_load_next_car_and_switch_overlay, 0);
    }
menu:
    __8BaseMenu(task);
    set_root_page__8BaseMenuP12BaseMenuPage(task, &g_title_menu_list_page);
    do {
        result = exec__14ScreenViewLoop(task);
        if (result >= 2)
            continue;
        if (result >= 0)
            break;
    } while (1);
    destroy_base_menu(task, 2);
    gpu_set_display_disable(1);
    switch (((State *)&g_overlay_transition_state)->choice) {
    case 0:
#if GT2_DISC_ARCADE
        ((State *)&g_overlay_transition_state)->mode = 1;
        ((State *)&g_overlay_transition_state)->flag = 1;
        overlay_return(2);
#else
        ((State *)&g_overlay_transition_state)->mode = 4;
        ((State *)&g_overlay_transition_state)->flag = 3;
        overlay_return(4);
#endif
        goto first;
    case 1:
        ((State *)&g_overlay_transition_state)->mode = 2;
        ((State *)&g_overlay_transition_state)->flag = 2;
        goto resume;
    default:
    case 3:
first:
        __8BaseMenu(task);
        set_root_page__8BaseMenuP12BaseMenuPage(task, &g_title_choice3_root_page);
        do {
            result = exec__14ScreenViewLoop(task);
            if (result >= 2)
                continue;
            if (result >= 0)
                break;
        } while (1);
        destroy_base_menu(task, 2);
        goto menu;
    case 4:
        __8BaseMenu(task);
        set_root_page__8BaseMenuP12BaseMenuPage(task, &g_title_choice4_root_page);
        do {
            result = exec__14ScreenViewLoop(task);
            if (result >= 2)
                continue;
            if (result >= 0)
                break;
        } while (1);
        destroy_base_menu(task, 2);
        goto menu;
    case 2:
        __8BaseMenu(task);
        set_root_page__8BaseMenuP12BaseMenuPage(task, g_title_selection_transition_pages);
        do {
            result = exec__14ScreenViewLoop(task);
            if (result >= 2)
                continue;
            if (result >= 0)
                break;
        } while (1);
        title_apply_pad_level_calibrations((unsigned char *)&g_game_state);
        destroy_base_menu(task, 2);
        goto menu;
    case 5:
        __8BaseMenu(task);
        set_root_page__8BaseMenuP12BaseMenuPage(task, g_title_menu_page_pair);
        do {
            result = exec__14ScreenViewLoop(task);
            if (result >= 2)
                continue;
            if (result >= 0)
                break;
        } while (1);
        destroy_base_menu(task, 2);
        goto menu;
    case 6: {
        State *s = (State *)&g_overlay_transition_state;
#if GT2_DISC_ARCADE
        int cycle = s->cycle;
        s->mode = 0;
        s->flag = 0;
        if (++cycle >= 4)
            cycle = 0;
        s->cycle = cycle;
        if (!cycle)
            overlay_return(5);
        int n = s->count;
#else
        int n = s->count;
        s->mode = 0;
        s->flag = 0;
#endif
        int total = title_load_read_selected_file(g_title_font_pack);
        title_unpack_replay_from_entry_blocks(g_title_font_pack, (char *)g_title_font_pack + 0x24000, n);
        if (++n >= total)
            n = 0;
        s->count = n;
        goto done;
    }
    }
resume:
    __8BaseMenu(task);
    set_root_page__8BaseMenuP12BaseMenuPage(task, &g_title_hook_menu_entry_page_data);
    do {
        result = exec__14ScreenViewLoop(task);
        if (result >= 2)
            continue;
        if (result >= 0)
            break;
    } while (1);
    {
        char *current = task;
        if (!current[540]) {
            ((State *)&g_overlay_transition_state)->mode = 0;
            ((State *)&g_overlay_transition_state)->flag = 0;
            destroy_base_menu(task, 2);
            goto menu;
        }
        destroy_base_menu(task, 2);
    }
done:
    title_dispatch_race_setup();
    disp_wait_vsync(1);
    gpu_set_display_disable(1);
    disp_wait_vsync(2);
    overlay_switch_to_entry(0, race_session_overlay_entry, 1);
    gpu_set_display_disable(1);
    goto menu;
}

struct TitleFade {
    unsigned char pad_00[2];
    unsigned char flag;
    unsigned char pad_03[11];
    short count;
};
extern unsigned char g_overlay_transition_state[];
extern unsigned char g_title_race_table_buffer[];
extern int g_license_test_table_directory;
extern "C" int load_mode1_combined_table_directory(void *buffer, int size);
extern "C" void load_car_info_by_index(int count);
extern "C" void overlay_switch_to_entry(int, ...);
extern "C" void race_session_overlay_entry(int);

extern "C" void title_load_next_car_and_switch_overlay(void)
{
    TitleFade *fade = (TitleFade *)g_overlay_transition_state;

    fade->flag = 0;
    fade->count++;
    g_license_test_table_directory = load_mode1_combined_table_directory(g_title_race_table_buffer, 0x30000);
    load_car_info_by_index(fade->count);
    GTMenuCreateRaceSetupFromEvent(1, 0, 0, 0, 0, 0, 0);
    overlay_switch_to_entry(0, race_session_overlay_entry, 1);
}

extern struct LevelCalibration { unsigned char data[20]; } pad_level_calibrations[2];

extern "C" void title_apply_pad_level_calibrations(const unsigned char *settings)
{
    pad_level_calibrations[0] = *(const LevelCalibration *)(72 + settings);
    pad_level_calibrations[1] = *(const LevelCalibration *)(settings + 154);
}

/* Round the read-only contribution after the compiler's switch tables. */
