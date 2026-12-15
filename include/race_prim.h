#ifndef RACE_PRIM_H
#define RACE_PRIM_H

#define ADD_PRIM24(ot_p, pr) { \
    unsigned int _prev; \
    unsigned int _addr = (unsigned int)(pr) << 8; \
    __asm__("lwl %0, 2(%1)" : "=r"(_prev) : "r"(ot_p), "m"(*(unsigned int *)(ot_p))); \
    __asm__("swl %1, 2(%2)" : "=m"(*(unsigned int *)(ot_p)) : "r"(_addr), "r"(ot_p)); \
    __asm__("swl %1, 2(%2)" : "=m"(*(unsigned int *)(pr)) : "r"(_prev), "r"(pr)); \
}

#endif
