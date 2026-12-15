#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gt2_race_config.h"
#include "gtmenu_lookup.h"
#include "panel_sprite.h"

void gtmenu_init_lookup_tables(void)
{
    int i;

    for (i = 0; i < 256; i++) {
        g_gtmenu_lookup_a[i] = 0;
        g_gtmenu_lookup_b[i] = 0;
    }
    for (i = 0; i < GTMENU_GLYPH_LOOKUP_A_ENTRY_COUNT; i++) {
        int key = g_gtmenu_table_a[i].key;
        if (key < 256) {
            g_gtmenu_lookup_a[key] = i;
        }
    }
    for (i = 0; i < 24; i++) {
        int key = g_gtmenu_table_b[i].key;
        if (key < 256) {
            g_gtmenu_lookup_b[key] = i;
        }
    }
}

static unsigned int gtmenu_lookup_glyph_a(unsigned int c)
{
    int low = 0, high = GTMENU_GLYPH_LOOKUP_A_ENTRY_COUNT;
    int i, mid;

    if (c < 256)
        return g_gtmenu_lookup_a[c];
    for (i = 0; i < 16; i++) {
        mid = (high + low) >> 1;
        if (g_gtmenu_table_a[mid].key == c)
            return mid;
        if (c < g_gtmenu_table_a[mid].key) {
            high = mid;
            if (low == mid)
                goto check;
        } else {
            if (low == mid)
                goto check;
            low = mid;
        }
    }
    return 0;
check:
    if (g_gtmenu_table_a[mid].key == c)
        return mid;
    return 0;
}

typedef struct {
    unsigned int xy;
    unsigned int uv_clut;
    unsigned int size;
} GtMenuGlyphSprite;
struct GlyphImage {
    unsigned uv, size;
    unsigned short page;
};
extern struct GlyphImage g_gtmenu_glyph_a[GTMENU_GLYPH_LOOKUP_A_ENTRY_COUNT];
unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern struct PanelSprite *ot_alloc_sprite(void *, unsigned);

int gtmenu_draw_garage_text_run(void *ot, int string, int x, int y, unsigned int color)
{
    int width = 0;
    unsigned short c;

    while ((c = *(const unsigned short *)string, string += 2, c != 0)) {
        int i;
        GtMenuGlyphSprite *sprite;
        GtMenuLookupEntry *e;
        i = gtmenu_lookup_glyph_a(c);
        sprite = (GtMenuGlyphSprite *)ot_alloc_sprite(ot, color);
        e = &g_gtmenu_table_a[i];

        sprite->xy = (x + (short)e->pad[0]) + ((y + (short)e->pad[1]) << 16);
        sprite->uv_clut = g_gtmenu_glyph_a[i].uv;
        sprite->size = g_gtmenu_glyph_a[i].size;
        gpu_alloc_draw_mode(ot, g_gtmenu_glyph_a[i].page | 0x40);
        x += (short)e->pad[2];
        width += (short)e->pad[2];
    }
    return width;
}

static int gtmenu_draw_wtext_right_a(void *ot, const unsigned short *text, int x, int y, unsigned int color)
{
    return gtmenu_draw_garage_text_run(ot, (int)text, x - gtmenu_measure_wtext(text), y, color);
}

int gtmenu_draw_buffer_text(void *ot, const char *string, int x, int y, unsigned int color)
{
    int width = 0;
    unsigned short c;

    while ((c = *string++) != 0) {
        int i;
        GtMenuGlyphSprite *sprite;
        GtMenuLookupEntry *e;
        i = gtmenu_lookup_glyph_a(c);
        sprite = (GtMenuGlyphSprite *)ot_alloc_sprite(ot, color);
        e = &g_gtmenu_table_a[i];

        sprite->xy = (x + (short)e->pad[0]) + ((y + (short)e->pad[1]) << 16);
        sprite->uv_clut = g_gtmenu_glyph_a[i].uv;
        sprite->size = g_gtmenu_glyph_a[i].size;
        gpu_alloc_draw_mode(ot, g_gtmenu_glyph_a[i].page | 0x40);
        x += (short)e->pad[2];
        width += (short)e->pad[2];
    }
    return width;
}

static int gtmenu_text_width_a(const char *);
static int gtmenu_draw_text_right_a(void *ot, const char *text, int x, int y, unsigned int color)
{
    return gtmenu_draw_buffer_text(ot, text, x - gtmenu_text_width_a(text), y, color);
}

int gtmenu_measure_wtext(const unsigned short *s)
{
    int width = 0;
    unsigned short c;

    while ((c = *s++) != 0) {
        width += (short)g_gtmenu_table_a[gtmenu_lookup_glyph_a(c)].pad[2];
    }
    return width;
}

/* Advance width of an 8-bit string in glyph set A (g_gtmenu_table_a). */
static int gtmenu_text_width_a(const char *s)
{
    int width = 0;
    unsigned short c;

    while ((c = *s++) != 0) {
        width += (short)g_gtmenu_table_a[gtmenu_lookup_glyph_a(c)].pad[2];
    }
    return width;
}

