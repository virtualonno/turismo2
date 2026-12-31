#ifndef LIBPAD_DIRECT_H
#define LIBPAD_DIRECT_H

struct PadDir {
    int header[3];
    int reserved;
    struct PadDir *self;
    unsigned char port_state[28];
    unsigned char *buf;
    unsigned char controller_state[41];
    unsigned char align[6];
    /* opaque-witness: Sony libpad PadInfoDir internal per-controller state array. */
    unsigned char pad_info_tail[141];
};

extern struct PadDir *_padInfoDir;

#endif
