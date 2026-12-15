#include "runtime_ctors.h"

typedef void (*RuntimeLifecycleCallback)(void);
extern RuntimeLifecycleCallback g_runtime_dtor_list[];
static void (**nextGlobalDestructor)(void) = &g_runtime_dtor_list[1];

void runGlobalDestructors(void)
{
    for (; *nextGlobalDestructor; ) {
        nextGlobalDestructor += 1;
        (*(nextGlobalDestructor - 1))();
    }
}

extern RuntimeLifecycleCallback g_runtime_ctor_list[];
static int initialized __attribute__((section(".sbss")));

static void runGlobalConstructors(void)
{
    do {
        unsigned long constructorCount = (unsigned long)g_runtime_ctor_list[0];
        unsigned constructorIndex;
        if (constructorCount == (unsigned long)-1)
            for (constructorCount = 0; g_runtime_ctor_list[constructorCount + 1] != 0; constructorCount++);
        for (constructorIndex = constructorCount; constructorIndex >= 1; constructorIndex--)
            g_runtime_ctor_list[constructorIndex]();
    } while (0);
}

void __main(void)
{
    if (!initialized) {
        initialized = 1;
        runGlobalConstructors();
    }
}
