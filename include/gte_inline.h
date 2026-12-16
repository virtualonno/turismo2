/* PlayStation GTE (COP2) register-allocated inline primitives.
 *
 * Operands stay under compiler register allocation ("r", "=r", "m", "o")
 * without fixed $t4-$t6 scratch-register clobbers, and commands emit direct
 * `c2 0x<imm25>` encodings.
 *
 * GTE command word layout (25-bit immediate inside COP2 instruction):
 *   bit  19    : sf  - fraction shift (0: none, 1: arithmetic right shift by 12)
 *   bits 18..17: mx  - MVMVA matrix (0: RT, 1: LLM, 2: LCM)
 *   bits 16..15: v   - MVMVA source vector (0: V0, 1: V1, 2: V2, 3: IR)
 *   bits 14..13: cv  - MVMVA translation (0: TR, 1: BK, 2: FC, 3: none)
 *   bit  10    : lm  - clamp IR1..IR3 (0: [-0x8000, 0x7fff], 1: [0, 0x7fff])
 *   bits 5..0  : cmd - 6-bit GTE operation code
 *
 * Leading hazard-padding suffix convention:
 *   GTE_<OP>()    - two leading `nop`s inside the same asm statement
 *   GTE_<OP>_N1() - one leading `nop`
 *   GTE_<OP>_B()  - bare instruction (caller supplies COP2 hazard spacing)
 *
 * Suffix `_NR` wraps the template in `.set noreorder` to suppress hazard-delay
 * insertion; `_MEM` adds a `"memory"` clobber; `_NV` omits `volatile`. */
#ifndef GTE_INLINE_H
#define GTE_INLINE_H

#define GTE_STR_(x)         #x
#define GTE_XSTR_(x)        GTE_STR_(x)

/* COP2 command opcodes (`c2 0x<imm25>`). */

/* Perspective, clipping, interpolation, squaring, and general interpolation. */
#define GTE_OP_RTPS         "c2 0x180001"   /* cmd=0x01 sf=1 lm=0: single-vertex perspective */
#define GTE_OP_RTPT         "c2 0x280030"   /* cmd=0x30 sf=1 lm=0: triple-vertex perspective */
#define GTE_OP_INTPL        "c2 0x980011"   /* cmd=0x11 sf=1 lm=0: depth-cue interpolate IR to FC */
#define GTE_OP_SQR0         "c2 0xa00428"   /* cmd=0x28 sf=0 lm=1: square IR1..IR3 */
#define GTE_OP_NCLIP        "c2 0x1400006"  /* cmd=0x06 sf=0 lm=0: 2D normal-clip cross product */
#define GTE_OP_GPF0         "c2 0x190003d"  /* cmd=0x3d sf=0 lm=0: IR0 * IR */
#define GTE_OP_GPF12        "c2 0x198003d"  /* cmd=0x3d sf=1 lm=0: (IR0 * IR) >> 12 */
#define GTE_OP_GPL0         "c2 0x1a0003e"  /* cmd=0x3e sf=0 lm=0: MAC + IR0 * IR */
#define GTE_OP_GPL12        "c2 0x1a8003e"  /* cmd=0x3e sf=1 lm=0: (MAC + IR0 * IR) >> 12 */

/* MVMVA (cmd=0x12, lm=0) matrix-vector products, unshifted (sf=0). */
#define GTE_OP_RTV0_SF0     "c2 0x406012"   /* sf=0 mx=RT(0)  v=V0(0) cv=NONE(3) lm=0 */
#define GTE_OP_LLV1_SF0     "c2 0x42e012"   /* sf=0 mx=LLM(1) v=V1(1) cv=NONE(3) lm=0 */

