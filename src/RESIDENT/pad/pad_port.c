#include "psx_thunks.h"
#include "gt2_config.h"
#include <sys/types.h>
#include <libpad.h>
#include "pad/pad_buttons.h"
#include "runtime/runtime_hooks.h"
#include "render/display_state.h"
#include "runtime/vsync_list.h"
#include "pad/pad_ports.h"

struct PadPorts g_pad_ports_state;
void pad_ports_vsync_callback(void);

PSX_ENTRY_pad_ports_start();
static void pad_ports_start_body(struct PadPorts *ports);
static void pad_ports_start_body(struct PadPorts *ports)
{
    ports->callback = pad_ports_vsync_callback;
    ports->arg = (void *)0x10000;
    ports->source[0] = 0;
    ports->source[1] = 0;
    vsync_list_add(&g_display_vsync_state.list, (struct VsyncHook *)ports);
    PadStartCom();
}

struct PadMappingSource;
static void pad_port_refresh_actuator_count(struct PadPorts *ports, int port);
void pad_source_poll(struct PadMappingSource *source);

PSX_ENTRY_pad_ports_vsync_callback();
static void pad_ports_vsync_body(struct PadPorts *ports);
static void pad_ports_vsync_body(struct PadPorts *ports)
{
    pad_port_refresh_actuator_count(ports, 1);
    pad_source_poll((struct PadMappingSource *)ports->source[1]);
    pad_port_refresh_actuator_count(ports, 0);
    pad_source_poll((struct PadMappingSource *)ports->source[0]);
}

static void pad_port_refresh_actuator_count(struct PadPorts *ports, int port)
{
    struct PadPortEntry *e = &ports->entry[port];
    int pad_id = port << 4;
    int previous_count = e->act_count;
    int current_count = previous_count;

    switch (PadGetState(pad_id)) {
    case PadStateDiscon:
    case PadStateFindPad:
        previous_count = -1;
        current_count = 0;
        break;
    case PadStateFindCTP1:
        current_count = 1;
        break;
    case PadStateStable:
        current_count = PadInfoAct(pad_id, -1, 0);
        break;
    }
    e->act_count = current_count;
    e->align_pending |= (previous_count != current_count);
}

static struct PadVibSource *pad_port_exchange_source(struct PadPorts *ports, unsigned int port, struct PadVibSource *src)
{
    struct PadVibSource **slot = &ports->source[port];
    struct PadVibSource *previous_source;

    if (port >= 2)
        return 0;
    previous_source = *slot;
    *slot = src;
    return previous_source;
}

struct PadMappingSource;

struct PadMapping {
    int type;
    void (*read)(struct PadMappingSource *, int, unsigned short *, int);
    void (*update)(struct PadMappingSource *);
};

struct PadMappingSource {
    short id;
#if !GT2_PAD_TRACKS_CONNECTION
    short type;
#else
    unsigned char type, connected;
#endif
    struct PadMapping *mappings;
    char previous_source_storage[4];
    struct PadButtons buttons;
    unsigned short flags;
    short axis[8];
    short vibration[4];
};

void pad_port_push_source(struct PadVibSource *src, unsigned port, unsigned mapping_table_address)
{
    struct Source {
        short id;
        char type, connected;
        unsigned mapping_table_address;
        struct PadVibSource *previous;
        struct PadButtons buttons;
        unsigned char pad_source_vibration_state[18];
        short levels[4];
    } *s = (struct Source *)src;
    short *levels;
    pad_buttons_init(&s->buttons);
    levels = s->levels;
    levels[0] = 0;
    levels[1] = 0;
    levels[2] = 0;
    levels[3] = 0;
    s->mapping_table_address = mapping_table_address;
    s->id = port;
#if GT2_PAD_TRACKS_CONNECTION
    s->type = 0;
    s->connected = 1;
#endif
    s->previous = pad_port_exchange_source(&g_pad_ports_state, port, src);
}

static struct PadMapping *pad_source_find_mapping(struct PadMappingSource *source);
void pad_port_pop_source(struct PadMappingSource *source)
{
    short *levels = source->vibration;
    int saved_irq_state;
    struct PadMapping *map;

    levels[0] = 0;
    levels[1] = 0;
    levels[2] = 0;
    levels[3] = 0;
    saved_irq_state = irq_critical_lock(0);
    map = pad_source_find_mapping(source);
    if (map && map->update)
        map->update(source);
    pad_port_exchange_source(&g_pad_ports_state, source->id, *(struct PadVibSource **)source->previous_source_storage);
    irq_critical_lock(saved_irq_state);
}

