#include "gt2_config.h"
#include "gt2_race_config.h"
#include "gt2_volume_ids.h"
#include "cd/volume_directory.h"
#include "title/title_race_setup.h"
#include "boot/overlay_transition_state.h"

enum {
    TITLE_TRANSITION_RESUME = 2,
    TITLE_TRANSITION_MENU = 0,
    TITLE_TRANSITION_NEXT_CAR = 3,
    TITLE_MENU_CHOICE_START = 0,
    TITLE_MENU_CHOICE_RESUME = 1,
    TITLE_MENU_CHOICE_HOOK = 3,
    TITLE_MENU_CHOICE_SETUP = 4,
    TITLE_MENU_CHOICE_SELECTION = 2,
    TITLE_MENU_CHOICE_PAIR = 5,
    TITLE_MENU_CHOICE_CLASS = 6
};

/* The font pack reuses the race data and TIM work area. */
u_long g_title_font_pack[0xc8000 / sizeof(u_long)] __attribute__((common));

void title_dispatch_race_setup(void)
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

#if !GT2_COMPRESSED_LICENSE_FILES
                volume_read_file(GTMenuLookupValueByName(setup->name), g_title_race_table_buffer);
#else
                volume_inflate_file(GTMenuLookupValueByName(setup->name), (signed char *)g_title_race_table_buffer);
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

void title_read_asset_pack(u_long *data, int index)
{
    volume_read_file(index, data);
    get_asset_pack_size(index);
}

void title_upload_tim_to_texture_page(u_long *tim, int tpage)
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

#if GT2_DISC_ARCADE
short g_title_tpage14_tim_indices[8] = GT2_VOL_TITLE_PAGE14;
#else
short g_title_tpage14_tim_indices[22] = {
    66, 69, 68, 63, 64, 65, 67, 0, 58, 0, 59, 0, 58, 0, 58, 0, 58, 0, 58, 0, 58, 0,
};
#endif

#if GT2_HAS_LOCALIZED_TITLE_FILES
#if GT2_DISC_ARCADE
int g_title_tpage6_tim_indices[14] = GT2_VOL_TITLE_PAGE6_ARCADE;
#else
int g_title_tpage6_tim_indices[7] = { 60, 61, 60, 60, 60, 60, 60 };
#endif

#endif

static unsigned char g_title_regional_car_table_buffer[0xc800] = { 0 };

void title_initialize_textures_and_car_table(void)
{
#if !GT2_HAS_LOCALIZED_TITLE_FILES
    u_long *tim = g_title_font_pack;
    u_long *clut, *image;
    RECT rect;

    volume_inflate_file(35, (signed char *)tim);
    title_upload_tim_to_texture_page(tim, 13);
    volume_inflate_file(33, (signed char *)tim);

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
    initialize_regional_car_table((char *)g_title_regional_car_table_buffer, sizeof(g_title_regional_car_table_buffer));
#else
    title_read_asset_pack(g_title_font_pack, GT2_VOL_TITLE_PAGE29);
    title_upload_tim_to_texture_page(g_title_font_pack, 29);
    title_read_asset_pack(g_title_font_pack, 13);
    title_upload_tim_to_texture_page(g_title_font_pack, 30);
    initialize_regional_car_table((char *)g_title_regional_car_table_buffer, sizeof(g_title_regional_car_table_buffer));
#endif
}

#if !GT2_HAS_LOCALIZED_TITLE_FILES
void title_load_localized_textures(void)
{
    u_long *tim = g_title_font_pack;
    int index = *(unsigned char *)&g_game_state;

    title_read_asset_pack(tim, g_title_tpage14_tim_indices[index]);
    title_upload_tim_to_texture_page(tim, 14);
}
#else