/* MVMVA (cmd=0x12, lm=0) matrix-vector products, Q12 shifted (sf=1). */
#define GTE_OP_RTV0         "c2 0x486012"   /* sf=1 mx=RT(0)  v=V0(0) cv=NONE(3) lm=0 */
#define GTE_OP_RTV1         "c2 0x48e012"   /* sf=1 mx=RT(0)  v=V1(1) cv=NONE(3) lm=0 */
#define GTE_OP_RTV2         "c2 0x496012"   /* sf=1 mx=RT(0)  v=V2(2) cv=NONE(3) lm=0 */
#define GTE_OP_RTIR_TR      "c2 0x498012"   /* sf=1 mx=RT(0)  v=IR(3) cv=TR(0)   lm=0 */
#define GTE_OP_RTIR         "c2 0x49e012"   /* sf=1 mx=RT(0)  v=IR(3) cv=NONE(3) lm=0 */
#define GTE_OP_LLV0         "c2 0x4a6012"   /* sf=1 mx=LLM(1) v=V0(0) cv=NONE(3) lm=0 */
#define GTE_OP_LLIR         "c2 0x4be012"   /* sf=1 mx=LLM(1) v=IR(3) cv=NONE(3) lm=0 */
#define GTE_OP_LCV0         "c2 0x4c6012"   /* sf=1 mx=LCM(2) v=V0(0) cv=NONE(3) lm=0 */
#define GTE_OP_LCV1         "c2 0x4ce012"   /* sf=1 mx=LCM(2) v=V1(1) cv=NONE(3) lm=0 */

#define GTE_CMD_(op)        __asm__ volatile ("nop\n\tnop\n\t" op)
#define GTE_CMD_NR_(op)     __asm__ volatile (".set noreorder\n\tnop\n\tnop\n\t" op "\n\t.set reorder")
#define GTE_CMD_N1_(op)     __asm__ volatile ("nop\n\t" op)
#define GTE_CMD_B_(op)      __asm__ volatile (op)
#define GTE_CMD_B_MEM_(op)  __asm__ volatile (op : : : "memory")
#define GTE_CMD_B_NR_MEM_(op) \
    __asm__ volatile (".set push\n\t.set noreorder\n\t" op "\n\t.set pop" : : : "memory")

/* Two leading `nop`s. */
#define GTE_LLIR()          GTE_CMD_(GTE_OP_LLIR)
#define GTE_GPF12()         GTE_CMD_(GTE_OP_GPF12)
#define GTE_GPF0_NR()       GTE_CMD_NR_(GTE_OP_GPF0)
#define GTE_GPF12_NR()      GTE_CMD_NR_(GTE_OP_GPF12)
#define GTE_GPL0_NR()       GTE_CMD_NR_(GTE_OP_GPL0)
#define GTE_GPL12_NR()      GTE_CMD_NR_(GTE_OP_GPL12)

/* One leading `nop`. */
#define GTE_RTPS_N1()       GTE_CMD_N1_(GTE_OP_RTPS)
#define GTE_RTV0_SF0_N1()   GTE_CMD_N1_(GTE_OP_RTV0_SF0)
#define GTE_RTIR_N1()       GTE_CMD_N1_(GTE_OP_RTIR)

/* Bare (zero leading `nop`s). */
#define GTE_RTPS_B()        GTE_CMD_B_(GTE_OP_RTPS)
#define GTE_RTPT_B()        GTE_CMD_B_(GTE_OP_RTPT)
#define GTE_RTPT_B_MEM()    GTE_CMD_B_MEM_(GTE_OP_RTPT)
#define GTE_RTPT_B_NR_MEM() GTE_CMD_B_NR_MEM_(GTE_OP_RTPT)
#define GTE_SQR0_B()        GTE_CMD_B_(GTE_OP_SQR0)
#define GTE_NCLIP_B()       GTE_CMD_B_(GTE_OP_NCLIP)
#define GTE_RTV0_SF0_B()    GTE_CMD_B_(GTE_OP_RTV0_SF0)
#define GTE_LLV1_SF0_B()    GTE_CMD_B_(GTE_OP_LLV1_SF0)
#define GTE_RTV0_B()        GTE_CMD_B_(GTE_OP_RTV0)
#define GTE_RTV1_B()        GTE_CMD_B_(GTE_OP_RTV1)
#define GTE_RTV2_B()        GTE_CMD_B_(GTE_OP_RTV2)
#define GTE_RTIR_TR_B()     GTE_CMD_B_(GTE_OP_RTIR_TR)
#define GTE_LLV0_B()        GTE_CMD_B_(GTE_OP_LLV0)
#define GTE_LLIR_B()        GTE_CMD_B_(GTE_OP_LLIR)
#define GTE_LCV0_B()        GTE_CMD_B_(GTE_OP_LCV0)
#define GTE_LCV1_B()        GTE_CMD_B_(GTE_OP_LCV1)

