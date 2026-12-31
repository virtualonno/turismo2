#include "race/input_stream.h"
#include "race/race_entries.h"
#include <memory.h>

struct RaceEntries g_race_context;
void reset_car_buffer(struct InputStream *buf, int preserve_recording, unsigned short capacity)
{
    int value;

    if (buf != 0) {
        if (preserve_recording == 0) {
            memset(buf, 0, sizeof(*buf));
            value = -1;
        } else {
            memset(&buf->flags, 0, 5);
            value = buf->length;
            buf->ended = 0;
            buf->offset = 0;
            buf->remaining = value;
            value = -1;
        }
        buf->capacity = capacity;
        buf->repeat = value;
    }
}

void input_stream_play(struct InputStream *stream, InputSample *sample)
{
    unsigned int analog, buttons, steer, pedals;
    int repeat, remaining;
    unsigned char *p, *base;
    unsigned int flags;

    if (!stream)
        return;
    remaining = stream->remaining;
    remaining--;
    if (stream->ended)
        return;

    stream->remaining = remaining;
    if (remaining == 0) {
        stream->ended = 1;
        stream->repeat = 0;
        return;
    }
    analog = stream->pad_flags;
    buttons = stream->buttons;
    steer = stream->steer;
    repeat = stream->repeat;
    pedals = stream->pedals;
    if (repeat-- <= 0) {
        base = stream->data;
        p = base + stream->offset;
        flags = *p++;
        stream->flags = flags;
        if (flags & INPUT_RUN_HAS_PAD_FLAGS)
            stream->pad_flags = analog = *p++;
        if (flags & INPUT_RUN_HAS_BUTTONS)
            stream->buttons = buttons = *p++;
        if (flags & INPUT_RUN_HAS_STEER)
            stream->steer = steer = *p++;
        if (flags & INPUT_RUN_HAS_PEDALS)
            stream->pedals = pedals = *p++;
        repeat = 0;
        if (flags & INPUT_RUN_EXT_REPEAT) {
            repeat = *p++;
            if (repeat & 0x80) {
                repeat = ((repeat & 0x7f) << 8) | *p++;
                if (repeat & 0x4000) {
                    repeat = ((repeat & 0x3fff) << 8) | *p++;
                    if (repeat & 0x200000) {
                        repeat = ((repeat & 0x1fffff) << 8) | *p++;
                    }
                }
            }
            repeat <<= 3;
        }
        repeat |= flags & INPUT_RUN_REPEAT_MASK;
        stream->offset = p - base;
    }
    stream->repeat = repeat;
    sample->pad_flags = analog;
    sample->buttons = buttons;
    sample->steer = steer;
    sample->throttle = pedals & 15;
    sample->brake = pedals >> 4;
}

void input_stream_put_run(struct InputStream *stream)
{
    unsigned char *base, *p;
    int repeat, write_offset;
    unsigned char flags;
    unsigned char analog, buttons, steer, pedals;
    int three_byte_prefix, two_byte_prefix;

    base = stream->data;
    write_offset = stream->offset;
    repeat = stream->repeat;
    p = base + write_offset;
    flags = stream->flags;
    analog = stream->pad_flags;
    buttons = stream->buttons;
    steer = stream->steer;
    pedals = stream->pedals;
    flags = (flags & ~INPUT_RUN_REPEAT_MASK) | (repeat & INPUT_RUN_REPEAT_MASK);
    if (repeat > INPUT_RUN_REPEAT_MASK)
        flags |= INPUT_RUN_EXT_REPEAT;
    *p++ = flags;
    if (flags & INPUT_RUN_HAS_PAD_FLAGS)
        *p++ = analog;
    if (flags & INPUT_RUN_HAS_BUTTONS)
        *p++ = buttons;
    if (flags & INPUT_RUN_HAS_STEER)
        *p++ = steer;
    if (flags & INPUT_RUN_HAS_PEDALS)
        *p++ = pedals;
    if (flags & INPUT_RUN_EXT_REPEAT) {
        repeat >>= 3;
        three_byte_prefix = 0;
        two_byte_prefix = 0;
        if (repeat <= 0x1fffff) {
            if (repeat >= 0x4000) {
                three_byte_prefix = 0xc0;
                goto three;
            }
            if (repeat >= 0x80) {
                two_byte_prefix = 0x80;
                goto two;
            }
            goto one;
        }
        *p++ = (repeat >> 24) | 0xe0;
    three:
        *p++ = (repeat >> 16) | three_byte_prefix;
    two:
        *p++ = (repeat >> 8) | two_byte_prefix;
    one:
        *p++ = repeat;
    }
    write_offset = p - base;
    stream->offset = write_offset;
    stream->size = write_offset;
    if (write_offset >= stream->capacity - 17)
        stream->ended = 1;
}

void input_stream_record(struct InputStream *stream, InputSample *sample)
{
    int length;
    int ended;
    int flags;
    int pad_flags;
    int buttons;
    int steer;
    int repeat;
    int pedals;

    if (stream == 0) {
        return;
    }
    length = stream->length;
    ended = stream->ended;
    length++;
    if (ended != 0) {
        return;
    }
    stream->length = length;
    flags = 0x78;
    pad_flags = sample->pad_flags;
    buttons = sample->buttons;
    steer = sample->steer;
    pedals = sample->throttle | (sample->brake << 4);
    repeat = stream->repeat;
    if (repeat >= 0) {
        flags = (pad_flags != stream->pad_flags) ? 8 : 0;
        if (buttons != stream->buttons) {
            flags |= 0x10;
        }
        if (steer != stream->steer) {
            flags |= 0x20;
        }
        if ((pedals & 0xff) != stream->pedals) {
            flags |= 0x40;
        }
        if ((flags & 0x78) == 0) {
            stream->repeat = repeat + 1;
            return;
        }
        input_stream_put_run(stream);
    }
    stream->flags = flags;
    stream->pad_flags = pad_flags;
    stream->buttons = buttons;
    stream->steer = steer;
    stream->pedals = pedals;
    stream->repeat = 0;
}

void input_stream_finish(struct InputStream *stream, int discard)
{
    int ended;
    int repeat;

    if (stream != 0) {
        ended = stream->ended;
        stream->ended = 1;
        repeat = stream->repeat;
        if (ended == 0 && discard == 0 && repeat >= 0) {
            input_stream_put_run(stream);
        }
    }
}
