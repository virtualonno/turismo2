#ifndef PAD_PORTS_H
#define PAD_PORTS_H

struct PadVibSource;

struct PadPortEntry {
    unsigned char align_pending;
    unsigned char act_count;
    unsigned char act[6];
};

struct PadPorts {
    void *next;
    void *prev;
    void (*callback)(void);
    void *arg;
    struct PadVibSource *source[2];
    struct PadPortEntry entry[2];
    unsigned char raw[2][34];
};

#ifdef __cplusplus
extern "C" {
#endif

extern struct PadPorts g_pad_ports_state;

#ifdef __cplusplus
}
#endif

#endif
