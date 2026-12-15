#ifndef TITLE_H
#define TITLE_H

struct TitleTask {
    char pad[20];
    int state;
    int param;
};

struct TitleEntryContext {
    char pad[452];
    struct TitleTask *task;
};

#endif
