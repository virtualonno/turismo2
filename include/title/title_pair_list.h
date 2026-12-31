#ifndef TITLE_PAIR_LIST_H
#define TITLE_PAIR_LIST_H

struct TitlePairList;

void title_read_range(struct TitlePairList *list, int *range, unsigned int index);
void title_read_pair(struct TitlePairList *list, int *values, unsigned int index);
void title_write_range(struct TitlePairList *list, int *range, unsigned int index);
void title_write_pair(struct TitlePairList *list, int *values, unsigned int index);

#endif
