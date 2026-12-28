#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gt2_race_config.h"

#define RENDER_WORK __attribute__((section(".bss"), aligned(8)))

/* The language-dependent record copied by the arcade dispatcher. */
#if GT2_HAS_COMPACT_MENU_TEXT
#define ARCADE_TEXT_DST g_arcade_early_jp_text_record_buffer
#elif GT2_HAS_WIDE_MENU_TEXT
#define ARCADE_TEXT_DST g_arcade_us_text_record_buffer
#else
#define ARCADE_TEXT_DST g_arcade_text_record_buffer
#endif
RENDER_WORK unsigned char ARCADE_TEXT_DST[(GT2_ARCADE_RECORD_BYTES + 15) & ~15];

/* The racing screen reuses both allocations as its 0x2b000 OT pool. */
RENDER_WORK unsigned char g_arcade_table_dir_buffer[0xb000];
RENDER_WORK unsigned char g_arcade_movie_stream_buffer[0x20000];

/* GNU C++ emits a 12-byte common for each single-inheritance type.  These
 * declarations reserve the compiler-owned RTTI objects; the assembler labels
 * retain the ABI spellings without making them game-level aliases. */
struct ArcadeSingleInheritanceTypeInfo {
    const void *vtable;
    const char *name;
    const void *base;
};
RENDER_WORK struct ArcadeSingleInheritanceTypeInfo arcade_menu_type_info __asm__("__ti10ArcadeMenu");

struct ArcadeFontTable {
    char *data, *offsets;
    char count, index;
};
RENDER_WORK struct ArcadeFontTable g_arcade_ui_font_table;
RENDER_WORK unsigned char g_arcade_car_shadow_model_buffer[0x6000];
RENDER_WORK struct ArcadeFontTable g_arcade_caption_font_table;
RENDER_WORK struct ArcadeFontTable g_arcade_title_font_table;
RENDER_WORK struct ArcadeFontTable g_arcade_small_font_table;
struct ArcadeFlags {
    unsigned char phase;
    signed char active;
    unsigned char stopRequested;
    signed char playing;
    void *work;
    short index;
};
RENDER_WORK struct ArcadeFlags g_arcade_movie_player_state;

/* Racing primitive memory is also the menu's file loading buffer. */
#define RACING_PRIM_BYTES GT2_RACING_PRIM_BYTES
RENDER_WORK unsigned char g_arcade_racing_prim_buffer[RACING_PRIM_BYTES];
RENDER_WORK unsigned char g_arcade_menu_ot_pool_buffer[0x85e0];
RENDER_WORK unsigned char g_arcade_car_shadow_texture_buffer[0xb3a0];
RENDER_WORK unsigned char g_arcade_menu_prim_buffer[0x20000];
RENDER_WORK struct ArcadeSingleInheritanceTypeInfo arcade_racing_menu_type_info __asm__("__ti16ArcadeRacingMenu");
