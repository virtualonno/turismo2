#include <memory.h>
#include "psx_view_loop_double_buffer.h"
#include "gt2_timing.h"

extern "C" {
#include "boot_entry.h"
#include "boot_clear_vram.h"
#include "boot_logo_images.h"
#include "boot_disc_index.h"

extern BootEntry g_boot_volume_work_entries[];
extern BootImage boot_images[];
extern ViewRect boot_logo_framebuffer_rect;
extern short boot_logo_clut_rect[], boot_logo_texture_rect[];
unsigned int *menu_alloc_textured_sprite(unsigned int *, unsigned int);
ViewRect *menu_alloc_clip(void *, unsigned int);
void load_overlay_with_callback(const char *src, char *dest);
void *upload_tim_to_vram(void *, void *, void *);
int processTextureRect(void *, unsigned short *, int);
void disp_init(void);
void sound_init(void);
void sound_set_rate(int rate);
void seq_driver_init(void);
void seq_set_rate(int tick_rate);
unsigned int spu_set_reverb_mode(int, ...);
void spu_set_reverb_enable(int on);
void install_sound_vsync_hook(void);
int cd_stream_init_driver(void);
void pad_ports_start(void);
void card_manager_init(void);
void call_Krom2RawAdd(void);
void boot_load_volume_directory(void);
void boot_load_global_overlay(void);
void boot_init_resources_and_game_state(void);
void spu_set_reverb_volume(int left, int right);
}

typedef ViewOtPool PacketPool;

static unsigned int logo_ot[64];

class VendorBootLogo : public psxViewLoopDoubleBuffer {
public:
    VendorBootLogo();
    virtual ~VendorBootLogo();
    void init_layer();
    virtual int on_update();
    virtual void on_draw();

    ViewOtLayer m_ot_layer;
    int m_frame;
    int m_duration;
    int m_fade_out;
    int m_scroll;
    int m_shifted;
};

VendorBootLogo::VendorBootLogo()
{
    m_scroll = (512 - VIEW_SCREEN_HEIGHT_480) / 2;
}

VendorBootLogo::~VendorBootLogo()
{
}

void VendorBootLogo::init_layer()
{
    m_ot_layer.min_ot = 0;
    m_ot_layer.max_ot = 1;
    ot_pool_reset((PacketPool *)&m_ot_pool);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer);
}

int VendorBootLogo::on_update()
{
    return m_frame++ < m_duration;
}

void VendorBootLogo::on_draw()
{
    struct Sprite {
        unsigned short page, mode;
        unsigned int color;
        short x, y;
        unsigned char u, v;
        unsigned short clut;
        short w, h;
    };
    int left = m_duration - m_frame - 2;
    int level, color, i;

    if (left < 0)
        left = 0;
    if (m_frame < 15)
        level = m_frame << 3;
    else {
        level = 128;
        if (m_fade_out && left < 15)
            level = left << 3;
    }
    if (level >= 96)
        level = 96;
    color = level | (level << 8) | (level << 16);
    i = 0;
    for (;;) {
        if (i < 6) {
            struct Sprite *sprite = (struct Sprite *)menu_alloc_textured_sprite((unsigned int *)m_ot_layer.ot, color);
            int shift = m_shifted;
            int page = 10 + (i << shift);
            int x = i << 8;
            int y = 0;
            int h = 256;

            if (i >= 3) {
                page = 26 + ((i - 3) << shift);
                x = (i - 3) << 8;
                y = 256;
#if GT2_NTSC_ARCADE
                h = 256 - shift;
#else
                h = 255;
#endif
            }
            sprite->page = shift ? page | 128 : page;
            sprite->x = x;
            sprite->y = y - m_scroll;
            sprite->u = sprite->v = 0;
            sprite->clut = 0x7ff0;
            sprite->w = 256;
            sprite->h = h;
            ++i;
        } else {
            break;
        }
    }
    *menu_alloc_clip((unsigned int *)m_ot_layer.ot, 0) = boot_logo_framebuffer_rect;
}

void boot_clear_vram(void)
{
    struct { short x, y, w, h; } rect;
    unsigned short pixels[16][1024];
    int y;

    memset((unsigned char *)pixels, 0, sizeof(pixels));
    rect.x = 0;
    rect.y = 0;
    rect.w = 1024;
    rect.h = 16;
    y = 0;
while (1) {
    if (y >= 512)
        return;
    rect.y = y;
    processTextureRect(&rect, pixels[0], 0);
    gpu_dma_sync();
    y += 16;
}
}

void boot_show_logo_sequence(void)
{
    boot_clear_vram();
    VendorBootLogo view;
    view.setup_display(39);
    char *tim = (char *)g_boot_volume_work_entries;
    prim_buf_init(&view.m_prim_buf, tim, 0xc0000);
    ot_pool_init((PacketPool *)&view.m_ot_pool, logo_ot, sizeof(logo_ot));
    view.init_layer();
    for (int i = 0; ; i++) {
        if (!boot_images[i].data)
            goto done;
        boot_logo_texture_rect[2] = 160 << boot_images[i].shift;
        load_overlay_with_callback(boot_images[i].data, (char *)g_boot_volume_work_entries);
        upload_tim_to_vram(tim, boot_logo_clut_rect, boot_logo_texture_rect);
        view.m_frame = 0;
        view.m_duration = boot_images[i].duration;
        view.m_fade_out = boot_images[i].fade_out;
        view.m_shifted = boot_images[i].shift != 0;
        view.exec();
    }
done:
    return;
}

extern "C" void boot_initialize_game(void)
{
    disp_init();
    sound_init();
    sound_set_rate(GT2_REFRESH_HZ);
    seq_driver_init();
    seq_set_rate(GT2_REFRESH_HZ);
    spu_set_reverb_mode(4);
    spu_set_reverb_enable(1);
    install_sound_vsync_hook();
    cd_stream_init_driver();
    pad_ports_start();
    card_manager_init();
    call_Krom2RawAdd();
    boot_show_logo_sequence();
    boot_init_disc_file_index("/");
    boot_load_volume_directory();
    boot_load_global_overlay();
    boot_init_resources_and_game_state();
    spu_set_reverb_volume(4095, 4095);
#if GT2_DISC_GT_MODE
    gpu_set_display_disable(1);
#endif
}
