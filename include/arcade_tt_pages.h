#ifndef INCLUDE_ARCADE_TT_PAGES_H
#define INCLUDE_ARCADE_TT_PAGES_H

typedef struct ArcadeTimeTrialPreviewSprite { short x, y; unsigned char u, v; short clut, w, h; } ArcadeTimeTrialPreviewSprite;

typedef struct ArcadeTimeTrialChoicePanel { short width, pad; short height, unused; int data[4]; short timer, rest; } ArcadeTimeTrialChoicePanel;

typedef struct ArcadeTimeTrialChoiceState { char pad[1832]; struct ArcadeTimeTrialChoiceLabel labels[16]; struct ArcadeTimeTrialChoicePanel panels[16]; } ArcadeTimeTrialChoiceState;

#endif /* INCLUDE_ARCADE_TT_PAGES_H */
