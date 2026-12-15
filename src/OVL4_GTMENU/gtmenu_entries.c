#include "engine_curve.h"
#include "gtmenu_entries.h"
#include "psx_scratchpad.h"
#include <string.h>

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
    char pad[90];
    short weight;
    char pad2[46];
    unsigned char category;
};
extern void buildCarSettingsFromRecord(void *, void *);

extern char *get_car_variant_trailing_data(int id);
extern unsigned int crt_strcmp(const char *a, const char *b);

/* Build a stable index order by category name without moving the underlying car entries. */
void gtmenu_build_category_name_order(struct MenuList *list, short *order)
{
    int offset;
    int i, j, lo, hi, mid;
    int n = 0;
    char *name;

    i = 0;
    offset = 0;
    for (;;) {
        if (i >= list->count)
            return;
        name = get_car_variant_trailing_data(((struct CarMenuEntry *)(offset + (int)list->entries))->category);
        lo = 0;
        hi = n;
        mid = n;
        if (n > 0) {
            for (;;) {
                mid = (hi + lo) >> 1;
                if ((int)crt_strcmp(name, get_car_variant_trailing_data(((struct CarMenuEntry *)(order[mid] * sizeof(struct CarMenuEntry) + (int)list->entries))->category)) < 0) {
                    if (lo == mid)
                        break;
                    hi = mid;
                } else {
                    if (lo == mid) {
                        mid = hi;
                        break;
                    }
                    lo = mid;
                }
            }
        }
        for (j = n; j > mid; j--)
            order[j] = order[j - 1];
        order[mid] = i;
        n++;
        offset += sizeof(struct CarMenuEntry);
        i++;
    }
}

void gtmenu_init_car_entry(struct CarMenuEntry *entry, int id, int category, int value,
                   struct CarSettings *settings, int price, int powerFlag15, int powerFlag14, unsigned char *colors)
{
    struct EntrySpec *spec = PSX_SCRATCH(struct EntrySpec);
    unsigned short *dyno = PSX_SCRATCH_AT(unsigned short, 0x1c0);
    int p, w;
    int i;
    buildCarSettingsFromRecord(settings, spec);
    compute_car_max_power(spec, dyno);
    entry->id = id;
    entry->category = category;
    entry->value = value;
    entry->settings = *settings;
    entry->price = price;
    for (i = 0; i < 7; i++) entry->colors[i] = 0;
    if (colors) {
        for (i = 0; i < 7; i++) entry->colors[i] = colors[i];
    }
    p = entry->power & 0xc000;
    p |= dyno[0];
    entry->power = p;
    entry->torque = dyno[2];
    w = entry->weight & 0xe000;
    w |= spec->weight;
    entry->weight = w;
    entry->weight = (entry->weight & 0x1fff) | (spec->category << 13);
    entry->power = (entry->power & 0x7fff) | ((unsigned)powerFlag15 << 15);
    entry->power = (entry->power & 0xbfff) | ((unsigned)powerFlag14 << 14);
    entry->status = 0;
}

void gtmenu_remove_car_entry(struct MenuList *list, int i)
{
    if (list->selected == i)
        list->selected = -1;
    if (list->selected > i)
        list->selected--;
    while (1) {
        int last = list->count - 1;
        if (i >= last)
            break;
        list->entries[i] = list->entries[i + 1];
        i++;
    }
    list->count--;
}

int gtmenu_add_car_entry(struct MenuList *list, int id, int value, struct CarSettings *settings,
                  int price, int powerFlag15, int powerFlag14, unsigned char *colors)
{
    if (list->count >= 100)
        return 0;
    gtmenu_init_car_entry(&list->entries[list->count], id, id, value, settings, price, powerFlag15, powerFlag14, colors);
    list->count++;
    return 1;
}

char *get_car_variant_trailing_data(int id);
struct CarNameEntry { int id; char name[68]; };
struct CarNameList { short count; struct CarNameEntry entries[1]; };
struct CarIdEntry { int id; int rest[4]; };
struct CarIdList { signed char count; struct CarIdEntry entries[1]; };
/* Moving the selected entry assigns its destination index. Moving another entry earlier increments selections in the displaced range; the reverse move has no corresponding decrement here. */
void gtmenu_move_car_entry(unsigned int base, int from, int to)
{
    struct MenuList *list = (struct MenuList *)base;
    struct CarMenuEntry entry = list->entries[from];
    int i;

    if (to < from) {
        for (i = from - 1; i >= to; i--)
            list->entries[i + 1] = list->entries[i];
    } else {
        for (i = from; i < to; i++)
            list->entries[i] = list->entries[i + 1];
    }
    list->entries[to] = entry;
    if (list->selected >= 0) {
        if ((list->selected < from) & (list->selected >= to))
            list->selected++;
        else if (list->selected == from)
            list->selected = to;
    }
}

void gtmenu_build_car_name_list(struct CarNameList *list, struct CarIdList *src, int extra)
{
    int n = src->count;
    int i = 0;

    while (1) {
        struct CarIdEntry *s;
        if (i >= n)
            break;
        s = &src->entries[i];
        list->entries[i].id = s->id;
        strcpy(list->entries[i].name, get_car_variant_trailing_data(list->entries[i].id));
        i++;
    }
    list->entries[n].id = extra;
    strcpy(list->entries[n].name, get_car_variant_trailing_data(list->entries[n].id));
    list->count = n + 1;
}
