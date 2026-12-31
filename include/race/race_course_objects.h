#ifndef RACE_COURSE_OBJECTS_H
#define RACE_COURSE_OBJECTS_H

struct Offsets;

void race_render_visible_course_objects(unsigned int arg1, unsigned int arg2, unsigned int mask);
void race_relocate_course_offsets(struct Offsets *t, int base);

#endif
