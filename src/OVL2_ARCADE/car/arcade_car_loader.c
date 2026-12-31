#include "cd/volume_directory.h"
#include "car/engine_curve.h"
#include "arcade/arcade_entry.h"
#include "arcade/arcade_load_owner.h"
#include "arcade/arcade_car_loader.h"
#include "../arcade_internal.h"

enum {
    ARCADE_LOAD_PHASE_IDLE = 0,
    ARCADE_LOAD_PHASE_ACQUIRE_LOADER = 1,
    ARCADE_LOAD_PHASE_FIRST_READ_START = 2,
    ARCADE_LOAD_PHASE_FIRST_READ_POLL = 3,
    ARCADE_LOAD_PHASE_SECOND_READ_START = 4,
    ARCADE_LOAD_PHASE_SECOND_READ_POLL = 5,
    ARCADE_LOAD_PHASE_THIRD_READ_START = 6,
    ARCADE_LOAD_PHASE_THIRD_READ_POLL = 7,
    ARCADE_LOAD_PHASE_COMPLETE = 8,
    ARCADE_LOAD_POLL_WAITING = 0,
    ARCADE_LOAD_POLL_COMPLETE = 2
};

void arcade_cancel_car_load(struct ArcadeCarLoadFlags *flags, struct ArcadeCallback *cb)
{
    flags->loadComplete = 0;
    flags->loadInitialized = 0;
    if (flags->callbackRegistered)
        arcade_notify_and_deactivate_callback(cb);
    flags->callbackRegistrationPending = 0;
    if (flags->ownsLoader)
        flags->cancelPending = 1;
    flags->loadPhase = ARCADE_LOAD_PHASE_IDLE;
}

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
        if (arcade_try_register_callback((ArcadeCallbackSlot *)owner, (int)arcade_car_loader_callback, (int)state)) {
            state->callbackRegistered = 1;
            state->callbackRegistrationPending = 0;
            state->inflateOffset = 0;
        }
    }
    switch (state->loadPhase) {
    case ARCADE_LOAD_PHASE_ACQUIRE_LOADER:
        if (!state->loadInitialized && state->computeMaxPowerOnInit)
            compute_car_max_power((unsigned char *)&state->spec, (unsigned short *)&state->dyno);
        state->loadInitialized = 1;
        if (state->cancelPending)
            break;
        if (owner->loader.locked)
            break;
        owner->loader.locked = 1;
        state->ownsLoader = 1;
        state->callbackRegistrationPending = 1;
        state->readyToComplete = 0;
        state->decodeStage = 0;
        state->loadPhase++;
        break;
    case ARCADE_LOAD_PHASE_FIRST_READ_START:
        {
            unsigned int off = volume_entry_sector(state->entry);
            size = g_volume_base_lba + off;
            if (!arcade_start_buffer_read_if_idle(loader, state->buffers[0], size, volume_entry_size(state->entry)))
                break;
        }
        state->loadPhase++;
    case ARCADE_LOAD_PHASE_FIRST_READ_POLL:
        {
            size = volume_entry_size(state->entry);
            result = arcade_poll_loader(loader, &remaining);
            if (remaining < 0)
                state->firstBytesRead = 0;
            else
                state->firstBytesRead = size - remaining;
            switch (result) {
            case ARCADE_LOAD_POLL_WAITING:
                state->loadPhase = ARCADE_LOAD_PHASE_FIRST_READ_START;
                break;
            case ARCADE_LOAD_POLL_COMPLETE:
                state->firstReadComplete = 1;
                state->loadPhase++;
                break;
            }
        }
        break;
    case ARCADE_LOAD_PHASE_SECOND_READ_START:
        {
            unsigned int off = volume_entry_sector(state->entry + 1);
            base = g_volume_base_lba;
            size = base + off;
            if (!arcade_start_buffer_read_if_idle(loader, state->buffers[1], size, volume_entry_size(state->entry + 1)))
                break;
        }
        state->loadPhase++;
    case ARCADE_LOAD_PHASE_SECOND_READ_POLL:
        {
            size = volume_entry_size(state->entry + 1);
            result = arcade_poll_loader(loader, &remaining);
            if (remaining < 0)
                state->secondBytesRead = 0;
            else
                state->secondBytesRead = size - remaining;
            switch (result) {
            case ARCADE_LOAD_POLL_WAITING:
                state->loadPhase = ARCADE_LOAD_PHASE_SECOND_READ_START;
                break;
            case ARCADE_LOAD_POLL_COMPLETE:
                state->secondReadComplete = 1;
                state->loadPhase++;
                if (state->loadThirdEntry)
                    break;
                owner->loader.locked = 0;
                state->ownsLoader = 0;
                state->loadPhase = ARCADE_LOAD_PHASE_COMPLETE;
                break;
            }
        }
        break;
    case ARCADE_LOAD_PHASE_THIRD_READ_START:
        {
            unsigned int off = volume_entry_sector(state->thirdEntryIndex);
            unsigned int sector;
            base = g_volume_base_lba;
            sector = base + off;
            if (!arcade_start_buffer_read_if_idle(loader, state->buffers[2], sector, volume_entry_size(state->thirdEntryIndex)))
                break;
        }
        state->loadPhase++;
    case ARCADE_LOAD_PHASE_THIRD_READ_POLL:
        {
            size = volume_entry_size(state->thirdEntryIndex);
            result = arcade_poll_loader(loader, &remaining);
            if (remaining < 0)
                state->thirdBytesRead = 0;
            else
                state->thirdBytesRead = size - remaining;
            switch (result) {
            case ARCADE_LOAD_POLL_WAITING:
                state->loadPhase = ARCADE_LOAD_PHASE_THIRD_READ_START;
                break;
            case ARCADE_LOAD_POLL_COMPLETE:
                owner->loader.locked = 0;
                state->ownsLoader = 0;
                state->thirdReadComplete = 1;
                state->loadPhase++;
                break;
            }
        }
        break;
    case ARCADE_LOAD_PHASE_COMPLETE:
        if (!state->readyToComplete)
            break;
        state->loadComplete = 1;
    default:
        state->loadPhase = ARCADE_LOAD_PHASE_IDLE;
        break;
    }
}
