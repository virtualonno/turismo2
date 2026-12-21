#ifndef INCLUDE_RACE_LICENSE_UI_H
#define INCLUDE_RACE_LICENSE_UI_H

typedef struct LicenseTestCarInfo { char name[64]; short power, type; } LicenseTestCarInfo;

typedef struct LicenseGroupAwardFlags { char first; unsigned char _unk_0x01[43]; char second; } LicenseGroupAwardFlags;

typedef struct LicenseChoiceTextSlot { int font[3]; unsigned short flags, unused; int field, color, rest[2]; char value, tail[7]; } LicenseChoiceTextSlot;

typedef struct LicenseRankBorderPolyline { unsigned int color; short x0, y0, x1, y1, x2, y2, x3, y3, x4, y4; } LicenseRankBorderPolyline;

typedef struct LicenseInstructionLineState { unsigned char _unk_0x00[1244]; char *label[8]; short count; } LicenseInstructionLineState;

typedef struct LicenseTestResultMode { unsigned char _unk_0x00[4]; int mode; } LicenseTestResultMode;

typedef struct LicenseInstructionRecord { unsigned short main; short count; unsigned short lines[8]; } LicenseInstructionRecord;

typedef struct LicenseRankStripSlot { char attempts, icon; char data[162]; } LicenseRankStripSlot;

typedef struct LicenseRankSpritePacket { unsigned int xy, uv, size; } LicenseRankSpritePacket;

typedef struct LicenseTestInfo { short type; int values[3]; char name[32]; char label[32]; } LicenseTestInfo;

typedef struct LicenseChoiceLabel { int font[3]; unsigned short flags, unused; int field, color, rest[2]; char value, tail[7]; } LicenseChoiceLabel;

typedef struct LicenseChoicePanel { int packedDimensions; short height, unused; int data[4]; short timer, rest; } LicenseChoicePanel;

typedef struct LicenseChoiceState { unsigned char _unk_0x00[504]; LicenseChoiceLabel labels[8]; LicenseChoicePanel panels[8]; } LicenseChoiceState;

typedef struct LicenseInstructionLines { unsigned char _unk_0x00[1244]; char *label[8]; short count; } LicenseInstructionLines;

typedef struct LicenseRankSprite { unsigned int xy, uv, size; } LicenseRankSprite;

typedef struct LicenseRankIcon { unsigned int uv, size; unsigned short page; unsigned char _unk_0x0a[2]; } LicenseRankIcon;

#endif /* INCLUDE_RACE_LICENSE_UI_H */
