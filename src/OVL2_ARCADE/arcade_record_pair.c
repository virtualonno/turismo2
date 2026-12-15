#include "arcade_record_pair.h"


int arcade_get_selection_id(unsigned char *arg)
{
    int ret = 0;

    switch (arg[670]) {
    case 0:
        ret = 1;
        break;
    case 3:
        ret = 3;
        break;
    case 2:
        ret = 2;
        break;
    case 4:
        ret = 4;
        break;
    }
    return ret;
}

void arcade_extract_selection_specs(ArcadeSelectionSpecSource *source, ArcadeSelectionSpecs *dest)
{
    unsigned short fifthSpec;
    unsigned short secondSpec;
    unsigned short firstSpec;
    unsigned short fourthSpec;
    unsigned short thirdSpec;

    fifthSpec = source->fifthSpec;
    dest->fifthSpec = fifthSpec;
    secondSpec = source->secondSpec;
    dest->secondSpec = secondSpec;
    firstSpec = source->firstSpec;
    dest->firstSpec = firstSpec;
    fourthSpec = source->fourthSpec;
    dest->fourthSpec = fourthSpec;
    thirdSpec = source->thirdSpec;
    dest->thirdSpec = thirdSpec;
}