static struct PadMapping *pad_source_find_mapping(struct PadMappingSource *source)
{
    struct PadPorts *ports = &g_pad_ports_state;
    struct PadMapping *map = source->mappings;
    int port_index = source->id;
    unsigned char *raw = ports->raw[port_index];
    int type = raw[1];
    type >>= 4;
    if (raw[0])
        type = 0;
    if (map) {
        do {
            if (type == map->type)
                return map;
        } while ((map++)->type);
    }
    return 0;
}

#if GT2_PAD_TRACKS_CONNECTION
#define PAD_DECODE_RAW_TYPE(var, raw_val) \
    var = (raw_val); \
    var &= 255; \
    var >>= 4
#define PAD_SET_CONNECTED(src, t) ((src)->connected = (t) != 0)
#define PAD_INVOKE_READ(fn, src, btn, ax, unch) (fn)((src), (btn), (ax), (unch))
#else
#define PAD_DECODE_RAW_TYPE(var, raw_val) \
    var = (raw_val); \
    var >>= 4
#define PAD_SET_CONNECTED(src, t) ((void)0)
#define PAD_INVOKE_READ(fn, src, btn, ax, unch) (fn)((src), (btn), (ax), (unch) != 0)
#endif

enum {
    PAD_DEVICE_NONE = 0,
    PAD_DEVICE_MOUSE = 1,
    PAD_DEVICE_NEGCON = 2,
    PAD_DEVICE_KONAMI_GUN = 3,
    PAD_DEVICE_DIGITAL = 4,
    PAD_DEVICE_ANALOG_STICK = 5,
    PAD_DEVICE_GUNCON = 6,
    PAD_DEVICE_ANALOG_PAD = 7,
    PAD_DEVICE_JOGCON = 14
};

void pad_source_poll(struct PadMappingSource *source)
{
    unsigned char *raw, *data;
    signed char *signed_data;
    int type, buttons, type_unchanged;
    union { unsigned int word[4]; unsigned short axis[8]; } sample;
    struct PadPorts *ports;
    int status;
    struct PadMapping *map;
    void (*read)(struct PadMappingSource *, int, unsigned short *, int);
    void (*update)(struct PadMappingSource *);
    if (!source)
        return;
    ports = &g_pad_ports_state;
    raw = ports->raw[source->id];
    PAD_DECODE_RAW_TYPE(type, raw[1]);
    status = raw[0];
    if (status) type = PAD_DEVICE_NONE;
    buttons = 0;
    data = raw + 2;
    signed_data = (signed char *)data;


    { unsigned int *p = sample.word; p[0] = 0; p[1] = 0; p[2] = 0; p[3] = 0; }
    if (!status) buttons = (data[0] | data[1] << 8) ^ 0xffff;
    switch (type) {
    case PAD_DEVICE_MOUSE: {
        int x, y;
        x = signed_data[2]; y = signed_data[3];
        sample.axis[0] = x; sample.axis[1] = y; break;
    }
    case PAD_DEVICE_GUNCON: {
        int x, y;
        int x_high = signed_data[3], x_low = data[2], y_low = data[4], y_high = signed_data[5];
        x = (x_high * 256) | x_low; y = (y_high * 256) | y_low;
        sample.axis[0] = x; sample.axis[1] = y; break;
    }
    case PAD_DEVICE_NEGCON: case PAD_DEVICE_ANALOG_STICK: case PAD_DEVICE_ANALOG_PAD: {
        int x, y, z, w;
        x = data[2]; y = data[3]; z = data[4]; w = data[5];
        sample.axis[0] = x; sample.axis[1] = y; sample.axis[2] = z; sample.axis[3] = w; break;
    }
    case PAD_DEVICE_JOGCON: {
        int x, y;
        x = data[2] | data[3] << 8; y = data[4];
        sample.axis[0] = x; sample.axis[1] = y; break;
    }
    case PAD_DEVICE_KONAMI_GUN: case PAD_DEVICE_DIGITAL: break;
    default: buttons = type = PAD_DEVICE_NONE;
    }
    type_unchanged = source->type == type;
    PAD_SET_CONNECTED(source, type);
    source->type = type;
    map = pad_source_find_mapping(source);
    update = 0;
    read = 0;
    if (map) { read = map->read; update = map->update; }
    if (!read) { pad_buttons_update(&source->buttons, 0); source->flags = 0; }
    else PAD_INVOKE_READ(read, source, buttons, sample.axis, type_unchanged);
    if (update) update(source);
    if (--source->vibration[3] == -1) {
        short *vibration_levels = source->vibration;
        vibration_levels[0] = 0; vibration_levels[1] = 0; vibration_levels[2] = 0; vibration_levels[3] = 0;
    }
}
