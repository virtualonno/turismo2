#ifndef TIMED_STATE_H
#define TIMED_STATE_H

extern unsigned char g_keyboardCharacters[12][16];
extern unsigned char g_keyboardKeyBackgroundColor[];
extern unsigned char g_keyboardKeyOpeningColor[];
extern unsigned char g_keyboardFadeBlack[];

struct KeyEntry;

int drawTransitionScreenDetail(struct KeyEntry *detail, unsigned long *draw);
void openTextEntryKeyboard(struct KeyEntry *);
void closeTextEntryKeyboard(struct KeyEntry *);

#endif
