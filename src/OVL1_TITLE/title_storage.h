#ifndef TITLE_STORAGE_H
#define TITLE_STORAGE_H

/* Unit-local storage precedes the large COMMON buffers in the title overlay. */
#define TITLE_BSS __attribute__((section(".bss")))
#define TITLE_BSS8 __attribute__((section(".bss"), aligned(8)))

#endif
