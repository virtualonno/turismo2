short pad_default_axis_range[2] = { -384, 384 };
short pad_axis_ranges[4] = { -384, 384, -384, 384 };
int pad_axis_update_counts[2] = { 0, 0 };
unsigned char pad_port_values[4] = { 0, 0, 0, 0 };

struct PadVibEntry {
    unsigned char align_pending;
    unsigned char motor_count;
    unsigned char act[6];
};
struct PadVibSource {
    short id;
    unsigned char _unk_0x02[0x58];
    short force;
    unsigned short level1;
    unsigned short level0;
};
extern "C" { struct PadPorts; extern struct PadPorts g_pad_ports_state; }
unsigned char pad_single_actuator_alignment[8] = { 0, 255, 255, 255, 255, 255, 0, 0 };
unsigned char pad_dual_actuator_alignment[8] = { 0, 1, 255, 255, 255, 255, 0, 0 };
extern "C" int PadGetState(int port);
extern "C" int PadSetAct(int port, unsigned char *data, int len);
extern "C" int PadSetActAlign(int port, unsigned char *data);
extern "C" void pad_update_directional_force(PadVibSource *src)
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

extern "C" void pad_update_analog_levels();
extern "C" void pad_update_vibration_levels(PadVibSource *src);
struct PadAxisSource;
extern "C" void pad_update_digital_buttons(PadAxisSource *src, int buttons);
extern "C" void pad_update_buttons_and_axes();
unsigned char pad_analog_button_bit_map[32] = {
    0x04, 0x00, 0x06, 0x01, 0x07, 0x02, 0x05, 0x03, 0x0a, 0x04, 0x08, 0x05, 0x01, 0x06, 0x0c, 0x08,
    0x0e, 0x09, 0x0f, 0x0a, 0x0d, 0x0b, 0x0b, 0x0c, 0x09, 0x0d, 0x02, 0x0e, 0x03, 0x10, 0x00, 0x11,
};
struct PadTypeHandler {
    int type;
    void *fn1;
    void *fn2;
};
PadTypeHandler pad_type_handlers[8] = {
    { 1, 0, 0 },
    { 2, (void *)pad_update_analog_levels, 0 },
    { 3, 0, 0 },
    { 4, (void *)pad_update_digital_buttons, (void *)pad_update_vibration_levels },
    { 5, (void *)pad_update_buttons_and_axes, (void *)pad_update_vibration_levels },
    { 6, 0, 0 },
    { 7, (void *)pad_update_buttons_and_axes, (void *)pad_update_vibration_levels },
    { 0, 0, 0 },
};
extern "C" int pad_map_button_bits(int port, unsigned char *data, int len);
extern "C" void pad_buttons_update(void *dst, int src);
struct PadAxisSource {
    short id;
    unsigned char _unk_0x02[10];
    char state[60];
    unsigned short flags;
    short value;
};
extern "C" void pad_update_buttons_and_single_axis(PadAxisSource *src, int port, unsigned short *raw, int keep)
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

extern "C" void pad_set_port_value(int port, int value)
{
    pad_port_values[port] = value;
}

extern "C" void pad_update_vibration_levels(PadVibSource *src)
{
    int id = src->id;
    int port = id << 4;
    char *base = (char *)&g_pad_ports_state;
    int ofs = id * 8 + 24;
    PadVibEntry *e = (PadVibEntry *)(base + ofs);
    int cnt = e->motor_count;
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

extern "C" void pad_update_digital_buttons(PadAxisSource *src, int buttons)
{
    char *state = src->state;
    pad_buttons_update(state, pad_map_button_bits(buttons, pad_analog_button_bit_map, 16));
    src->flags = 0;
}