/* COP2 register-number indices (MIPS R3000A / PS1 GTE). */

/* Data registers (mtc2 / mfc2 / lwc2 / swc2). */
#define GTE_DR_VXY0         0
#define GTE_DR_VZ0          1
#define GTE_DR_VXY1         2
#define GTE_DR_VZ1          3
#define GTE_DR_VXY2         4
#define GTE_DR_VZ2          5
#define GTE_DR_RGBC         6
#define GTE_DR_IR0          8
#define GTE_DR_IR1          9
#define GTE_DR_IR2          10
#define GTE_DR_IR3          11
#define GTE_DR_SXY0         12
#define GTE_DR_SXY1         13
#define GTE_DR_SXY2         14
#define GTE_DR_SZ1          17
#define GTE_DR_SZ2          18
#define GTE_DR_SZ3          19
#define GTE_DR_MAC0         24
#define GTE_DR_MAC1         25
#define GTE_DR_MAC2         26
#define GTE_DR_MAC3         27
#define GTE_DR_IRGB         28
#define GTE_DR_ORGB         29
#define GTE_DR_LZCS         30
#define GTE_DR_LZCR         31

/* Control registers (ctc2 / cfc2). */
#define GTE_CR_ROT0         0   /* RT11 | (RT12 << 16) */
#define GTE_CR_ROT1         1   /* RT13 | (RT21 << 16) */
#define GTE_CR_ROT2         2   /* RT22 | (RT23 << 16) */
#define GTE_CR_ROT3         3   /* RT31 | (RT32 << 16) */
#define GTE_CR_ROT4         4   /* RT33 */
#define GTE_CR_TRX          5
#define GTE_CR_TRY          6
#define GTE_CR_TRZ          7
#define GTE_CR_LIGHT0       8   /* L11 | (L12 << 16) */
#define GTE_CR_LIGHT1       9   /* L13 | (L21 << 16) */
#define GTE_CR_LIGHT2       10  /* L22 | (L23 << 16) */
#define GTE_CR_LIGHT3       11  /* L31 | (L32 << 16) */
#define GTE_CR_LIGHT4       12  /* L33 */
#define GTE_CR_COLOR0       16  /* LR1 | (LR2 << 16) */
#define GTE_CR_COLOR1       17  /* LR3 | (LG1 << 16) */
#define GTE_CR_COLOR2       18  /* LG2 | (LG3 << 16) */
#define GTE_CR_COLOR3       19  /* LB1 | (LB2 << 16) */
#define GTE_CR_COLOR4       20  /* LB3 */
#define GTE_CR_RFC          21
#define GTE_CR_GFC          22
#define GTE_CR_BFC          23
#define GTE_CR_OFX          24
#define GTE_CR_OFY          25
#define GTE_CR_H            26
#define GTE_CR_DQA          27
#define GTE_CR_DQB          28
#define GTE_CR_FLAG         31

/* Single-instruction register-allocated COP2 transfers. */

#define GTE_MTC2(reg, val) \
    __asm__ volatile ("mtc2 %0, $" GTE_XSTR_(reg) : : "r"(val))
#define GTE_MTC2_NR(reg, val) \
    __asm__ volatile (".set push\n\t.set noreorder\n\tmtc2 %0, $" GTE_XSTR_(reg) "\n\t.set pop" : : "r"(val))
#define GTE_MFC2(reg, dst) \
    __asm__ volatile ("mfc2 %0, $" GTE_XSTR_(reg) : "=r"(dst))
#define GTE_MFC2_NV(reg, dst) \
    __asm__ ("mfc2 %0, $" GTE_XSTR_(reg) : "=r"(dst))
#define GTE_MFC2_N1(reg, dst) \
    __asm__ volatile ("nop\n\tmfc2 %0, $" GTE_XSTR_(reg) : "=r"(dst))
#define GTE_MFC2_N2(reg, dst) \
    __asm__ volatile ("nop\n\tnop\n\tmfc2 %0, $" GTE_XSTR_(reg) : "=r"(dst))