void title_load_localized_textures(void)
{
    u_long *tim = g_title_font_pack;
    u_long *clut, *image;
    RECT rect;
    int index = *(unsigned char *)&g_game_state;

    title_read_asset_pack(tim, g_title_tpage14_tim_indices[index]);
    title_upload_tim_to_texture_page(tim, 14);
    volume_inflate_file(GT2_VOL_TITLE_PAGE12, (signed char *)tim);
    title_upload_tim_to_texture_page(tim, 12);
    volume_inflate_file(g_title_tpage6_tim_indices[index], (signed char *)tim);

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

void title_load_language_menu_textures(void)
{
    u_long *tim = g_title_font_pack;
    u_long *clut, *image;
    RECT rect;

    volume_inflate_file(GT2_VOL_TITLE_CLUT_IMAGE, (signed char *)tim);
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

    volume_inflate_file(GT2_VOL_TITLE_PAGE28, (signed char *)tim);
    title_upload_tim_to_texture_page(tim, 28);
}
#endif

void title_run_main_menu(int unused_entry_param)
{
    char task[544];
    int result;

    /* Run top-level BaseMenu loop and dispatch overlay switches into game modes. */
    title_initialize_textures_and_car_table();
    if (!((struct OverlayTransitionState *)&g_overlay_transition_state)->ready) {
        title_load_active_record();
#if GT2_LOCALE_EU
        title_load_language_menu_textures();
#endif
        ((struct OverlayTransitionState *)&g_overlay_transition_state)->ready = 1;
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
        short *p;
        title_apply_pad_level_calibrations(base);
        title_load_localized_textures();
        p = (short *)(base + 184);
        p[34] = 0;
        p[35] = 0;
    }
    switch (((struct OverlayTransitionState *)&g_overlay_transition_state)->flag) {
    case TITLE_TRANSITION_RESUME: goto resume;
    case TITLE_TRANSITION_MENU: break;
    case TITLE_TRANSITION_NEXT_CAR:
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
    switch (((struct OverlayTransitionState *)&g_overlay_transition_state)->choice) {
    case TITLE_MENU_CHOICE_START:
        ((struct OverlayTransitionState *)&g_overlay_transition_state)->mode = GT2_TITLE_START_MODE;
        ((struct OverlayTransitionState *)&g_overlay_transition_state)->flag = GT2_TITLE_START_FLAG;
        overlay_return(GT2_TITLE_START_OVERLAY);
        goto first;
    case TITLE_MENU_CHOICE_RESUME:
        ((struct OverlayTransitionState *)&g_overlay_transition_state)->mode = TITLE_TRANSITION_RESUME;
        ((struct OverlayTransitionState *)&g_overlay_transition_state)->flag = 2;
        goto resume;
    default:
    case TITLE_MENU_CHOICE_HOOK:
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
    case TITLE_MENU_CHOICE_SETUP:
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
    case TITLE_MENU_CHOICE_SELECTION:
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
    case TITLE_MENU_CHOICE_PAIR:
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
    case TITLE_MENU_CHOICE_CLASS: {
        int n, total;
        struct OverlayTransitionState *s = (struct OverlayTransitionState *)&g_overlay_transition_state;
#if GT2_DISC_ARCADE
        int cycle = s->cycle;
        s->mode = 0;
        s->flag = 0;
        if (++cycle >= 4)
            cycle = 0;
        s->cycle = cycle;
        if (!cycle)
            overlay_return(5);
        n = s->count;
#else
        n = s->count;
        s->mode = 0;
        s->flag = 0;
#endif
        total = title_load_read_selected_file(g_title_font_pack);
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
            ((struct OverlayTransitionState *)&g_overlay_transition_state)->mode = 0;
            ((struct OverlayTransitionState *)&g_overlay_transition_state)->flag = 0;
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

struct TitleTransitionFade {
    unsigned char pad_00[2];
    unsigned char flag;
    unsigned char pad_03[11];
    short count;
};

void title_load_next_car_and_switch_overlay(void)
{
    struct TitleTransitionFade *fade = (struct TitleTransitionFade *)g_overlay_transition_state;

    fade->flag = 0;
    fade->count++;
    g_license_test_table_directory = load_mode1_combined_table_directory(g_title_race_table_buffer, 0x30000);
    load_car_info_by_index(fade->count);
    GTMenuCreateRaceSetupFromEvent(1, 0, 0, 0, 0, 0, 0);
    overlay_switch_to_entry(0, race_session_overlay_entry, 1);
}

void title_apply_pad_level_calibrations(const unsigned char *settings)
{
    pad_level_calibrations[0] = ((const struct PadCalibrationSaveView *)settings)->port0;
    pad_level_calibrations[1] = ((const struct PadCalibrationSaveView *)settings)->port1;
}
