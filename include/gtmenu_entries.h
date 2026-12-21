#ifndef GTMENU_ENTRIES_H
#define GTMENU_ENTRIES_H

struct CarSettings { int words[33]; };
struct CarMenuEntry {
    int id, value;
    struct CarSettings settings;
    int category, price;
    unsigned short weight, torque, power;
    unsigned char colors[7];
    short status;
};
struct MenuList { short count; struct CarMenuEntry entries[100]; int extra; short selected; };
struct EntrySpec {
    unsigned char _unk_0x00[90];
    short weight;
    unsigned char _unk_0x5c[46];
    unsigned char category;
};

void gtmenu_init_car_entry(struct CarMenuEntry *entry, int id, int category, int value, struct CarSettings *settings, int price, int a, int b, unsigned char *colors);
void gtmenu_remove_car_entry(struct MenuList *list, int i);
int gtmenu_add_car_entry(struct MenuList *list, int id, int value, struct CarSettings *settings, int price, int a, int b, unsigned char *colors);
void gtmenu_move_car_entry(unsigned int base, int from, int to);
#endif
