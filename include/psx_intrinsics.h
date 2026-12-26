/* MIPS R3000A and PlayStation low-level hardware primitives. */
#ifndef PSX_INTRINSICS_H
#define PSX_INTRINSICS_H

#define PSX_STR_(x)             #x
#define PSX_XSTR_(x)            PSX_STR_(x)

/* Read the live MIPS stack pointer ($sp / $29). */
#define PSX_READ_SP(dst) \
    __asm__ volatile ("move %0, $29" : "=r"(dst))

/* Save the old stack pointer in $v1 ($3) and install the coroutine stack in
 * the instruction immediately after jal. The callee must longjmp to the caller
 * context; a normal return would leave $sp on the coroutine stack. */
#define PSX_START_INFLATE(new_sp) \
    __asm__ volatile (".set noreorder\n\t" \
                      "addu $3, $sp, $0\n\t" \
                      "jal inflate_stream_worker\n\t" \
                      "addu $sp, %0, $0\n\t" \
                      ".set reorder" : : "r"(new_sp) : "$3")

/* Asynchronous 32-bit MIPS hardware multiply/divide overlapped with CPU or GTE
 * work; collect results with MIPS_MFLO / MIPS_MFHI.
 * - `div $0, a, b` uses the 3-operand form to suppress the divide-by-zero
 *   `break 7` trap expansion (unchecked signed division).
 * - HI/LO lifetime: no intervening multiply, divide, 64-bit arithmetic, or
 *   call may run between a *_START macro and its matching MIPS_MFLO/MIPS_MFHI. */
#ifndef MIPS_DIV_START
#define MIPS_DIV_START(a, b) \
    __asm__ volatile ("div $0, %0, %1" : : "r"(a), "r"(b))
#define MIPS_MULT_START(a, b) \
    __asm__ volatile ("mult %0, %1" : : "r"(a), "r"(b) : "hi", "lo")
#define MIPS_MULTU_START(a, b) \
    __asm__ volatile ("multu %0, %1" : : "r"(a), "r"(b) : "hi", "lo")
#define MIPS_MFLO(q) \
    __asm__ volatile ("mflo %0" : "=r"(q))
#define MIPS_MFHI(h) \
    __asm__ volatile ("mfhi %0" : "=r"(h))
#define MIPS_MFHI_INOUT(h) \
    __asm__ volatile ("mfhi %0" : "+r"(h))
#define MIPS_DIVMOD(a, b, q, r) \
    __asm__ volatile ("div $0, %2, %3\n\tmflo %1\n\tmfhi %0" \
        : "=r"(r), "=r"(q) : "r"(a), "r"(b) : "hi", "lo", "memory")
#define MIPS_DIV_INPLACE(q, d) \
    __asm__ ("div $0, %1, %2\n\tmflo %0" \
        : "=r"(q) : "0"(q), "r"(d) : "memory")
#define MIPS_MULTU_HILO(hi, lo, a, b) \
    __asm__ ("multu %2, %3" : "=h"(hi), "=l"(lo) : "d"(a), "d"(b))
#endif

/* 24-bit GPU ordering-table tag splice: links primitives through the low three
 * bytes of each word-aligned PS1 tag via lwl/swl at byte +2, preserving the
 * upper word-count byte.
 * - Suffix `_V` adds `volatile`; `_O` uses offsettable `2+%` memory operands;
 *   `_M` takes an lvalue designating the tag's byte +2 directly.
 * - Callers must pass side-effect-free ot/prim expressions. */
#define PSX_OT_GET_TAG(dst, ptr) \
    __asm__ ("lwl %0, 2(%1)" \
        : "=r"(dst) : "r"(ptr), "m"(*(const unsigned int *)(unsigned long)(ptr)))
#define PSX_OT_SET_TAG(ptr, shifted) \
    __asm__ ("swl %1, 2(%2)" \
        : "=m"(*(unsigned int *)(unsigned long)(ptr)) : "r"(shifted), "r"(ptr))
#define PSX_OT_GET_TAG_V(dst, ptr) \
    __asm__ volatile ("lwl %0, 2(%1)" \
        : "=r"(dst) : "r"(ptr), "m"(*(const unsigned int *)(unsigned long)(ptr)))
#define PSX_OT_SET_TAG_V(ptr, shifted) \
    __asm__ volatile ("swl %1, 2(%2)" \
        : "=m"(*(unsigned int *)(unsigned long)(ptr)) : "r"(shifted), "r"(ptr))
#define PSX_OT_GET_TAG_O(dst, ptr) \
    __asm__ ("lwl %0, 2+%1" : "=r"(dst) : "o"(*(const unsigned int *)(const void *)(ptr)))
#define PSX_OT_SET_TAG_O(ptr, shifted) \
    __asm__ ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])(void *)(ptr)) : "r"(shifted))
#define PSX_OT_GET_TAG_OV(dst, ptr) \
    __asm__ volatile ("lwl %0, 2+%1" : "=r"(dst) : "o"(*(const unsigned int *)(const void *)(ptr)))
#define PSX_OT_SET_TAG_OV(ptr, shifted) \
    __asm__ volatile ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])(void *)(ptr)) : "r"(shifted))
#define PSX_OT_GET_TAG_M(dst, byte2) \
    __asm__ ("lwl %0, %1" : "=r"(dst) : "m"(byte2))
