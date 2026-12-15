#ifndef TITLE_ENTRY_CALLBACKS_H
#define TITLE_ENTRY_CALLBACKS_H

typedef int (*TitleCallback)(int, void *, int);

typedef struct TitleRecord {
    short x;
    short y;
    short w;
    short pad6;
    signed char count;
    signed char index;
    short unkA;
    short unkC;
    signed char unkE;
    signed char unkF, inputDisabled, skipInputOnce;
    TitleCallback callback;
    void *context;
} TitleRecord;

void title_record_set_callback(TitleRecord *rec, TitleCallback callback, void *context);
void title_record_start_fade_in(TitleRecord *rec);
int title_record_handle_input(TitleRecord *rec, char *pad, char *secondary_input, int flag);
void title_record_draw(short *rec, int ot);


void title_record_start_fade_out(TitleRecord *rec);
#endif