#define GTE_CTC2(reg, val) \
    __asm__ volatile ("ctc2 %0, $" GTE_XSTR_(reg) : : "r"(val))
#define GTE_CTC2_NR(reg, val) \
    __asm__ volatile (".set push\n\t.set noreorder\n\tctc2 %0, $" GTE_XSTR_(reg) "\n\t.set pop" : : "r"(val))
#define GTE_CTC2_ZERO(reg) \
    __asm__ volatile ("ctc2 $0, $" GTE_XSTR_(reg))
#define GTE_CFC2(reg, dst) \
    __asm__ volatile ("cfc2 %0, $" GTE_XSTR_(reg) : "=r"(dst))

#define GTE_LWC2(reg, mem) \
    __asm__ volatile ("lwc2 $" GTE_XSTR_(reg) ", %0" : : "m"(mem))
#define GTE_LWC2_OFF(reg, base, off) \
    __asm__ volatile ("lwc2 $" GTE_XSTR_(reg) ", " GTE_XSTR_(off) "(%0)" : : "r"(base))
#define GTE_SWC2(reg, mem) \
    __asm__ volatile ("swc2 $" GTE_XSTR_(reg) ", %0" : "=m"(mem))
#define GTE_SWC2_NV(reg, mem) \
    __asm__ ("swc2 $" GTE_XSTR_(reg) ", %0" : "=m"(mem))
#define GTE_SWC2_OFF(reg, base, off) \
    __asm__ volatile ("swc2 $" GTE_XSTR_(reg) ", " GTE_XSTR_(off) "(%0)" : : "r"(base) : "memory")

/* Named register-transfer aliases. */

/* Vertex inputs V0, V1, V2. */
#define GTE_SET_VXY0(v)             GTE_MTC2(GTE_DR_VXY0, v)
#define GTE_SET_VZ0(v)              GTE_MTC2(GTE_DR_VZ0, v)
#define GTE_SET_VXY1(v)             GTE_MTC2(GTE_DR_VXY1, v)
#define GTE_SET_VZ1(v)              GTE_MTC2(GTE_DR_VZ1, v)
#define GTE_SET_VXY2(v)             GTE_MTC2(GTE_DR_VXY2, v)
#define GTE_SET_VZ2(v)              GTE_MTC2(GTE_DR_VZ2, v)

#define GTE_SET_VXY0_NR(v)          GTE_MTC2_NR(GTE_DR_VXY0, v)
#define GTE_SET_VZ0_NR(v)           GTE_MTC2_NR(GTE_DR_VZ0, v)
#define GTE_SET_VXY1_NR(v)          GTE_MTC2_NR(GTE_DR_VXY1, v)
#define GTE_SET_VZ1_NR(v)           GTE_MTC2_NR(GTE_DR_VZ1, v)
#define GTE_SET_VXY2_NR(v)          GTE_MTC2_NR(GTE_DR_VXY2, v)
#define GTE_SET_VZ2_NR(v)           GTE_MTC2_NR(GTE_DR_VZ2, v)

#define GTE_LOAD_VXY0_OFF(b, o)     GTE_LWC2_OFF(GTE_DR_VXY0, b, o)
#define GTE_LOAD_VZ0_OFF(b, o)      GTE_LWC2_OFF(GTE_DR_VZ0, b, o)
#define GTE_LOAD_VXY1_OFF(b, o)     GTE_LWC2_OFF(GTE_DR_VXY1, b, o)
#define GTE_LOAD_VZ1_OFF(b, o)      GTE_LWC2_OFF(GTE_DR_VZ1, b, o)
#define GTE_LOAD_VXY2_OFF(b, o)     GTE_LWC2_OFF(GTE_DR_VXY2, b, o)
#define GTE_LOAD_VZ2_OFF(b, o)      GTE_LWC2_OFF(GTE_DR_VZ2, b, o)
#define GTE_LOAD_VXY1(mem)          GTE_LWC2(GTE_DR_VXY1, mem)

