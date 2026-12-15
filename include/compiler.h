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