/* Texture image of each glyph of set B, parallel to g_gtmenu_table_b. */
#define GLYPH_B_CLUT GT2_GLYPH_CLUT
static struct GlyphImage g_gtmenu_glyph_b[24] = {
    { GLYPH_B_CLUT, 1048589, 10 },
    { GLYPH_B_CLUT + 0xe, 65546, 10 },
    { GLYPH_B_CLUT + 0x10018, 655366, 10 },
    { GLYPH_B_CLUT + 0x1001e, 458759, 10 },
    { GLYPH_B_CLUT + 0x10026, 1638410, 10 },
    { GLYPH_B_CLUT + 0x10030, 1638415, 10 },
    { GLYPH_B_CLUT + 0x10040, 1638410, 10 },
    { GLYPH_B_CLUT + 0x1004a, 1638414, 10 },
    { GLYPH_B_CLUT + 0x10058, 1638414, 10 },
    { GLYPH_B_CLUT + 0x10066, 1638415, 10 },
    { GLYPH_B_CLUT + 0x10076, 1638415, 10 },
    { GLYPH_B_CLUT + 0x10086, 1638415, 10 },
    { GLYPH_B_CLUT + 0x10096, 1638415, 10 },
    { GLYPH_B_CLUT + 0x100a6, 1638414, 10 },
    { GLYPH_B_CLUT + 0x100b4, 1638415, 10 },
    { GLYPH_B_CLUT + 0x100c4, 1245199, 10 },
    { GLYPH_B_CLUT + 0x100d4, 1572881, 10 },
    { GLYPH_B_CLUT + 0x100e6, 1638415, 10 },
    { GLYPH_B_CLUT + 0x10a0e, 1638416, 10 },
    { GLYPH_B_CLUT + 0x118c4, 1245205, 10 },
    { GLYPH_B_CLUT + 0x1191e, 1507343, 10 },
    { GLYPH_B_CLUT + 0x1192e, 1245199, 10 },
    { GLYPH_B_CLUT + 0x1193e, 1245201, 10 },
    { GLYPH_B_CLUT + 0x11950, 524305, 10 },
};
struct GlyphImage g_gtmenu_glyph_a[GTMENU_GLYPH_LOOKUP_A_ENTRY_COUNT] = {
/* Set A follows the key order below. Atlas packing changes the UVs,
 * but all shared glyphs except the hyphen retain their dimensions. */
    { GT2_GLYPH_CLUT + 0x021000, 1048589U, 10 },
    { GT2_GLYPH_CLUT + 0x031962, 983054U, 10 },
    { GT2_GLYPH_CLUT + 0x00000e, 65546U, 10 },
    { GT2_GLYPH_CLUT + 0x4000f6, 851976U, 10 },
#if GT2_HAS_AMPERSAND_AND_PLUS
    { GT2_GLYPH_CLUT + 0x400df6, 851977U, 10 },
#endif
    { GT2_GLYPH_CLUT + 0x40010e, 458756U, 10 },
    { GT2_GLYPH_CLUT + 0x40071e, 1048582U, 10 },
    { GT2_GLYPH_A_UV(0x400df6, 0x4018da), 1048582U, 10 },
#if GT2_HAS_AMPERSAND_AND_PLUS
    { GT2_GLYPH_CLUT + 0x401970, 786443U, 10 },
#endif
    { GT2_GLYPH_CLUT + 0x400112, 458756U, 10 },
    { GT2_GLYPH_CLUT + 0x4013c4, GT2_GLYPH_HYPHEN_SIZE, 10 },
    { GT2_GLYPH_A_UV(0x400dfc, 0x4018e0), 393220U, 10 },
    { GT2_GLYPH_A_UV(0x4018da, 0x40197c), 917510U, 10 },
    { GT2_GLYPH_A_UV(0x401970, 0x401982), 1048587U, 10 },
    { GT2_GLYPH_A_UV(0x40197c, 0x40198e), 983047U, 10 },
    { GT2_GLYPH_A_UV(0x401984, 0x401996), 1048587U, 10 },
    { GT2_GLYPH_A_UV(0x401990, 0x4019a2), 1048587U, 10 },
    { GT2_GLYPH_A_UV(0x40199c, 0x4019ae), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x4019a8, 0x4019e4), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x4019b4, 0x401af0), 1048587U, 10 },
    { GT2_GLYPH_A_UV(0x4019e0, 0x402000), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x401dec, 0x402150), 1048587U, 10 },
    { GT2_GLYPH_A_UV(0x402000, 0x40230c), 1048587U, 10 },
    { GT2_GLYPH_A_UV(0x4013fc, 0x4019ba), 851972U, 10 },
    { GT2_GLYPH_A_UV(0x402150, 0x402770), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x40230c, 0x40285c), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x40285e, 0x4028ae), 1048588U, 10 },
    { GT2_GLYPH_A_UV(0x40289c, 0x4028da), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x4028a8, 0x40297e), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x4028da, 0x4026ba), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x40296a, 0x40298a), 1048588U, 10 },
    { GT2_GLYPH_A_UV(0x402976, 0x402996), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x4020f8, 0x402318), 983045U, 10 },
    { GT2_GLYPH_A_UV(0x402982, 0x4029a2), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x40298e, 0x402ae6), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x4029b4, 0x402af2), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x402bbe, 0x402bc4), 983054U, 10 },
    { GT2_GLYPH_A_UV(0x402bcc, 0x402c2e), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x402c2e, 0x402c3a), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x402c3c, 0x402f00), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x402de4, 0x40301e), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x402ff2, 0x403148), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x403000, 0x40330c), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x403018, 0x403668), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x403048, 0x403754), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x40320c, 0x4037d2), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x40379a, 0x403874), 983055U, 10 },
    { GT2_GLYPH_A_UV(0x4037d8, 0x403896), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x403854, 0x4038a2), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x403876, 0x4038ae), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x403024, 0x4035ba), 786442U, 10 },
    { GT2_GLYPH_A_UV(0x4037aa, 0x403984), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x403860, 0x4039de), 786442U, 10 },
    { GT2_GLYPH_A_UV(0x403882, 0x4039e8), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x40388c, 0x4039f2), 786442U, 10 },
    { GT2_GLYPH_A_UV(0x4038b4, 0x403760), 983048U, 10 },
    { GT2_GLYPH_A_UV(0x40396a, 0x403ac4), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x403abc, 0x403b2c), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x4019c0, 0x401afc), 983044U, 10 },
    { GT2_GLYPH_A_UV(0x403ac6, 0x403218), 1114118U, 10 },
    { GT2_GLYPH_A_UV(0x403acc, 0x403c36), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x403896, 0x4029fc), 983044U, 10 },
    { GT2_GLYPH_A_UV(0x403c24, 0x40401e), 786445U, 10 },
    { GT2_GLYPH_A_UV(0x403b3c, 0x403e00), 786442U, 10 },
    { GT2_GLYPH_A_UV(0x403c32, 0x404040), 786442U, 10 },
    { GT2_GLYPH_A_UV(0x403de4, 0x40404a), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x403eee, 0x4041ba), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x403ef8, 0x402868), 786440U, 10 },
    { GT2_GLYPH_A_UV(0x403f00, 0x40420a), 786442U, 10 },
    { GT2_GLYPH_A_UV(0x403f18, 0x404314), 917513U, 10 },
    { GT2_GLYPH_A_UV(0x403f46, 0x404568), 786442U, 10 },
    { GT2_GLYPH_A_UV(0x40410a, 0x4045f2), 786443U, 10 },
    { GT2_GLYPH_A_UV(0x40469a, 0x404654), 786446U, 10 },
    { GT2_GLYPH_A_UV(0x4046a8, 0x4046d0), 786443U, 10 },
    { GT2_GLYPH_A_UV(0x4046d6, 0x4046dc), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x404460, 0x404772), 786442U, 10 },
    { GT2_GLYPH_A_UV(0x403054, 0x40478e), 393226U, 10 },
    { GT2_GLYPH_A_UV(0x404750, 0x404798), 1048588U, 10 },
    { GT2_GLYPH_A_UV(0x404776, 0x4047a4), 1114124U, 10 },
    { GT2_GLYPH_A_UV(0x404782, 0x40487c), 1048592U, 10 },
    { GT2_GLYPH_A_UV(0x40473c, 0x4047b0), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x404822, 0x404b2c), 786445U, 10 },
    { GT2_GLYPH_A_UV(0x404830, 0x4049c4), 1114124U, 10 },
    { GT2_GLYPH_A_UV(0x4049b4, 0x404c1e), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x404bc2, 0x404c3a), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x404d00, 0x404e00), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x404d0e, 0x40510e), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x404de2, 0x405162), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x404df0, 0x4051e8), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x40505c, 0x405248), 983054U, 10 },
    { GT2_GLYPH_A_UV(0x40486a, 0x404d8c), 1245196U, 10 },
    { GT2_GLYPH_A_UV(0x405292, 0x405256), 1114123U, 10 },
    { GT2_GLYPH_A_UV(0x40529e, 0x4052d0), 1114123U, 10 },
    { GT2_GLYPH_A_UV(0x40541c, 0x405370), 1114123U, 10 },
    { GT2_GLYPH_A_UV(0x4055d0, 0x4055dc), 1114123U, 10 },
    { GT2_GLYPH_A_UV(0x404b46, 0x4050ba), 1114118U, 10 },
    { GT2_GLYPH_A_UV(0x4052aa, 0x4051f6), 1114117U, 10 },
    { GT2_GLYPH_A_UV(0x405428, 0x4056b0), 1114119U, 10 },
    { GT2_GLYPH_A_UV(0x4055dc, 0x40572c), 1114118U, 10 },
    { GT2_GLYPH_A_UV(0x40574c, 0x40587c), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x405782, 0x405798), 1114124U, 10 },
    { GT2_GLYPH_A_UV(0x405930, 0x405ac0), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x405ab0, 0x405d1c), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x405b6a, 0x405d32), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x405c3e, 0x405f00), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x405cbe, 0x40608a), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x405e00, 0x4058a4), 786443U, 10 },
    { GT2_GLYPH_A_UV(0x405e0c, 0x406140), 983054U, 10 },
    { GT2_GLYPH_A_UV(0x405ee2, 0x40620e), 1114124U, 10 },
    { GT2_GLYPH_A_UV(0x405eee, 0x406262), 1114124U, 10 },
    { GT2_GLYPH_A_UV(0x405f5a, 0x4062e8), 1114124U, 10 },
    { GT2_GLYPH_A_UV(0x40638e, 0x4062f4), 1114124U, 10 },
    { GT2_GLYPH_A_UV(0x40639a, 0x40634e), 1114124U, 10 },
    { GT2_GLYPH_A_UV(0x405878, 0x4063ce), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x4063a6, 0x40646e), 1114121U, 10 },
    { GT2_GLYPH_A_UV(0x40651a, 0x4064a4), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x406524, 0x4066d8), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x40664c, 0x406778), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x4066cc, 0x4067ae), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x4066d6, 0x406898), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x406778, 0x406bb8), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x406a2e, 0x406e1a), 786446U, 10 },
    { GT2_GLYPH_A_UV(0x406882, 0x406bc2), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x406a00, 0x406e28), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x406bb0, 0x406e34), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x406c66, 0x407000), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x406d0c, 0x407040), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x405efa, 0x40635a), 983046U, 10 },
    { GT2_GLYPH_A_UV(0x406c72, 0x4066e2), 983045U, 10 },
    { GT2_GLYPH_A_UV(0x406d3c, 0x406782), 983047U, 10 },
    { GT2_GLYPH_A_UV(0x406d44, 0x40718a), 983046U, 10 },
    { GT2_GLYPH_A_UV(0x406dbc, 0x4072cc), 1048586U, 10 },
    { GT2_GLYPH_A_UV(0x406fe0, 0x40730c), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x406fea, 0x40735a), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x406ff4, 0x407364), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x407056, 0x4073a2), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x407418, 0x4073e8), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x407422, 0x4073f2), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x40748c, 0x40744c), 917516U, 10 },
    { GT2_GLYPH_A_UV(0x407498, 0x4075d6), 786443U, 10 },
    { GT2_GLYPH_A_UV(0x4074a4, 0x40756e), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x40754a, 0x407678), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x4075c6, 0x4076ac), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x4075d0, 0x407790), 983050U, 10 },
    { GT2_GLYPH_A_UV(0x40762c, 0x407a16), 1179659U, 10 },
    { GT2_GLYPH_A_UV(0x407678, 0x407ab6), 1114122U, 10 },
    { GT2_GLYPH_A_UV(0x407900, 0x407ac0), 1179659U, 10 },
    { GT2_GLYPH_CLUT + 0x00000e, 65546U, 10 },
    { GT2_GLYPH_A_UV(0x407aae, 0x407d22), 1048588U, 10 },
    { GT2_GLYPH_A_UV(0x407b60, 0x407d2e), 1048587U, 10 },
    { GT2_GLYPH_A_UV(0x407b6c, 0x407f00), 851979U, 10 },
    { GT2_GLYPH_A_UV(0x407c38, 0x407f3a), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x407c0c, 0x408082), 851979U, 10 },
    { GT2_GLYPH_A_UV(0x407eda, 0x4081d6), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x407782, 0x40820c), 851978U, 10 },
    { GT2_GLYPH_A_UV(0x407dba, 0x408248), 1048588U, 10 },
    { GT2_GLYPH_A_UV(0x407ee8, 0x408254), 720907U, 10 },
    { GT2_GLYPH_A_UV(0x40828c, 0x408260), 917517U, 10 },
    { GT2_GLYPH_A_UV(0x407ef4, 0x40829a), 851979U, 10 },
    { GT2_GLYPH_A_UV(0x408318, 0x4082e4), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40839a, 0x4082f2), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x408446, 0x40856e), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x4084c6, 0x4085a6), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x408778, 0x408cb4), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x408826, 0x408cc2), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x408aa8, 0x408d16), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x408b00, 0x408d24), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x408b34, 0x408d7c), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x407f54, 0x40868e), 917516U, 10 },
    { GT2_GLYPH_A_UV(0x408b60, 0x408e32), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x408be8, 0x408f00), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x408db6, 0x409054), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x408ed4, 0x4091d0), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x409086, 0x409240), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40930e, 0x4092de), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x409394, 0x4092ec), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x409442, 0x40948a), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x409450, 0x409498), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x4094c4, 0x409062), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x40976e, 0x40956e), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40981c, 0x4095a6), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x409a5e, 0x409cb4), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x409aa2, 0x409cc2), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x409b00, 0x409d0e), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x409b2a, 0x409d1c), 851979U, 10 },
    { GT2_GLYPH_A_UV(0x409be2, 0x409d28), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x409bf0, 0x409d7c), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x409db0, 0x409f00), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x409dd0, 0x40a04e), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x408bf6, 0x409d36), 1048586U, 10 },
    { GT2_GLYPH_A_UV(0x40977c, 0x409f62), 1048586U, 10 },
    { GT2_GLYPH_A_UV(0x40a086, 0x40a0d0), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40a20e, 0x40a1de), 786445U, 10 },
    { GT2_GLYPH_A_UV(0x409b36, 0x40a240), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x40a394, 0x40a2ec), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40a3be, 0x40a48a), 1048588U, 10 },
    { GT2_GLYPH_A_UV(0x40a442, 0x40a496), 983054U, 10 },
    { GT2_GLYPH_A_UV(0x40a450, 0x40a56c), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40a76c, 0x40a5a4), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40a77a, 0x40aa1c), 983051U, 10 },
    { GT2_GLYPH_A_UV(0x40a81c, 0x40ac28), 1048588U, 10 },
    { GT2_GLYPH_A_UV(0x40a828, 0x40acb2), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40aa36, 0x40acc0), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x40aa5e, 0x40ad0e), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40aaa2, 0x40ad7a), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x40aade, 0x40adde), 851982U, 10 },
    { GT2_GLYPH_A_UV(0x40ab00, 0x40ae00), 983054U, 10 },
    { GT2_GLYPH_A_UV(0x40abec, 0x40af5c), 983054U, 10 },
    { GT2_GLYPH_A_UV(0x40acb0, 0x40b04c), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40adca, 0x40b0cc), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40ae0e, 0x40b134), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40b086, 0x40b2ec), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x40b342, 0x40b396), 1048588U, 10 },
    { GT2_GLYPH_A_UV(0x40b394, 0x40b488), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40b44e, 0x40b56a), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40b76c, 0x40b5a2), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x40b3be, 0x40b91c), 917515U, 10 },
    { GT2_GLYPH_A_UV(0x40b7d8, 0x40bada), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40b67a, 0x40bbc0), 720907U, 10 },
    { GT2_GLYPH_A_UV(0x40b81c, 0x40bcb0), 917517U, 10 },
    { GT2_GLYPH_A_UV(0x40886e, 0x40b142), 786442U, 10 },
    { GT2_GLYPH_A_UV(0x40b82a, 0x40bc28), 917515U, 10 },
    { GT2_GLYPH_A_UV(0x40b936, 0x40bd00), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x40ba00, 0x40bd0c), 1048586U, 10 },
    { GT2_GLYPH_A_UV(0x40ba5c, 0x40be5a), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40bae6, 0x40be78), 1048588U, 10 },
    { GT2_GLYPH_A_UV(0x40baf2, 0x40c042), 917516U, 10 },
    { GT2_GLYPH_A_UV(0x40bba2, 0x40c04e), 720906U, 10 },
    { GT2_GLYPH_A_UV(0x40bcac, 0x40c0cc), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x40bdca, 0x40c134), 983052U, 10 },
    { GT2_GLYPH_A_UV(0x40be0a, 0x40c1e8), 983053U, 10 },
    { GT2_GLYPH_A_UV(0x40bf86, 0x40c484), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40c17a, 0x40c396), 851979U, 10 },
    { GT2_GLYPH_A_UV(0x40c1b8, 0x40c4a2), 851979U, 10 },
    { GT2_GLYPH_A_UV(0x408d54, 0x408f9a), 262155U, 10 },
    { GT2_GLYPH_A_UV(0x40c394, 0x40c568), 1114126U, 10 },
    { GT2_GLYPH_A_UV(0x40c442, 0x40c6be), 1114125U, 10 },
    { GT2_GLYPH_A_UV(0x40c618, 0x40c716), 1114126U, 10 },
    { GT2_GLYPH_A_UV(0x40c626, 0x40ca24), 1114126U, 10 },
    { GT2_GLYPH_A_UV(0x40c66a, 0x40caae), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40c7d6, 0x40cad8), 1114126U, 10 },
    { GT2_GLYPH_A_UV(0x40c834, 0x40cd00), 1114126U, 10 },
    { GT2_GLYPH_A_UV(0x40c8f2, 0x40ce40), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40ca50, 0x40ce4e), 1179662U, 10 },
    { GT2_GLYPH_A_UV(0x40cae4, 0x40ce76), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40cba2, 0x40d032), 1179662U, 10 },
    { GT2_GLYPH_A_UV(0x40ccc4, 0x40d092), 1114126U, 10 },
    { GT2_GLYPH_A_UV(0x40cd00, 0x40d0e6), 1179662U, 10 },
    { GT2_GLYPH_A_UV(0x40ce78, 0x40d1a0), 1179662U, 10 },
    { GT2_GLYPH_A_UV(0x40ca5e, 0x40ce5c), 1048588U, 10 },
    { GT2_GLYPH_A_UV(0x40ceb0, 0x40d484), 1114126U, 10 },
    { GT2_GLYPH_A_UV(0x40cf86, 0x40d668), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40d494, 0x40d7bc), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40d542, 0x40d7ca), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40d66a, 0x40d0f4), 1114124U, 10 },
    { GT2_GLYPH_A_UV(0x40d70e, 0x40d80e), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40d71c, 0x40daae), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40d8d2, 0x40db1c), 1179662U, 10 },
    { GT2_GLYPH_A_UV(0x40d8f2, 0x40dbd8), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40d92a, 0x40de00), 1179662U, 10 },
    { GT2_GLYPH_A_UV(0x40dae0, 0x40de40), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40dc50, 0x40de76), 1114126U, 10 },
    { GT2_GLYPH_A_UV(0x40dda2, 0x40e04e), 1048590U, 10 },
    { GT2_GLYPH_A_UV(0x40ddbe, 0x40e192), 1114126U, 10 },
    { GT2_GLYPH_A_UV(0x40df00, 0x40e22a), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40df86, 0x40e2e6), 1048589U, 10 },
    { GT2_GLYPH_A_UV(0x40dfb0, 0x40e3a0), 1179662U, 10 },
};
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

