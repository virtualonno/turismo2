#ifndef TITLE_ENTRY_H
#define TITLE_ENTRY_H

struct TitleEntry {
    int words[2];
    char *data;
};

void drawScreenTransitionLabelsAndItems(unsigned long* ot);

#endif
