#ifndef CD_POSITION_H
#define CD_POSITION_H

#include <sys/types.h>
#include <libcd.h>

int cd_position_to_lba(CdlLOC *pos);
CdlLOC *cd_lba_to_position(int i, CdlLOC *pos);

#endif