/* Draw a 16-bit string in glyph set B at (x, y); returns its advance width. */
static int gtmenu_draw_wtext_b(void *ot, const unsigned short *text, int x, int y, unsigned int color)
{
    int width = 0;
    unsigned short c;

    while ((c = *text++) != 0) {
        int i = g_gtmenu_lookup_b[c & 0xff];
        struct PanelSprite *sprite = ot_alloc_sprite(ot, color);
        GtMenuLookupEntry *e = &g_gtmenu_table_b[i];

        sprite->xy = (x + (short)e->pad[0]) + ((y + (short)e->pad[1]) << 16);
        sprite->uv = g_gtmenu_glyph_b[i].uv;
        sprite->size = g_gtmenu_glyph_b[i].size;
        gpu_alloc_draw_mode(ot, g_gtmenu_glyph_b[i].page | 0x40);
        x += (short)e->pad[2];
        width += (short)e->pad[2];
    }
    return width;
}

static int gtmenu_wtext_width_b(const unsigned short *);

static int gtmenu_draw_wtext_right_b(void *ot, const unsigned short *text, int x, int y, unsigned int color)
{
    return gtmenu_draw_wtext_b(ot, text, x - gtmenu_wtext_width_b(text), y, color);
}

/* Draw an 8-bit string in glyph set B at (x, y); returns its advance width. */
static int gtmenu_draw_text_b(void *ot, const char *text, int x, int y, unsigned int color)
{
    int width = 0;
    unsigned short c;

    while ((c = *text++) != 0) {
        int i = g_gtmenu_lookup_b[c & 0xff];
        struct PanelSprite *sprite = ot_alloc_sprite(ot, color);
        GtMenuLookupEntry *e = &g_gtmenu_table_b[i];

        sprite->xy = (x + (short)e->pad[0]) + ((y + (short)e->pad[1]) << 16);
        sprite->uv = g_gtmenu_glyph_b[i].uv;
        sprite->size = g_gtmenu_glyph_b[i].size;
        gpu_alloc_draw_mode(ot, g_gtmenu_glyph_b[i].page | 0x40);
        x += (short)e->pad[2];
        width += (short)e->pad[2];
    }
    return width;
}

