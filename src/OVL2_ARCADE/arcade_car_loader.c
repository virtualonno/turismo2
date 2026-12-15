#include "volume_directory.h"
#include "engine_curve.h"
#include "arcade_entry.h"
#include "arcade_load_owner.h"
#include "arcade_car_loader.h"
struct ArcadeCallback;

struct ArcadeFlags {
    char pad0[14];
    char loadComplete;
    char loadInitialized;
    char loadPhase;
    char pad17[7];
    char callbackRegistered;
    char callbackRegistrationPending;
    char pad26[2];
    char ownsLoader;
    char cancelPending;
};

void arcade_cancel_car_load(struct ArcadeFlags *flags, struct ArcadeCallback *cb)
{
    flags->loadComplete = 0;
    flags->loadInitialized = 0;
    if (flags->callbackRegistered)
        arcade_notify_and_deactivate_callback(cb);
    flags->callbackRegistrationPending = 0;
    if (flags->ownsLoader)
        flags->cancelPending = 1;
    flags->loadPhase = 0;
}

struct ArcadeLoadState {
    char pad0[4];
    unsigned short entry;
    char pad6[8];
    char loadComplete;
    char loadInitialized;
    char loadPhase;
    char loadThirdEntry;
    char pad12[2];
    int thirdEntryIndex;
    char callbackRegistered;
    char callbackRegistrationPending;
    char readyToComplete;
    char unk1B;
    char ownsLoader;
    char cancelPending;
    char firstReadComplete;
    char secondReadComplete;
    char thirdReadComplete;
    char pad21[3];
    int firstBytesRead;
    char pad28[4];
    int secondBytesRead;
    char pad30[4];
    int thirdBytesRead;
    char pad38[4];
    int unk3C;
    char pad40[8];
    char *buffers[3];
    char pad54[448];
    char car[448];
    char dyno[108];
    int computeMaxPowerOnInit;
};
extern unsigned int g_volume_base_lba;
typedef struct ArcadeSlot ArcadeSlot;
int arcade_try_register_callback(ArcadeSlot *slot, int arg0, int arg1);
/* Cancellation releases the shared loader only when this request owns it. A successful read submission falls through to its first progress poll. */
void arcade_update_car_load(struct ArcadeLoadState *state, struct ArcadeLoadOwner *owner)
{
    struct ArcadeLoader *loader = &owner->loader;
    unsigned int size;
    unsigned int base;
    int remaining, result;

    if (state->ownsLoader & state->cancelPending) {
        owner->loader.active = 0;
        loader->pending = 0;
        state->cancelPending = 0;
        owner->loader.locked = 0;
        state->ownsLoader = 0;
        return;
    }
    if (state->callbackRegistrationPending) {
        if (arcade_try_register_callback((ArcadeSlot *)owner, (int)arcade_car_loader_callback, (int)state)) {
            state->callbackRegistered = 1;
            state->callbackRegistrationPending = 0;
            state->unk3C = 0;
        }
    }
    switch (state->loadPhase) {
    case 1:
        if (!state->loadInitialized && state->computeMaxPowerOnInit)
            compute_car_max_power(state->car, (unsigned short *)state->dyno);
        state->loadInitialized = 1;
        if (state->cancelPending)
            break;
        if (owner->loader.locked)
            break;
        owner->loader.locked = 1;
        state->ownsLoader = 1;
        state->callbackRegistrationPending = 1;
        state->readyToComplete = 0;
        state->unk1B = 0;
        state->loadPhase++;
        break;
    case 2:
        {
            unsigned int off = volume_entry_sector(state->entry);
            size = g_volume_base_lba + off;
            if (!arcade_start_buffer_read_if_idle(loader, state->buffers[0], size, volume_entry_size(state->entry)))
                break;
        }
        state->loadPhase++;
    case 3:
        {
            size = volume_entry_size(state->entry);
            result = arcade_poll_loader(loader, &remaining);
            if (remaining < 0)
                state->firstBytesRead = 0;
            else
                state->firstBytesRead = size - remaining;
            switch (result) {
            case 0:
                state->loadPhase = 2;
                break;
            case 2:
                state->firstReadComplete = 1;
                state->loadPhase++;
                break;
            }
        }
        break;
    case 4:
        {
            unsigned int off = volume_entry_sector(state->entry + 1);
            base = g_volume_base_lba;
            size = base + off;
            if (!arcade_start_buffer_read_if_idle(loader, state->buffers[1], size, volume_entry_size(state->entry + 1)))
                break;
        }
        state->loadPhase++;
    case 5:
        {
            size = volume_entry_size(state->entry + 1);
            result = arcade_poll_loader(loader, &remaining);
            if (remaining < 0)
                state->secondBytesRead = 0;
            else
                state->secondBytesRead = size - remaining;
            switch (result) {
            case 0:
                state->loadPhase = 4;
                break;
            case 2:
                state->secondReadComplete = 1;
                state->loadPhase++;
                if (state->loadThirdEntry)
                    break;
                owner->loader.locked = 0;
                state->ownsLoader = 0;
                state->loadPhase = 8;
                break;
            }
        }
        break;
    case 6:
        {
            unsigned int off = volume_entry_sector(state->thirdEntryIndex);
            unsigned int sector;
            base = g_volume_base_lba;
            sector = base + off;
            if (!arcade_start_buffer_read_if_idle(loader, state->buffers[2], sector, volume_entry_size(state->thirdEntryIndex)))
                break;
        }
        state->loadPhase++;
    case 7:
        {
            size = volume_entry_size(state->thirdEntryIndex);
            result = arcade_poll_loader(loader, &remaining);
            if (remaining < 0)
                state->thirdBytesRead = 0;
            else
                state->thirdBytesRead = size - remaining;
            switch (result) {
            case 0:
                state->loadPhase = 6;
                break;
            case 2:
                owner->loader.locked = 0;
                state->ownsLoader = 0;
                state->thirdReadComplete = 1;
                state->loadPhase++;
                break;
            }
        }
        break;
    case 8:
        if (!state->readyToComplete)
            break;
        state->loadComplete = 1;
    default:
        state->loadPhase = 0;
        break;
    }
}
