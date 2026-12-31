#include "gt2_crt.h"
void _exit(int status) __attribute__((noreturn));

void crt_exit(int status)
{
    runGlobalDestructors();
    _exit(status);
}
