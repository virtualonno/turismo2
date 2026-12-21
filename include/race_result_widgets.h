#ifndef INCLUDE_RACE_RESULT_WIDGETS_H
#define INCLUDE_RACE_RESULT_WIDGETS_H

typedef struct RacePreviewScreenBlock { int words[26]; } RacePreviewScreenBlock;

typedef struct RacePreviewRenderScratch { struct RacePreviewScreenBlock block; unsigned int *next, *end; int x, y; unsigned char _unk_0x78[800]; signed char state, mask; unsigned int a, b, tri, quad; unsigned short u, v; } RacePreviewRenderScratch;

typedef struct RaceStripTexturedQuad { unsigned int color0; short x0, y0; unsigned char u0, v0; unsigned short attr0; unsigned int color1; short x1, y1; unsigned char u1, v1; unsigned short attr1; unsigned int color2; short x2, y2; unsigned char u2, v2; unsigned short attr2; unsigned int color3; short x3, y3; unsigned char u3, v3; unsigned short attr3; } RaceStripTexturedQuad;

typedef struct RaceValueLabelSlot { int attempts[5]; int value; int rest[4]; } RaceValueLabelSlot;

typedef struct RaceResultGaugePanel { short width, height; short style; unsigned char _unk_0x06[2]; int colors[4]; short transitionFrame; unsigned char _unk_0x1a[2]; } RaceResultGaugePanel;

typedef struct RaceValuePanelState { RaceResultGaugePanel panel; RaceValueLabelSlot slot; int value, tint; short frame; unsigned short flags; } RaceValuePanelState;

typedef struct RaceLapTimeNumberItem { int name; short value; } RaceLapTimeNumberItem;

typedef struct RaceLapTimeNumberStyle { int label; int number; short x, y, width, height; void *font; } RaceLapTimeNumberStyle;

typedef struct RaceSplitTextModeBits { unsigned int low:21, mode:2, high:9; } RaceSplitTextModeBits;

#endif /* INCLUDE_RACE_RESULT_WIDGETS_H */
