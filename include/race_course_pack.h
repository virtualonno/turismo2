#ifndef RACE_COURSE_PACK_H
#define RACE_COURSE_PACK_H

struct CoursePack;

void race_relocate_course_pack(struct CoursePack *pack);
int *race_load_tim_pack(int *pack);

#endif
