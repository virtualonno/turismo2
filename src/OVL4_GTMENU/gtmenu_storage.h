#ifndef GTMENU_STORAGE_H
#define GTMENU_STORAGE_H

/* The menu's module-local work areas precede the large COMMON buffers.
 * Keep cross-unit names visible without turning them into more commons. */
#define GTMENU_BSS __attribute__((section(".bss")))
#define GTMENU_BSS8 __attribute__((section(".bss"), aligned(8)))

struct GTMenuStateBox {
    short count;
    short selected;
    int value;
};

struct BattleCarStats {
    short power, weight;
    signed char racing_flag;
};

struct MenuEvent {
    unsigned int value;
    unsigned int prizes[6];
    unsigned short flags;
    short limit;
    unsigned short first;
    unsigned char count;
};

#define GTMENU_ITEM_BUFFER_WORDS (0xc00 / sizeof(unsigned int))

#endif
