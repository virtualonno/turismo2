/*
 * Race live-controller / replay input-stream codec: quantizes analog throttle
 * and brake to 4-bit replay nibbles (15 non-zero Q12 levels) and unpacks pad flags.
 */
#include "gt2_config.h"
#include "gt2_timing.h"
#include "camera_path.h"
#include "input_stream.h"
#include <memory.h>
#include "race_entries.h"
#include "race_input_control.h"
struct RaceInputOwner { char pad[28]; struct InputStream *stream; };
struct RaceInputPad { char pad[140]; int buttons; char gap[12]; unsigned short flags, steer, unused, throttle, brake; };
struct RaceInputControl { short flags, steer, brake, throttle; char shift, button5, button4; };
struct RaceInputSettings { char pad[10]; unsigned char state; };
extern unsigned char g_race_block_base;
extern unsigned short g_race_input_recording_frame_count;
static short s_pedal_input_scale[16] = {
    0, 273, 546, 819, 1092, 1365, 1638, 1911, 2185, 2458, 2731, 3003, 3277, 3550, 3823, 4096,
};
static int race_record_or_play_input_control(struct RaceInputOwner *owner, struct RaceInputPad *pad, struct RaceInputControl *out, int playback)
{
    InputSample sample_storage, *sample = &sample_storage;
    int playback_ended, flags, steer, throttle, buttons, brake, shift, recording_frame_limit;
    unsigned char *race_block;
    int input_settings_offset;
    struct RaceInputSettings *settings;
    memset(sample, 0, sizeof(*sample));
    playback_ended = 0;
    if (!playback) {
        flags = 0; steer = 0; throttle = 0; brake = 0;
        buttons = pad->buttons;
        /* pad->flags: bit 0=analog steer, bit 2=analog throttle, bit 3=analog brake;
         * packed sample pad_flags: bit 0=steer, bit 1=throttle, bit 2=brake, bit 3=button bit 10. */
        if (pad->flags & 1) { steer = pad->steer; flags = 1; }
        if (pad->flags & 4) { throttle = pad->throttle; flags |= 2; throttle >>= 4; }
        if (pad->flags & 8) { brake = pad->brake; flags |= 4; brake >>= 4; }
        if (buttons & 1024) flags |= 8;
        sample_storage.pad_flags = flags;
        sample_storage.buttons = buttons;
        sample_storage.steer = steer;
        sample_storage.throttle = throttle;
        sample_storage.brake = brake;
        race_block = &g_race_block_base;
        input_settings_offset = 0xbf7c;
        settings = (struct RaceInputSettings *)(race_block + input_settings_offset);
        recording_frame_limit = 5 * GT2_REFRESH_HZ;
        if (settings->state == 3) recording_frame_limit = GT2_REFRESH_HZ;
        if (g_race_input_recording_frame_count >= recording_frame_limit) input_stream_finish(owner->stream, 0);
        else input_stream_record(owner->stream, sample);
    } else {
        int stream_ended;
        input_stream_play(owner->stream, sample);
        flags = sample_storage.pad_flags;
        buttons = sample_storage.buttons;
        steer = sample_storage.steer;
        throttle = sample_storage.throttle;
        brake = sample_storage.brake;
        if (owner->stream) stream_ended = owner->stream->ended != 0; else stream_ended = 1;
        playback_ended = stream_ended;
    }
    out->flags = flags;
    if (!(flags & 1)) {
        steer = (buttons & 1) * 2;
        if (buttons & 2) steer -= 2;
    } else steer = (128 - steer) * 32;
    out->steer = steer;
    if (!(flags & 2)) { int pressed = buttons & 4; throttle = pressed > 0; }
    else throttle = s_pedal_input_scale[throttle];
    out->throttle = throttle;
    if (!(flags & 4)) { int pressed = buttons & 8; brake = pressed > 0; }
    else brake = s_pedal_input_scale[brake];
    out->brake = brake;
    out->button4 = ((buttons & 16) > 0);
    out->button5 = ((buttons & 32) > 0);
    { int pressed = buttons & 64; shift = pressed > 0; }
    if (buttons & 128) shift--;
    out->shift = shift;
    return playback_ended;
}

extern unsigned char g_race_quit_flag;
extern int g_race_reset_request;

void race_update_primary_input_and_replay_cursor(unsigned int input_owner_addr, unsigned int control_output_addr)
{
    struct RaceReplayCursor { char pad[32]; char index, delta; } *cursor = (struct RaceReplayCursor *)input_owner_addr;
    struct RaceReplaySlot { char pad[252]; short count; };
    struct RaceEntries *entries = &g_race_context;
    struct RaceInputPad *pad = (struct RaceInputPad *)(40 + (char *)entries);
    int replay_index_delta = cursor->delta;
    int should_quit = 1;
    int replay_index, next_replay_index, replay_navigation_enabled;

    cursor->delta = 0;
    replay_index = cursor->index;
    replay_navigation_enabled = entries->entries[0].flag && race_is_recorded_car_enabled();
    if (replay_navigation_enabled) {
        unsigned char *race_block = &g_race_block_base;
        int replay_slot_offset = 0xc5a8;
        struct RaceReplaySlot *slot = (struct RaceReplaySlot *)(race_block + replay_slot_offset);
        int replay_slot_count = slot->count;
        next_replay_index = replay_index + replay_index_delta;
        if (next_replay_index < 0)
            next_replay_index = 0;
        else if (next_replay_index >= replay_slot_count)
            next_replay_index = replay_slot_count - 1;
        if (replay_index != next_replay_index) {
            replay_index = next_replay_index;
            goto seek;
        }
    }
    if (race_record_or_play_input_control((struct RaceInputOwner *)input_owner_addr, pad,
                      (struct RaceInputControl *)control_output_addr, g_race_context.entries[0].flag != 0)) {
        if (race_is_recorded_car_enabled()) {
            replay_index++;
        seek:
            g_race_reset_request = 1;
            should_quit = race_select_replay_slot((void *)input_owner_addr, replay_index);
        }
        if (should_quit) {
            unsigned char quit_requested = 1;
            unsigned char *quit_flag_ptr = &g_race_quit_flag;
            *quit_flag_ptr = quit_requested;
        }
    }
    ((unsigned short *)race_get_session_progress_header())[1]++;
}

void race_update_secondary_pad_input(struct RaceInputOwner *owner, struct RaceInputControl *out)
{
    struct RaceEntries *entries = &g_race_context;
    struct RaceInputPad *pad = (struct RaceInputPad *)((char *)entries + 216);
    if (race_record_or_play_input_control(owner, pad, out, entries->entries[0].flag != 0)) { unsigned char quit_requested = 1; unsigned char *quit_flag_ptr = &g_race_quit_flag; *quit_flag_ptr = quit_requested; }
}

int race_play_input_stream_controls(struct RaceInputOwner *owner, struct RaceInputControl *out)
{
    struct RaceEntries *entries = &g_race_context;
    struct RaceInputPad *pad = (struct RaceInputPad *)((char *)entries + 216);
    return race_record_or_play_input_control(owner, pad, out, 1);
}
