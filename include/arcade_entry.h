#ifndef ARCADE_ENTRY_H
#define ARCADE_ENTRY_H

struct ArcadeLoader {
    char active;
    char pending;
    char locked;
};


struct ArcadeCallback;
struct ArcadeCarView;
struct ArcadeEntryView;

struct ArcadeCountdown {
    unsigned char _unk_0x00[20];
    int timer;
    int mode;
};

struct ArcadeStack {
    unsigned char _unk_0x00[210];
    unsigned char _unk_0xd2[210];
    unsigned char input[32];
    void *text;
    struct ArcadeCountdown *countdown;
    int previous;
    int entries[16];
    char top;
    unsigned char _unk_0x211[131];
    unsigned char course_list_storage[4];
};

typedef struct {
    unsigned char pad_0x0[13];
    signed char variant_index;
    unsigned char pad_0xe[19];
    unsigned char changed;
} ArcadeCarVariantSelection;

extern unsigned int arcade_car_model_inflate_chunk_size;
extern unsigned int arcade_car_texture_inflate_chunk_size;

void arcade_notify_and_deactivate_callback(struct ArcadeCallback *cb);
void arcade_push_stack_entry(struct ArcadeStack *s, int entry);
int arcade_pop_stack_entry(unsigned int state);
int arcade_start_buffer_read_if_idle(void *loader, char *buffer, unsigned int offset, unsigned int size);
int arcade_poll_menu_loader_completion(char *loader);
int arcade_poll_loader(struct ArcadeLoader *state, int *remaining);
int arcade_car_loader_callback(void *context, int ready, int mode);
unsigned int arcade_refresh_car_variant_palette(ArcadeCarVariantSelection *arg1);
void arcade_step_selection(struct ArcadeEntryView *selection, int delta);
void arcade_render_car_preview(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4);
void arcade_set_selection_from_group_entry(struct ArcadeCarView *view, struct ArcadeCallback *cb, int group, int index);
void arcade_set_selection_from_name(struct ArcadeCarView *view, struct ArcadeCallback *cb, const char *name, int index);
#endif
