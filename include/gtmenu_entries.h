#ifndef GTMENU_ENTRIES_H
#define GTMENU_ENTRIES_H

struct CarMenuEntry;
struct CarSettings;
struct MenuList;

void gtmenu_init_car_entry(struct CarMenuEntry *entry, int id, int category, int value, struct CarSettings *settings, int price, int a, int b, unsigned char *colors);
void gtmenu_remove_car_entry(struct MenuList *list, int i);
int gtmenu_add_car_entry(struct MenuList *list, int id, int value, struct CarSettings *settings, int price, int a, int b, unsigned char *colors);


struct CarMenuEntry;
struct CarSettings;
struct MenuList;

void gtmenu_move_car_entry(unsigned int base, int from, int to);
#endif
