#ifndef ICON_H
#define ICON_H

struct Icon {
    unsigned int uv;
    union { unsigned int size; struct { short w, h; } dim; } extent;
    unsigned short page;
};

#endif
