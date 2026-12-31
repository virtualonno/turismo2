#include "title_ui/title_bar_style.h"
#include "title/title_pair_list.h"

struct TitlePairList {
    unsigned short header[4];
    unsigned short pairs[3][2];
};

void title_read_range(struct TitlePairList *list, int *range, unsigned int index)
{
    if (index == 0) {
        int left = list->header[1];
        int right = list->header[2];
        int value = list->header[3];
        int center = (left + right) >> 1;
        range[0] = center;
        range[1] = value - center;
        range[2] = right - center;
        title_set_range_limits(range, 255, 0);
    }
}

void title_read_pair(struct TitlePairList *list, int *values, unsigned int index)
{
    if (--index < 3) {
        int a = list->pairs[index][1];
        int b = list->pairs[index][0];
        values[0] = a;
        values[1] = b;
        title_clamp_pair_values(values);
    }
}

void title_write_range(struct TitlePairList *list, int *range, unsigned int index)
{
    if (index == 0) {
        int a, b;
        a = range[0]; b = range[1]; list->header[0] = a - b;
        a = range[0]; b = range[2]; list->header[1] = a - b;
        a = range[0]; b = range[2]; list->header[2] = a + b;
        a = range[0]; b = range[1]; list->header[3] = a + b;
    }
}

void title_write_pair(struct TitlePairList *list, int *values, unsigned int index)
{
    if (--index < 3) {
        int a = values[1];
        int b;
        list->pairs[index][0] = a;
        b = values[0];
        list->pairs[index][1] = b;
    }
}
