#ifndef INCLUDE_ARCADE_TT_CHOICE_TYPES_H
#define INCLUDE_ARCADE_TT_CHOICE_TYPES_H

typedef struct ArcadeTTSplitResults { unsigned char _unk_0x00[2]; short total, count, selected; unsigned char rows[10][20]; unsigned char player[20]; } ArcadeTTSplitResults;

typedef struct ArcadeTTChoiceLabel { int font[3]; unsigned short flags, unused; int field, color, rest[2]; char value, tail[7]; } ArcadeTTChoiceLabel;

typedef struct ArcadeTTChoicePanel { short width; unsigned char _unk_0x02[2]; short height, unused; int data[4]; short timer, rest; } ArcadeTTChoicePanel;

typedef struct ArcadeTTChoiceState { unsigned char _unk_0x00[1832]; ArcadeTTChoiceLabel labels[16]; ArcadeTTChoicePanel panels[16]; } ArcadeTTChoiceState;

typedef struct ArcadeTTTextContext { int font[3]; unsigned int flags, draw, color; unsigned char _unk_0x18[4]; unsigned char mode; } ArcadeTTTextContext;

typedef struct ArcadeTTSplitListState { char pad0[20]; short duration; char pad16[14]; short elapsed, visibility; } ArcadeTTSplitListState;

typedef struct ArcadeTTCourseRecord { unsigned int time; char pad4[12]; unsigned short speed; char pad12[6]; char name[12]; } ArcadeTTCourseRecord;

typedef struct ArcadeTTPreviewIcon { short kind, count; void *value; char flag, mode; } ArcadeTTPreviewIcon;

typedef struct ArcadeTTPreviewSprite { short x, y; unsigned char u, v; short clut, w, h; } ArcadeTTPreviewSprite;

#endif /* INCLUDE_ARCADE_TT_CHOICE_TYPES_H */
