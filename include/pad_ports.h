#ifndef PAD_PORTS_H
#define PAD_PORTS_H

struct PadPorts {
    void *next;
    void *prev;
    void (*callback)(void);
    void *arg;
    struct PadVibSource *source[2];
    struct PadPortEntry entry[2];
    unsigned char raw[2][34];
};

#endif
