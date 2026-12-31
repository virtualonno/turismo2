#ifndef GT2_CRT_H
#define GT2_CRT_H

#ifdef __cplusplus
extern "C" {
#endif

extern const unsigned char g_libgcc_clz_table[256];
extern void (*g_runtime_ctor_list[2])(void);
extern void (*g_runtime_dtor_list[2])(void);

int crt_strlen(const char *text);
unsigned int crt_strcmp(const char *lhs, const char *rhs);
char *crt_strcat(char *dest, const char *src);
unsigned int crt_memcpy(void *dst, const void *src, unsigned int size);
int crt_memcmp(const unsigned char *lhs, const unsigned char *rhs, int count);
extern int crt_strncasecmp(const signed char *lhs, const signed char *rhs, unsigned int count);
extern char *crt_strncpy_no_pad(char *dst, const char *src, int limit);
int crt_vsprintf_put_char(int ch);
unsigned int compute_data_checksum(const unsigned char *data, unsigned int size);
unsigned int jis_to_shift_jis(int jis);
void __main(void);
extern void runGlobalDestructors(void);

#ifdef __cplusplus
}
#endif

#endif
