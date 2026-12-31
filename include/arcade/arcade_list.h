#ifndef ARCADE_LIST_H
#define ARCADE_LIST_H

struct ArcadeCallback;
struct ArcadeLoadOwner;
struct ArcadeCallbackSlot;

typedef struct {
    int key;
    int size;
    int offset;
    int name;
} ArcadeListEntry;

typedef struct {
    int count;
    ArcadeListEntry entries[1];
} ArcadeListData;

typedef struct ArcadeListState {
    short page;
    ArcadeListData *data;
    unsigned char *packed;
    unsigned char *image;
    short active;
    int requestedKey;
    char drawEnabled, packedReadComplete, notify, callbackRegistrationPending;
    char loaded, phase;
    char ownsLoaderLock, loaderCancelPending;
    int keys[1];
} ArcadeList;

#ifdef __cplusplus
extern "C" {
#endif

void arcade_init_list_images(struct ArcadeListState *state, short page, ArcadeListData *data, unsigned char *packed, unsigned char *image);
void arcade_request_list_image(struct ArcadeListState *state, struct ArcadeCallback *cb, int value);
void arcade_cancel_list_image_load(struct ArcadeListState *state, struct ArcadeCallback *cb);
void arcade_update_list_image_load(struct ArcadeListState *state, struct ArcadeLoadOwner *owner);
void arcade_draw_list_image(struct ArcadeListState *state, unsigned long *draw, int x, int y, int level);
unsigned int arcade_list_get_entry_word_by_key(ArcadeList *list, int key);
int arcade_list_get_size_by_key(ArcadeList *list, int key);
int arcade_try_register_callback(struct ArcadeCallbackSlot *slot, int callback, int context);

#ifdef __cplusplus
}
#endif

#endif
