#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

#include "race/race_course_pack.h"
#include "car/race_car_simulation.h"
#include "race/race_state_hooks.h"

static void relocate_course_offset_table(struct CourseOffsetTable *offsetTable, int base)
{
    int offsetIndex = 0;

    for (;;) {
        int *p;

        if (offsetIndex >= offsetTable->count)
            break;
        p = (int *)(offsetIndex * 4 + (int)offsetTable);
        p++;
        *p += base;
        offsetIndex++;
    }
}

static __inline__ void reloc_u32(unsigned int *p, unsigned int base)
{
    *p += base;
}

void race_relocate_course_pack(struct CoursePack *pack)
{
    unsigned int base = (unsigned int)pack;
    int sectionIndex = 0;

    pack->courseNodeTableAddress += base;
    pack->squareTableDirectoryAddress += base;
    pack->courseOffsetDirectoryAddress += base;
    pack->offsetTableAddress += base;
    while (1) {
        if (sectionIndex >= 33)
            break;
        reloc_u32(&pack->table[sectionIndex], base);
        sectionIndex++;
    }
    pack->section_table_address += base;
    race_relocate_course_node_table(pack->courseNodeTableAddress, base);
    race_relocate_model_lod_directory((unsigned int *)pack->squareTableDirectoryAddress, base);
    race_relocate_course_offset_directory((unsigned int *)pack->courseOffsetDirectoryAddress, base);
    for (sectionIndex = 0; sectionIndex < 33; sectionIndex++) {
        race_course_section_relocation_noop(pack->table[sectionIndex], base);
    }
    relocate_course_offset_table((struct CourseOffsetTable *)pack->offsetTableAddress, base);
    race_setup_course_section20(pack->section_table_address);
}

int *race_load_tim_pack(int *pack)
{
    int remainingImages = *pack++;
    for (;;) {
        if (!remainingImages--) return pack;
        pack = (int *)(((u_long)upload_tim_to_vram((unsigned char *)pack, 0, 0) + 3) & ~3);
    }
}
