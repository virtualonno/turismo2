#include "gt2_crt.h"

static void (**nextGlobalDestructor)(void) = &g_runtime_dtor_list[1];

void runGlobalDestructors(void)
{
    for (; *nextGlobalDestructor; ) {
        nextGlobalDestructor += 1;
        (*(nextGlobalDestructor - 1))();
    }
}

static int initialized __attribute__((section(".sbss")));

/* Entry 0 holds the constructor count, or -1 when the list is counted up to its
 * null terminator; constructors run last to first. */
#define DO_GLOBAL_CTORS_BODY                                              \
do {                                                                      \
    unsigned long nptrs = (unsigned long)g_runtime_ctor_list[0];          \
    unsigned i;                                                           \
    if (nptrs == (unsigned long)-1)                                       \
        for (nptrs = 0; g_runtime_ctor_list[nptrs + 1] != 0; nptrs++);    \
    for (i = nptrs; i >= 1; i--)                                          \
        g_runtime_ctor_list[i]();                                         \
} while (0)

static void runGlobalConstructors(void)
{
    DO_GLOBAL_CTORS_BODY;
}

void __main(void)
{
    if (!initialized) {
        initialized = 1;
        runGlobalConstructors();
    }
}
