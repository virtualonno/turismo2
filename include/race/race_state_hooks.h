#ifndef RACE_STATE_HOOKS_H
#define RACE_STATE_HOOKS_H

struct RaceTransformOrigin;
struct RaceTransformState;

void race_relocate_course_node_table(unsigned int arg1, unsigned int arg2);
void race_course_section_relocation_noop(unsigned int arg1, unsigned int arg2);
void race_relocate_model_lod_directory(unsigned int *directory, unsigned int base);
void race_relocate_course_offset_directory(unsigned int *directory, unsigned int base);


void race_setup_sector_gte_transform(struct RaceTransformOrigin *origin, struct RaceTransformState *state);

static __inline__ void reloc_s32(int *p, int base)
{
    *p += base;
}

static __inline__ void reloc_u32(unsigned int *p, unsigned int base)
{
    *p = *p + base;
}
#endif
