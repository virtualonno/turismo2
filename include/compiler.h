#ifndef GT2_COMPILER_H
#define GT2_COMPILER_H

/* Language and linkage portability macros for C and C++ translation units. */

#ifdef __GNUC__
#define GT2_INLINE static __inline__
#define GT2_PACKED __attribute__((packed))
#define GT2_ALIGNED(n) __attribute__((aligned(n)))
#else
#define GT2_INLINE static
#define GT2_PACKED
#define GT2_ALIGNED(n)
#endif

/* The retail compiler uses the original common tentative-definition attribute. */
#define PSX_COMMON __attribute__((common))

/* Address-valued APIs in the original code use 32-bit PS-X addresses. */
#define GT2_ADDR(value) ((unsigned int)(unsigned long)(value))
#define GT2_ARCADE_RESULT_SUFFIX ((char *)0x132485)
#define CD_STREAM_SELF_ADDR(sequence) ((unsigned int)&(sequence)[1])
#define MIPS_MULTU_HILO(hi, lo, a, b) \
    __asm__ ("multu %2, %3" : "=h"(hi), "=l"(lo) : "d"(a), "d"(b))

#ifdef __cplusplus
#define GT2_EXTERN_C extern "C"
#define GT2_EXTERN_C_BEGIN extern "C" {
#define GT2_EXTERN_C_END }
#else
#define GT2_EXTERN_C extern
#define GT2_EXTERN_C_BEGIN
#define GT2_EXTERN_C_END
#endif

#endif /* GT2_COMPILER_H */