/* Color, interpolation, and accumulator data registers. */
#define GTE_SET_RGBC(v)             GTE_MTC2(GTE_DR_RGBC, v)
#define GTE_SET_IR0(v)              GTE_MTC2(GTE_DR_IR0, v)
#define GTE_SET_IR1(v)              GTE_MTC2(GTE_DR_IR1, v)
#define GTE_SET_IR2(v)              GTE_MTC2(GTE_DR_IR2, v)
#define GTE_SET_IR3(v)              GTE_MTC2(GTE_DR_IR3, v)
#define GTE_SET_IR0_NR(v)           GTE_MTC2_NR(GTE_DR_IR0, v)
#define GTE_SET_IR1_NR(v)           GTE_MTC2_NR(GTE_DR_IR1, v)
#define GTE_SET_IR2_NR(v)           GTE_MTC2_NR(GTE_DR_IR2, v)
#define GTE_SET_IR3_NR(v)           GTE_MTC2_NR(GTE_DR_IR3, v)
#define GTE_GET_IR1(dst)            GTE_MFC2(GTE_DR_IR1, dst)
#define GTE_GET_IR2(dst)            GTE_MFC2(GTE_DR_IR2, dst)
#define GTE_GET_IR3(dst)            GTE_MFC2(GTE_DR_IR3, dst)

#define GTE_SET_SXY0(v)             GTE_MTC2(GTE_DR_SXY0, v)
#define GTE_SET_SXY1(v)             GTE_MTC2(GTE_DR_SXY1, v)
#define GTE_SET_SXY2(v)             GTE_MTC2(GTE_DR_SXY2, v)
#define GTE_GET_SXY0(dst)           GTE_MFC2(GTE_DR_SXY0, dst)
#define GTE_GET_SXY1(dst)           GTE_MFC2(GTE_DR_SXY1, dst)
#define GTE_GET_SXY2(dst)           GTE_MFC2(GTE_DR_SXY2, dst)
#define GTE_STORE_SXY0(mem)         GTE_SWC2(GTE_DR_SXY0, mem)
#define GTE_STORE_SXY1(mem)         GTE_SWC2(GTE_DR_SXY1, mem)
#define GTE_STORE_SXY1_NV(mem)      GTE_SWC2_NV(GTE_DR_SXY1, mem)
#define GTE_STORE_SXY2(mem)         GTE_SWC2(GTE_DR_SXY2, mem)
#define GTE_STORE_SXY2_NV(mem)      GTE_SWC2_NV(GTE_DR_SXY2, mem)
#define GTE_STORE_SXY2_OFF(b, o)    GTE_SWC2_OFF(GTE_DR_SXY2, b, o)

#define GTE_GET_SZ1(dst)            GTE_MFC2(GTE_DR_SZ1, dst)
#define GTE_GET_SZ2(dst)            GTE_MFC2(GTE_DR_SZ2, dst)
#define GTE_GET_SZ3(dst)            GTE_MFC2(GTE_DR_SZ3, dst)

#define GTE_GET_MAC0(dst)           GTE_MFC2(GTE_DR_MAC0, dst)
#define GTE_GET_MAC1(dst)           GTE_MFC2(GTE_DR_MAC1, dst)
#define GTE_GET_MAC2(dst)           GTE_MFC2(GTE_DR_MAC2, dst)
#define GTE_GET_MAC3(dst)           GTE_MFC2(GTE_DR_MAC3, dst)
#define GTE_STORE_MAC1_OFF(b, o)    GTE_SWC2_OFF(GTE_DR_MAC1, b, o)
#define GTE_STORE_MAC2_OFF(b, o)    GTE_SWC2_OFF(GTE_DR_MAC2, b, o)
#define GTE_STORE_MAC3_OFF(b, o)    GTE_SWC2_OFF(GTE_DR_MAC3, b, o)

#define GTE_GET_ORGB(dst)           GTE_MFC2(GTE_DR_ORGB, dst)
#define GTE_SET_LZCS(v)             GTE_MTC2(GTE_DR_LZCS, v)
#define GTE_SET_LZCS_N2(v)          __asm__ volatile ("mtc2 %0, $30\n\tnop\n\tnop" : : "r"(v))
#define GTE_GET_LZCR(dst)           GTE_MFC2(GTE_DR_LZCR, dst)
#define GTE_GET_LZCR_NV(dst)        GTE_MFC2_NV(GTE_DR_LZCR, dst)
#define GTE_GET_LZCR_N1(dst)        GTE_MFC2_N1(GTE_DR_LZCR, dst)
#define GTE_GET_LZCR_N2(dst)        GTE_MFC2_N2(GTE_DR_LZCR, dst)

