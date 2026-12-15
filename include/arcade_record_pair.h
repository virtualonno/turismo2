#ifndef ARCADE_RECORD_PAIR_H
#define ARCADE_RECORD_PAIR_H

typedef struct {
    unsigned char pad_0x0[622];
    unsigned short fifthSpec;
    unsigned char pad_0x270[356];
    unsigned short firstSpec;
    unsigned short secondSpec;
    unsigned short thirdSpec;
    unsigned short fourthSpec;
} ArcadeSelectionSpecSource;

typedef struct {
    unsigned short firstSpec;
    unsigned short secondSpec;
    unsigned short thirdSpec;
    unsigned short fourthSpec;
    unsigned short fifthSpec;
} ArcadeSelectionSpecs;

int arcade_get_selection_id(unsigned char *arg);
void arcade_extract_selection_specs(ArcadeSelectionSpecSource *arg1, ArcadeSelectionSpecs *arg2);

#endif
