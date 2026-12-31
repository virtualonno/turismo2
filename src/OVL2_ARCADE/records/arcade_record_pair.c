#include "arcade/arcade_record_pair.h"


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

    fifthSpec = (unsigned short)source->spec.mass_kg;
    dest->fifthSpec = fifthSpec;
    secondSpec = source->dyno.power_rpm;
    dest->secondSpec = secondSpec;
    firstSpec = source->dyno.max_power;
    dest->firstSpec = firstSpec;
    fourthSpec = source->dyno.torque_rpm;
    dest->fourthSpec = fourthSpec;
    thirdSpec = source->dyno.max_torque;
    dest->thirdSpec = thirdSpec;
}