/* Control registers: matrices, translation, far color, projection, flags. */
#define GTE_SET_ROT_WORD(i, v)      GTE_CTC2(GTE_CR_ROT##i, v)
#define GTE_SET_ROT_WORD_NR(i, v)   GTE_CTC2_NR(GTE_CR_ROT##i, v)
#define GTE_SET_LIGHT_WORD(i, v)    GTE_CTC2(GTE_CR_LIGHT##i, v)
#define GTE_SET_COLOR_WORD(i, v)    GTE_CTC2(GTE_CR_COLOR##i, v)

#define GTE_SET_TRX(v)              GTE_CTC2(GTE_CR_TRX, v)
#define GTE_SET_TRY(v)              GTE_CTC2(GTE_CR_TRY, v)
#define GTE_SET_TRZ(v)              GTE_CTC2(GTE_CR_TRZ, v)
#define GTE_ZERO_TRX()              GTE_CTC2_ZERO(GTE_CR_TRX)
#define GTE_ZERO_TRY()              GTE_CTC2_ZERO(GTE_CR_TRY)
#define GTE_ZERO_TRZ()              GTE_CTC2_ZERO(GTE_CR_TRZ)

#define GTE_SET_RFC(v)              GTE_CTC2(GTE_CR_RFC, v)
#define GTE_SET_GFC(v)              GTE_CTC2(GTE_CR_GFC, v)
#define GTE_SET_BFC(v)              GTE_CTC2(GTE_CR_BFC, v)
#define GTE_ZERO_RFC()              GTE_CTC2_ZERO(GTE_CR_RFC)
#define GTE_ZERO_GFC()              GTE_CTC2_ZERO(GTE_CR_GFC)
#define GTE_ZERO_BFC()              GTE_CTC2_ZERO(GTE_CR_BFC)

#define GTE_SET_DQA(v)              GTE_CTC2(GTE_CR_DQA, v)
#define GTE_SET_DQB(v)              GTE_CTC2(GTE_CR_DQB, v)
#define GTE_GET_FLAG(dst)           GTE_CFC2(GTE_CR_FLAG, dst)

/* Fused multi-instruction COP2 sequences emitted as a single asm block to
 * preserve operand interleaving and suppress hazard-nop insertion. */

/* Write the same register value to two COP2 control registers. */
#define GTE_CTC2_PAIR(r0, r1, val) \
    __asm__ volatile ("ctc2 %0, $" GTE_XSTR_(r0) "\n\tctc2 %0, $" GTE_XSTR_(r1) : : "r"(val))

/* Load screen offsets (OFX, OFY) and projection distance (H) in one block. */
#define GTE_SET_SCREEN_OFFSET_H(ofx, ofy, h) \
    __asm__ volatile ("ctc2 %2, $24\n\tctc2 %1, $25\n\tctc2 %0, $26" \
        : : "r"(h), "r"(ofy), "r"(ofx))

/* Read IR1..IR2 or IR1..IR3 consecutively. */
#define GTE_GET_IR12(a, b) \
    __asm__ volatile ("mfc2 %0, $9\n\tmfc2 %1, $10" : "=r"(a), "=r"(b))
#define GTE_GET_IR123(a, b, c) \
    __asm__ volatile ("mfc2 %0, $9\n\tmfc2 %1, $10\n\tmfc2 %2, $11" : "=r"(a), "=r"(b), "=r"(c))

/* Write IR1..IR3 under .set noreorder. */
#define GTE_SET_IR123_NR(x, y, z) \
    __asm__ volatile ( \
        ".set noreorder\n\t" \
        "mtc2 %0, $9\n\t" \
        "mtc2 %1, $10\n\t" \
        "mtc2 %2, $11\n\t" \
        ".set reorder" \
        : : "r"(x), "r"(y), "r"(z))

