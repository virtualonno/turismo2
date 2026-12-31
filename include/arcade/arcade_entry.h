#ifndef ARCADE_ENTRY_H
#define ARCADE_ENTRY_H

#include "render/view_buffers.h"
#include "runtime/vsync_list.h"
#include "arcade/arcade_pair_state.h"

struct ArcadeLoader {
    char active;
    char pending;
    char locked;
};

struct PsxViewLoopDoubleBufferFields {
    unsigned int *vtable;
    unsigned char *prev_loop;
    struct VsyncHook vsync_hook;
    int frame_interval;
    unsigned char init_frames;
    unsigned char cur_buf;
    unsigned char num_buffers;
    unsigned char mode_dirty;
    unsigned char vsync_wait;
    unsigned char async_draw;
    unsigned char interlaced;
    unsigned char disp_mode;
    unsigned char disp_enabled;
    ViewRect draw_rect;
    ViewRect disp_rect;
    ViewOtPool ot_pool;
    ViewPrimBuf prim_buf;
    int frame_time_start;
    int frame_time_end;
    short buf_y[2];
};

struct ArcadeCallback;
struct ArcadeBufferReadState;
struct ArcadeCarLoaderCtx;
struct ArcadeCarView;
struct ArcadeEntryView;
struct ArcadeLoadState;
struct ArcadePreviewEntry;
struct ArcadePreviewDrawTarget;
struct ArcadePreviewSettings;

struct ArcadeCountdown {
    int (*init)(unsigned char *, int);
    int (*update)(unsigned char *, int);
    void (*draw)(unsigned char *, unsigned char *);
    unsigned int banner_color;
    char *title;
    int timer;
    int mode;
};

struct ArcadeStack {
    struct PsxViewLoopDoubleBufferFields view;
    signed char busy;
    int (*callback)(unsigned char *, int, int);
    unsigned char *callback_arg;
    ViewOtLayer layers[6];
    unsigned char pads[2][100];
    unsigned char input[32];
    char *text;
    struct ArcadeCountdown *countdown;
    int previous;
    int entries[16];
    char top;
    short timer;
    char reverse;
    unsigned int frame;
    int update_count;
    int page_frames;
    struct ArcadeLoader loader;
    struct ArcadeLoadState *players[2];
    int car_load_slots[2];
    int asset_pack_ready;
    ArcadePairState pairs[2];
    unsigned char course_list_storage[4];
};

typedef struct {
    unsigned short tpage;
    unsigned short clut;
    unsigned short volume_entry;
    unsigned short entry_reserved;
    int car_id;
    char texture_page_index;
    signed char variant_index;
    char load_complete;
    char load_initialized;
    char load_phase;
    char has_custom_wheels;
    int wheel_volume_file_index;
    char callback_registered;
    char callback_pending;
    char ready_to_complete;
    char decode_stage;
    char owns_loader;
    char cancel_pending;
    char model_ready;
    char texture_ready;
    char wheel_ready;
    unsigned char changed;
} ArcadeCarVariantSelection;

extern unsigned int arcade_car_model_inflate_chunk_size;
extern unsigned int arcade_car_texture_inflate_chunk_size;

void arcade_notify_and_deactivate_callback(struct ArcadeCallback *cb);
void arcade_push_stack_entry(struct ArcadeStack *s, int entry);
int arcade_pop_stack_entry(unsigned int state);
int arcade_start_buffer_read_if_idle(struct ArcadeBufferReadState *loader, char *buffer, unsigned int offset, unsigned int size);
int arcade_poll_menu_loader_completion(char *loader);
int arcade_poll_loader(struct ArcadeLoader *state, int *remaining);
int arcade_car_loader_callback(struct ArcadeCarLoaderCtx *context, int ready, int mode);
unsigned int arcade_refresh_car_variant_palette(ArcadeCarVariantSelection *arg1);
void arcade_step_selection(struct ArcadeEntryView *selection, int delta);
void arcade_render_car_preview(struct ArcadePreviewEntry *entry_addr, struct ArcadePreviewDrawTarget *draw_addr, struct ArcadePreviewDrawTarget *mirror_addr, struct ArcadePreviewSettings *preview_settings);
void arcade_set_selection_from_group_entry(struct ArcadeCarView *view, struct ArcadeCallback *cb, int group, int index);
void arcade_set_selection_from_name(struct ArcadeCarView *view, struct ArcadeCallback *cb, const char *name, int index);
#endif
