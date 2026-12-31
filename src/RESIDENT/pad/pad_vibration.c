#include "pad/pad_vibration.h"
#include "pad/pad_ports.h"

short pad_default_axis_range[2] = { -384, 384 };
short pad_axis_ranges[4] = { -384, 384, -384, 384 };
static int pad_axis_update_counts[2] = { 0, 0 };
static unsigned char pad_port_values[4] = { 0, 0, 0, 0 };

typedef struct PadPortEntry PadVibEntry;
struct PadVibSource {
    short id;
    unsigned char vibration_source_state[0x58];
    short force;
    unsigned short level1;
    unsigned short level0;
};
static unsigned char pad_single_actuator_alignment[8] = { 0, 255, 255, 255, 255, 255, 0, 0 };
static unsigned char pad_dual_actuator_alignment[8] = { 0, 1, 255, 255, 255, 255, 0, 0 };
void pad_update_directional_force(struct PadVibSource *src)
{
    int id = src->id;
    int port = id << 4;

    if (PadGetState(port) == 6) {
        PadVibEntry *e;
        int level = src->force;
        int dir = 16;
        char *base = (char *)&g_pad_ports_state;
        int ofs = id * 8 + 24;

        e = (PadVibEntry *)(base + ofs);
        if (level < 0) {
            dir = 32;
            level = -level;
        }
        level = (level + 255) >> 8;
        level--;
        if (level == -1) {
            level = dir = 0;
        }
        if (level >= 16) {
            level = 15;
        }
        e->act[0] = level | dir;
        PadSetAct(port, e->act, 1);
        if (e->align_pending != 0) {
            if (PadSetActAlign(port, pad_single_actuator_alignment) != 0) {
                e->align_pending = 0;
            }
        }
    }
}

unsigned char pad_analog_button_bit_map[32] = {
    0x04, 0x00, 0x06, 0x01, 0x07, 0x02, 0x05, 0x03, 0x0a, 0x04, 0x08, 0x05, 0x01, 0x06, 0x0c, 0x08,
    0x0e, 0x09, 0x0f, 0x0a, 0x0d, 0x0b, 0x0b, 0x0c, 0x09, 0x0d, 0x02, 0x0e, 0x03, 0x10, 0x00, 0x11,
};
struct PadTypeHandler {
    int type;
    void (*fn1)(struct PadAxes *, unsigned int, const unsigned short *);
    void (*fn2)(struct PadVibSource *);
};
struct PadTypeHandler pad_type_handlers[8] = {
    { 1, 0, 0 },
    { 2, pad_update_analog_levels, 0 },
    { 3, 0, 0 },
    { 4, (void (*)(struct PadAxes *, unsigned int, const unsigned short *))pad_update_digital_buttons, pad_update_vibration_levels },
    { 5, pad_update_buttons_and_axes, pad_update_vibration_levels },
    { 6, 0, 0 },
    { 7, pad_update_buttons_and_axes, pad_update_vibration_levels },
    { 0, 0, 0 },
};
struct PadAxisSource {
    short id;
    unsigned char axis_source_state[10];
    char state[60];
    unsigned short flags;
    short value;
};
void pad_update_buttons_and_single_axis(struct PadAxisSource *src, int port, unsigned short *raw, int keep)
{
    char *state = src->state;
    int id;
    int v;
    int lo;
    int hi;
    short *range;

    pad_buttons_update(state, pad_map_button_bits(port, pad_analog_button_bit_map, 16));
    id = src->id;
    if (!keep || port) {
        pad_axis_update_counts[id] = 0;
    }
    pad_axis_update_counts[id]++;
    src->flags |= 1;
    range = &pad_axis_ranges[id * 2];
    v = *raw;
    lo = range[0];
    hi = range[1];
    if (v > 32767) {
        v -= 65536;
    }
    if (v < lo) {
        v = lo;
    }
    if (v > hi) {
        v = hi;
    }
    src->value = ((v - lo) * 255) / (hi - lo);
}

void pad_set_port_value(int port, int value)
{
    pad_port_values[port] = value;
}

void pad_update_vibration_levels(struct PadVibSource *src)
{
    int id = src->id;
    int port = id << 4;
    char *base = (char *)&g_pad_ports_state;
    int ofs = id * 8 + 24;
    PadVibEntry *e = (PadVibEntry *)(base + ofs);
    int cnt = e->act_count;
    int a = (short)src->level0;
    int b = (short)src->level1;

    a >>= 4;
    if (a < 0) a = -a;
    if (a >= 256) a = 255;
    b >>= 4;
    if (b < 0) b = -b;
    if (b >= 256) b = 255;
    if (cnt == 1) {
        if (a == 0) {
            a = (b >= 97);
        }
        b = a;
        a = 64;
    }
    e->act[0] = a;
    e->act[1] = b;
    PadSetAct(port, e->act, 2);
    if (PadGetState(port) == 6 && e->align_pending != 0) {
        if (PadSetActAlign(port, pad_dual_actuator_alignment) != 0) {
            e->align_pending = 0;
        }
    }
}

void pad_update_digital_buttons(struct PadAxisSource *src, int buttons)
{
    char *state = src->state;
    pad_buttons_update(state, pad_map_button_bits(buttons, pad_analog_button_bit_map, 16));
    src->flags = 0;
}