/* Read FLAG and SZ3 consecutively. */
#define GTE_GET_FLAG_SZ3(flag, sz3) \
    __asm__ volatile ("cfc2 %0, $31\n\tmfc2 %1, $19" : "=r"(flag), "=r"(sz3))

/* Load V0 from two offsettable memory words (with or without enclosing object dependency). */
#define GTE_LOAD_V0(xy_mem, z_mem) \
    __asm__ volatile ("lwc2 $0, %0\n\tlwc2 $1, %1" : : "o"(xy_mem), "o"(z_mem))
#define GTE_LOAD_V0_MEM(xy_mem, z_mem, obj) \
    __asm__ volatile ("lwc2 $0, %0\n\tlwc2 $1, %1" : : "o"(xy_mem), "o"(z_mem), "m"(obj))

/* Load V0 while collecting LZCR or FLAG inside the load latency window. */
#define GTE_LOAD_V0_GET_LZCR_NR(dst, xy_mem, z_mem) \
    __asm__ volatile ( \
        ".set noreorder\n\tlwc2 $0, %1\n\tlwc2 $1, %2\n\tmfc2 %0, $31\n\t.set reorder" \
        : "=r"(dst) : "o"(xy_mem), "o"(z_mem))
#define GTE_LOAD_V0_GET_LZCR_MEM_NR(dst, xy_mem, z_mem, obj) \
    __asm__ volatile ( \
        ".set noreorder\n\tlwc2 $0, %1\n\tlwc2 $1, %2\n\tmfc2 %0, $31\n\t.set reorder" \
        : "=r"(dst) : "o"(xy_mem), "o"(z_mem), "m"(obj))
#define GTE_LOAD_V0_GET_FLAG_MEM_NR(dst, xy_mem, z_mem, obj) \
    __asm__ volatile ( \
        ".set noreorder\n\tlwc2 $0, %1\n\tlwc2 $1, %2\n\tcfc2 %0, $31\n\t.set reorder" \
        : "=r"(dst) : "o"(xy_mem), "o"(z_mem), "m"(obj))

/* Load V0 from base+off_xy / base+off_z, pad one nop, and trigger RTPS or LLV0. */
#define GTE_LOAD_V0_OFF_RTPS_N1(base, off_xy, off_z) \
    __asm__ volatile ("lwc2 $0, " GTE_XSTR_(off_xy) "(%0)\n\tlwc2 $1, " GTE_XSTR_(off_z) "(%0)\n\tnop\n\tc2 0x180001" \
        : : "r"(base) : "memory")
#define GTE_LOAD_V0_OFF_LLV0_N1(base, off_xy, off_z) \
    __asm__ volatile ("lwc2 $0, " GTE_XSTR_(off_xy) "(%0)\n\tlwc2 $1, " GTE_XSTR_(off_z) "(%0)\n\tnop\n\tc2 0x4a6012" \
        : : "r"(base) : "memory")

/* Load VXY0 from memory and VZ0 from a GPR under .set noreorder. */
#define GTE_LOAD_VXY0_SET_VZ0_NR(xy_mem, z) \
    __asm__ volatile ( \
        ".set noreorder\n\tlwc2 $0, %0\n\tmtc2 %1, $1\n\t.set reorder" \
        : : "m"(xy_mem), "r"(z))

/* Write VXY0/VZ0 with one trailing nop under .set noreorder. */
#define GTE_SET_V0_N1_NR(xy, z) \
    __asm__ volatile ( \
        ".set noreorder\n\tmtc2 %0, $0\n\tmtc2 %1, $1\n\tnop\n\t.set reorder" \
        : : "r"(xy), "r"(z))

/* Load VZ0 with z0 and broadcast z12 to VZ1 and VZ2 (billboard quads). */
#define GTE_SET_VZ0_VZ12_NR(z0, z12) \
    __asm__ volatile ( \
        ".set noreorder\n\tmtc2 %0, $1\n\tmtc2 %1, $3\n\tmtc2 %1, $5\n\t.set reorder" \
        : : "r"(z0), "r"(z12))