static int gtmenu_text_width_b(const char *);

static int gtmenu_draw_text_right_b(void *ot, const char *text, int x, int y, unsigned int color)
{
    return gtmenu_draw_text_b(ot, text, x - gtmenu_text_width_b(text), y, color);
}

static int gtmenu_wtext_width_b(const unsigned short *s)
{
    int width = 0;
    unsigned short c;

    while ((c = *s++) != 0) {
        int i = g_gtmenu_lookup_b[c & 0xff];
        width += (short)g_gtmenu_table_b[i].pad[2];
    }
    return width;
}

static int gtmenu_text_width_b(const char *s)
{
    int width = 0;
    unsigned short c;

    while ((c = *s++) != 0) {
        int i = g_gtmenu_lookup_b[c & 0xff];
        width += (short)g_gtmenu_table_b[i].pad[2];
    }
    return width;
}

static int gtmenu_draw_wtext_b(void *, const unsigned short *, int, int, unsigned int);

int gtmenu_draw_wtext_left(void *context, int text, int x, int y, unsigned int color, int alternate)
{
    if (!alternate)
        return gtmenu_draw_garage_text_run(context, text, x, y, color);
    return gtmenu_draw_wtext_b(context, (const unsigned short *)text, x, y, color);
}

static int gtmenu_draw_wtext_right_a(void *, const unsigned short *, int, int, unsigned int);
static int gtmenu_draw_wtext_right_b(void *, const unsigned short *, int, int, unsigned int);

