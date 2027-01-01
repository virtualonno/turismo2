#ifndef SESSION_NAME_H
#define SESSION_NAME_H

#ifdef __cplusplus
extern "C" {
#endif

struct SessionCourse;

struct RaceRequest {
    unsigned char state;
    signed char issued;
};

char *copy_string_to_second_16byte_field(void *base, const char *src);
void set_session_course_by_name(struct SessionCourse *config, const unsigned char *text);

#ifdef __cplusplus
}
#endif

#endif