/* Drain SXY0..SXY2 into GPRs and immediately trigger RTPS for a 4th vertex. */
#define GTE_GET_SXY012_RTPS_NR(sxy0, sxy1, sxy2) \
    __asm__ volatile ( \
        ".set noreorder\n\tmfc2 %0, $12\n\tmfc2 %1, $13\n\tmfc2 %2, $14\n\t" \
        GTE_OP_RTPS "\n\t.set reorder" \
        : "=r"(sxy0), "=r"(sxy1), "=r"(sxy2))

/* Load VXY0 from base+off, flush SXY0/SXY1 to memory, and trigger RTPS. */
#define GTE_LOAD_VXY0_STORE_SXY01_RTPS_NR(sxy0_mem, sxy1_mem, base, off) \
    __asm__ volatile ( \
        ".set noreorder\n\t" \
        "lwc2 $0, " GTE_XSTR_(off) "(%2)\n\t" \
        "swc2 $12, %0\n\t" \
        "swc2 $13, %1\n\t" \
        GTE_OP_RTPS "\n\t" \
        ".set reorder" \
        : "=m"(sxy0_mem), "=m"(sxy1_mem) \
        : "r"(base))

/* Set DQA and V0, pad one nop, and trigger RTPS (depth-scaled billboard lights). */
#define GTE_SET_DQA_V0_RTPS_N1_NR(dqa, xy, z) \
    __asm__ volatile ( \
        ".set noreorder\n\t" \
        "ctc2 %0, $27\n\t" \
        "mtc2 %1, $0\n\t" \
        "mtc2 %2, $1\n\t" \
        "nop\n\t" \
        GTE_OP_RTPS "\n\t" \
        ".set reorder" \
        : : "r"(dqa), "r"(xy), "r"(z))

/* Load IR0 and IRGB, pad three nops, and trigger INTPL (15-bit palette fade). */
#define GTE_SET_IR0_IRGB_INTPL_N3_NR(weight, irgb) \
    __asm__ volatile ( \
        ".set noreorder\n\t" \
        "mtc2 %0, $8\n\t" \
        "mtc2 %1, $28\n\t" \
        "nop\n\tnop\n\tnop\n\t" \
        GTE_OP_INTPL "\n\t" \
        ".set reorder" \
        : : "r"(weight), "r"(irgb))

/* Load ROT0/ROT1 and V0 with one trailing nop (single-row Q12 dot product). */
#define GTE_SET_ROT01_V0_N1_NR(r0, r1, xy, z) \
    __asm__ volatile ( \
        ".set noreorder\n\t" \
        "ctc2 %0, $0\n\tctc2 %1, $1\n\tmtc2 %2, $0\n\tmtc2 %3, $1\n\tnop\n\t" \
        ".set reorder" \
        : : "r"(r0), "r"(r1), "r"(xy), "r"(z))

/* Pipelined NCLIP updates overlapping SXY1/SXY2 writes with MAC0 reads. */
#define GTE_SET_SXY1_GET_MAC0_NR(dst, v) \
    __asm__ volatile ( \
        ".set push\n\t.set noreorder\n\tmtc2 %1, $13\n\tmfc2 %0, $24\n\t.set pop" \
        : "=r"(dst) : "r"(v))
#define GTE_SET_SXY2_GET_MAC0_NR(dst, v) \
    __asm__ volatile ( \
        ".set push\n\t.set noreorder\n\tmtc2 %1, $14\n\tmfc2 %0, $24\n\t.set pop" \
        : "=r"(dst) : "r"(v))
#define GTE_SET_SXY12_NR(v1, v2) \
    __asm__ volatile ( \
        ".set push\n\t.set noreorder\n\tmtc2 %0, $13\n\tmtc2 %1, $14\n\t.set pop" \
        : : "r"(v1), "r"(v2))

/* Clear VZ0, VZ1, RT33, and L33 to the same value (2D XZ-plane wall probe). */
#define GTE_SET_VZ01_RT33_L33_NR(val) \
    __asm__ volatile ( \
        ".set noreorder\n\tmtc2 %0, $1\n\tmtc2 %0, $3\n\tctc2 %0, $4\n\tctc2 %0, $12\n\t.set reorder" \
        : : "r"(val))

#endif /* GTE_INLINE_H */