int gtmenu_draw_wtext_right(void *context, const unsigned short *text, int x, int y, unsigned int color, int alternate)
{
    if (!alternate)
        return gtmenu_draw_wtext_right_a(context, text, x, y, color);
    return gtmenu_draw_wtext_right_b(context, text, x, y, color);
}

static int gtmenu_draw_text_b(void *, const char *, int, int, unsigned int);

int gtmenu_draw_text_left(void *context, const char *text, int x, int y, unsigned int color, int alternate)
{
    if (!alternate)
        return gtmenu_draw_buffer_text(context, text, x, y, color);
    return gtmenu_draw_text_b(context, text, x, y, color);
}

static int gtmenu_draw_text_right_a(void *, const char *, int, int, unsigned int);
static int gtmenu_draw_text_right_b(void *, const char *, int, int, unsigned int);

int gtmenu_draw_text_right(void *context, const char *text, int x, int y, unsigned int color, int alternate)
{
    if (!alternate)
        return gtmenu_draw_text_right_a(context, text, x, y, color);
    return gtmenu_draw_text_right_b(context, text, x, y, color);
}

GtMenuLookupEntry g_gtmenu_table_b[24] = {
    { 0x0000, { 0x0000, 0xffe4, 0x000e } },
    { 0x0020, { 0x0000, 0xffe4, 0x000a } },
    { 0x002c, { 0x0000, 0xfff7, 0x0006 } },
    { 0x002e, { 0x0000, 0xfff6, 0x0007 } },
    { 0x002f, { 0x0000, 0xffe4, 0x000a } },
    { 0x0030, { 0xffff, 0xffe4, 0x000e } },
    { 0x0031, { 0x0002, 0xffe4, 0x000e } },
    { 0x0032, { 0x0000, 0xffe4, 0x000e } },
    { 0x0033, { 0x0000, 0xffe4, 0x000e } },
    { 0x0034, { 0xffff, 0xffe4, 0x000e } },
    { 0x0035, { 0xffff, 0xffe4, 0x000e } },
    { 0x0036, { 0xffff, 0xffe4, 0x000e } },
    { 0x0037, { 0xffff, 0xffe4, 0x000e } },
    { 0x0038, { 0x0000, 0xffe4, 0x000e } },
    { 0x0039, { 0xffff, 0xffe4, 0x000e } },
    { 0x0063, { 0x0000, 0xffea, 0x000f } },
    { 0x0067, { 0x0000, 0xffe9, 0x0011 } },
    { 0x0068, { 0x0000, 0xffe4, 0x000f } },
    { 0x006b, { 0x0000, 0xffe4, 0x0010 } },
    { 0x006d, { 0x0000, 0xffea, 0x0015 } },
    { 0x0070, { 0x0000, 0xffea, 0x000f } },
    { 0x0073, { 0x0000, 0xffea, 0x000f } },
    { 0x0076, { 0x0000, 0xffea, 0x0011 } },
    { 0x007e, { 0x0000, 0xffef, 0x0011 } },
};
GtMenuLookupEntry g_gtmenu_table_a[GTMENU_GLYPH_LOOKUP_A_ENTRY_COUNT] = {
    { 0, { 0, 65522, 12 } },
    { 1, { 0, 65524, 12 } },
    { 32, { 0, 65508, 10 } },
    { 35, { 1, 65525, 12 } },
#if GT2_HAS_AMPERSAND_AND_PLUS
    { 38, { 0, 65525, 9 } },
#endif
    { 39, { 0, 65524, 4 } },
    { 40, { 0, 65523, 6 } },
    { 41, { 0, 65523, 6 } },
#if GT2_HAS_AMPERSAND_AND_PLUS
    { 43, { 0, 65526, 11 } },
#endif
    { 44, { 0, 65533, 4 } },
    { 45, { 0, 65530, GT2_GLYPH_HYPHEN_ADVANCE } },
    { 46, { 0, 65533, 4 } },
    { 47, { 0, 65524, 6 } },
    { 48, { 65535, 65523, 10 } },
    { 49, { 2, 65524, 10 } },
    { 50, { 65535, 65523, 10 } },
    { 51, { 65535, 65523, 10 } },
    { 52, { 65535, 65524, 10 } },
    { 53, { 65535, 65524, 10 } },
    { 54, { 65535, 65523, 10 } },
    { 55, { 65535, 65524, 10 } },
    { 56, { 65535, 65523, 10 } },
    { 57, { 65535, 65523, 10 } },
    { 58, { 0, 65526, 4 } },
    { 65, { 0, 65524, 13 } },
    { 66, { 0, 65524, 12 } },
    { 67, { 0, 65523, 12 } },
    { 68, { 0, 65524, 12 } },
    { 69, { 0, 65524, 11 } },
    { 70, { 0, 65524, 10 } },
    { 71, { 0, 65523, 12 } },
    { 72, { 0, 65524, 12 } },
    { 73, { 0, 65524, 5 } },
    { 74, { 0, 65524, 11 } },
    { 75, { 0, 65524, 12 } },
    { 76, { 0, 65524, 10 } },
    { 77, { 0, 65524, 14 } },
    { 78, { 0, 65524, 12 } },
    { 79, { 0, 65523, 13 } },
    { 80, { 0, 65524, 12 } },
    { 81, { 0, 65524, 13 } },
    { 82, { 0, 65524, 12 } },
    { 83, { 0, 65524, 12 } },
    { 84, { 0, 65524, 12 } },
    { 85, { 0, 65524, 12 } },
    { 86, { 0, 65524, 12 } },
    { 87, { 0, 65524, 15 } },
    { 88, { 0, 65524, 12 } },
    { 89, { 0, 65524, 12 } },
    { 90, { 0, 65524, 12 } },
    { 97, { 0, 65527, 10 } },
    { 98, { 0, 65524, 10 } },
    { 99, { 0, 65527, 10 } },
    { 100, { 0, 65524, 10 } },
    { 101, { 0, 65527, 10 } },
    { 102, { 0, 65524, 8 } },
    { 103, { 0, 65526, 11 } },
    { 104, { 0, 65524, 10 } },
    { 105, { 0, 65524, 4 } },
    { 106, { 0, 65524, 6 } },
    { 107, { 0, 65524, 10 } },
    { 108, { 0, 65524, 4 } },
    { 109, { 0, 65527, 13 } },
    { 110, { 0, 65527, 10 } },
    { 111, { 0, 65527, 10 } },
    { 112, { 0, 65527, 10 } },
    { 113, { 0, 65527, 10 } },
    { 114, { 0, 65527, 8 } },
    { 115, { 0, 65527, 10 } },
    { 116, { 0, 65525, 9 } },
    { 117, { 0, 65527, 10 } },
    { 118, { 0, 65527, 11 } },
    { 119, { 0, 65527, 14 } },
    { 120, { 0, 65527, 11 } },
    { 121, { 0, 65527, 11 } },
    { 122, { 0, 65527, 10 } },
    { 126, { 0, 65528, 10 } },
    { 127, { 0, 65523, 12 } },
    { 138, { 0, 65522, 12 } },
    { 140, { 0, 65523, 16 } },
    { 154, { 0, 65524, 10 } },
    { 156, { 0, 65527, 13 } },
    { 159, { 0, 65522, 12 } },
    { 192, { 0, 65522, 13 } },
    { 193, { 0, 65522, 13 } },
    { 194, { 0, 65522, 13 } },
    { 195, { 0, 65522, 13 } },
    { 196, { 0, 65522, 13 } },
    { 197, { 0, 65522, 13 } },
    { 198, { 0, 65524, 14 } },
    { 199, { 0, 65523, 12 } },
    { 200, { 0, 65522, 11 } },
    { 201, { 0, 65522, 11 } },
    { 202, { 0, 65522, 11 } },
    { 203, { 0, 65522, 11 } },
    { 204, { 0, 65522, 6 } },
    { 205, { 0, 65522, 5 } },
    { 206, { 0, 65522, 7 } },
    { 207, { 0, 65522, 6 } },
    { 208, { 0, 65524, 13 } },
    { 209, { 0, 65522, 12 } },
    { 210, { 0, 65522, 13 } },
    { 211, { 0, 65522, 13 } },
    { 212, { 0, 65522, 13 } },
    { 213, { 0, 65522, 13 } },
    { 214, { 0, 65522, 13 } },
    { 215, { 0, 65527, 11 } },
    { 216, { 0, 65524, 14 } },
    { 217, { 0, 65522, 12 } },
    { 218, { 0, 65522, 12 } },
    { 219, { 0, 65522, 12 } },
    { 220, { 0, 65522, 12 } },
    { 221, { 0, 65522, 12 } },
    { 222, { 0, 65524, 10 } },
    { 223, { 0, 65524, 9 } },
    { 224, { 0, 65524, 10 } },
    { 225, { 0, 65524, 10 } },
    { 226, { 0, 65524, 10 } },
    { 227, { 0, 65524, 10 } },
    { 228, { 0, 65524, 10 } },
    { 229, { 0, 65524, 10 } },
    { 230, { 0, 65527, 14 } },
    { 231, { 0, 65527, 10 } },
    { 232, { 0, 65524, 11 } },
    { 233, { 0, 65524, 11 } },
    { 234, { 0, 65524, 11 } },
    { 235, { 0, 65524, 11 } },
    { 236, { 0, 65524, 6 } },
    { 237, { 0, 65524, 5 } },
    { 238, { 0, 65524, 7 } },
    { 239, { 0, 65524, 6 } },
    { 240, { 0, 65523, 10 } },
    { 241, { 0, 65524, 10 } },
    { 242, { 0, 65524, 10 } },
    { 243, { 0, 65524, 10 } },
    { 244, { 0, 65524, 10 } },
    { 245, { 0, 65524, 10 } },
    { 246, { 0, 65524, 10 } },
    { 247, { 0, 65525, 12 } },
    { 248, { 0, 65527, 11 } },
    { 249, { 0, 65524, 10 } },
    { 250, { 0, 65524, 10 } },
    { 251, { 0, 65524, 10 } },
    { 252, { 0, 65524, 10 } },
    { 253, { 0, 65524, 11 } },
    { 254, { 0, 65525, 10 } },
    { 255, { 0, 65524, 11 } },
    { 32, { 0, 65508, 10 } },
    { 12393, { 1, 65523, 12 } },
    { 12426, { 0, 65523, 12 } },
    { 12449, { 1, 65527, 12 } },
    { 12450, { 0, 65525, 12 } },
    { 12451, { 1, 65527, 12 } },
    { 12452, { 0, 65524, 12 } },
    { 12453, { 1, 65527, 12 } },
    { 12454, { 0, 65524, 12 } },
    { 12455, { 1, 65528, 12 } },
    { 12456, { 0, 65525, 12 } },
    { 12457, { 1, 65527, 12 } },
    { 12458, { 0, 65524, 12 } },
    { 12459, { 0, 65524, 12 } },
    { 12460, { 0, 65524, 12 } },
    { 12461, { 0, 65524, 12 } },
    { 12462, { 0, 65524, 12 } },
    { 12463, { 0, 65524, 12 } },
    { 12464, { 0, 65524, 12 } },
    { 12465, { 0, 65524, 12 } },
    { 12466, { 0, 65524, 12 } },
    { 12467, { 0, 65525, 12 } },
    { 12468, { 0, 65524, 12 } },
    { 12469, { 0, 65524, 12 } },
    { 12470, { 0, 65524, 12 } },
    { 12471, { 0, 65525, 12 } },
    { 12472, { 0, 65524, 12 } },
    { 12473, { 0, 65525, 12 } },
    { 12474, { 0, 65524, 12 } },
    { 12475, { 0, 65524, 12 } },
    { 12476, { 0, 65524, 12 } },
    { 12477, { 0, 65525, 12 } },
    { 12478, { 0, 65524, 12 } },
    { 12479, { 0, 65524, 12 } },
    { 12480, { 0, 65524, 12 } },
    { 12481, { 0, 65524, 12 } },
    { 12482, { 0, 65524, 12 } },
    { 12483, { 1, 65527, 12 } },
    { 12484, { 0, 65525, 12 } },
    { 12485, { 0, 65524, 12 } },
    { 12486, { 0, 65525, 12 } },
    { 12487, { 0, 65524, 12 } },
    { 12488, { 1, 65524, 12 } },
    { 12489, { 1, 65524, 12 } },
    { 12490, { 0, 65524, 12 } },
    { 12491, { 0, 65526, 12 } },
    { 12492, { 0, 65525, 12 } },
    { 12493, { 0, 65524, 12 } },
    { 12494, { 0, 65524, 12 } },
    { 12495, { 0, 65525, 12 } },
    { 12496, { 0, 65524, 12 } },
    { 12497, { 0, 65524, 12 } },
    { 12498, { 0, 65525, 12 } },
    { 12499, { 0, 65524, 12 } },
    { 12500, { 0, 65524, 12 } },
    { 12501, { 0, 65525, 12 } },
    { 12502, { 0, 65524, 12 } },
    { 12503, { 0, 65523, 12 } },
    { 12504, { 0, 65526, 12 } },
    { 12505, { 0, 65524, 12 } },
    { 12506, { 0, 65524, 12 } },
    { 12507, { 0, 65524, 12 } },
    { 12508, { 0, 65524, 12 } },
    { 12509, { 0, 65524, 12 } },
    { 12510, { 0, 65525, 12 } },
    { 12511, { 0, 65524, 12 } },
    { 12512, { 0, 65524, 12 } },
    { 12513, { 0, 65524, 12 } },
    { 12514, { 0, 65525, 12 } },
    { 12515, { 1, 65526, 12 } },
    { 12516, { 0, 65524, 12 } },
    { 12517, { 1, 65528, 12 } },
    { 12518, { 0, 65525, 12 } },
    { 12519, { 1, 65527, 12 } },
    { 12520, { 0, 65525, 12 } },
    { 12521, { 0, 65525, 12 } },
    { 12522, { 1, 65524, 12 } },
    { 12523, { 0, 65524, 12 } },
    { 12524, { 0, 65524, 12 } },
    { 12525, { 0, 65525, 12 } },
    { 12526, { 1, 65529, 12 } },
    { 12527, { 0, 65525, 12 } },
    { 12530, { 0, 65525, 12 } },
    { 12531, { 0, 65525, 12 } },
    { 12532, { 0, 65524, 12 } },
    { 12533, { 1, 65527, 12 } },
    { 12534, { 1, 65527, 12 } },
    { 12540, { 1, 65530, 12 } },
    { 20840, { 0, 65522, 12 } },
    { 20986, { 0, 65522, 12 } },
    { 21069, { 0, 65522, 12 } },
    { 21147, { 0, 65522, 12 } },
    { 21270, { 0, 65523, 12 } },
    { 22411, { 0, 65522, 12 } },
    { 22823, { 0, 65522, 12 } },
    { 23470, { 0, 65523, 12 } },
    { 24133, { 0, 65522, 12 } },
    { 24180, { 0, 65523, 12 } },
    { 24335, { 0, 65522, 12 } },
    { 24460, { 0, 65522, 12 } },
    { 25490, { 0, 65522, 12 } },
    { 26041, { 0, 65522, 12 } },
    { 26085, { 1, 65522, 12 } },
    { 26368, { 0, 65523, 12 } },
    { 26399, { 0, 65523, 12 } },
    { 27671, { 0, 65523, 12 } },
    { 28961, { 0, 65523, 12 } },
    { 30446, { 1, 65522, 12 } },
    { 30740, { 0, 65523, 12 } },
    { 30952, { 0, 65523, 12 } },
    { 32102, { 0, 65522, 12 } },
    { 35069, { 1, 65523, 12 } },
    { 36554, { 0, 65522, 12 } },
    { 36605, { 0, 65523, 12 } },
    { 37325, { 0, 65522, 12 } },
    { 37327, { 0, 65523, 12 } },
    { 38263, { 0, 65523, 12 } },
    { 38480, { 0, 65523, 12 } },
    { 38632, { 0, 65523, 12 } },
    { 39640, { 0, 65522, 12 } },
};