#define PSX_OT_SET_TAG_M(byte2, shifted) \
    __asm__ ("swl %1, %0" : "=m"(byte2) : "r"(shifted))
#define PSX_OT_GET_TAG_MV(dst, byte2) \
    __asm__ volatile ("lwl %0, %1" : "=r"(dst) : "m"(byte2))
#define PSX_OT_SET_TAG_MV(byte2, shifted) \
    __asm__ volatile ("swl %1, %0" : "=m"(byte2) : "r"(shifted))

#define PSX_OT_LINK(ot, prim) { \
    unsigned int _ot_prev; \
    unsigned int _ot_addr = (unsigned int)(prim) << 8; \
    PSX_OT_GET_TAG(_ot_prev, ot); \
    PSX_OT_SET_TAG(ot, _ot_addr); \
    PSX_OT_SET_TAG(prim, _ot_prev); \
}

#define PSX_OT_LINK_BYTES(ot, prim) { \
    unsigned int _ot_prev; \
    unsigned int _ot_addr = (unsigned int)(prim) << 8; \
    PSX_OT_GET_TAG_M(_ot_prev, (ot)[2]); \
    PSX_OT_SET_TAG_M((ot)[2], _ot_addr); \
    PSX_OT_SET_TAG(prim, _ot_prev); \
}

#define PSX_OT_LINK_BYTES_V(ot, prim) { \
    unsigned int _ot_prev; \
    unsigned int _ot_addr = (unsigned int)(prim) << 8; \
    PSX_OT_GET_TAG_MV(_ot_prev, (ot)[2]); \
    PSX_OT_SET_TAG_MV((ot)[2], _ot_addr); \
    PSX_OT_SET_TAG_V(prim, _ot_prev); \
}

/* Unaligned little-endian 32-bit word load/store primitives (MIPS lwl/lwr/swl/swr).
 * - PSX_LWR / PSX_LWR_MEM seed the low byte(s) of a fresh destination register.
 * - PSX_LWL / PSX_LWL_MEM tie `"0"(dst)` to merge upper bytes into dst. */
#define PSX_LWR(dst, ptr, off) \
    __asm__ ("lwr %0, " PSX_XSTR_(off) "(%1)" : "=r"(dst) : "r"(ptr) : "memory")
#define PSX_LWL(dst, ptr, off) \
    __asm__ ("lwl %0, " PSX_XSTR_(off) "(%1)" : "=r"(dst) : "r"(ptr), "0"(dst) : "memory")
#define PSX_LWR_MEM(dst, mem) \
    __asm__ ("lwr %0, %1" : "=r"(dst) : "m"(mem))
#define PSX_LWL_MEM(dst, mem) \
    __asm__ ("lwl %0, %1" : "=r"(dst) : "m"(mem), "0"(dst))
#define PSX_SWR(val, ptr, off) \
    __asm__ volatile ("swr %0, " PSX_XSTR_(off) "(%1)" : : "r"(val), "r"(ptr) : "memory")
#define PSX_SWL(val, ptr, off) \
    __asm__ volatile ("swl %0, " PSX_XSTR_(off) "(%1)" : : "r"(val), "r"(ptr) : "memory")
#define PSX_SWR_MEM(val, mem) \
    __asm__ volatile ("swr %1, %0" : "=m"(mem) : "r"(val) : "memory")
#define PSX_SWL_MEM(val, mem) \
    __asm__ volatile ("swl %1, %0" : "=m"(mem) : "r"(val))
#define PSX_SWL_SPAN(val, end_mem, start_mem) \
    __asm__ volatile ("swl %2, %0" : "=m"(end_mem), "=m"(start_mem) : "r"(val) : "memory")

#define PSX_READ_U32_UNALIGNED(dst, ptr) { \
    PSX_LWR(dst, ptr, 0); \
    PSX_LWL(dst, ptr, 3); \
}
#define PSX_READ_U32_UNALIGNED_MEM(dst, ptr) { \
    PSX_LWR_MEM(dst, *(ptr)); \
    PSX_LWL_MEM(dst, (ptr)[3]); \
}
#define PSX_READ_U32_UNALIGNED_OFF(dst, base, off_hi, off_lo, obj) { \
    unsigned int _u32_hi; \
    __asm__ ("lwl %0, " PSX_XSTR_(off_hi) "(%1)" : "=r"(_u32_hi) : "r"(base), "m"(obj)); \
    __asm__ ("lwr %0, " PSX_XSTR_(off_lo) "(%1)" : "=r"(dst) : "r"(base), "m"(obj), "0"(_u32_hi)); \
}
#define PSX_READ_U32_UNALIGNED_OFF_V(dst, base, off_hi, off_lo, obj) { \
    __asm__ volatile ("lwl %0, " PSX_XSTR_(off_hi) "(%1)" : "=r"(dst) : "r"(base), "m"(obj)); \
    __asm__ volatile ("lwr %0, " PSX_XSTR_(off_lo) "(%1)" : "=r"(dst) : "r"(base), "m"(obj), "0"(dst)); \
}
#define PSX_WRITE_U32_UNALIGNED(val, ptr) { \
    PSX_SWR(val, ptr, 0); \
    PSX_SWL(val, ptr, 3); \
}

#endif /* PSX_INTRINSICS_H */
