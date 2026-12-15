#include "boot_hardware.h"
#include "psx_hw.h"
#include <sys/types.h>
#include <libetc.h>
#include <libapi.h>
#include <libcd.h>
#include <libgte.h>
#include <libpad.h>
#include <libpress.h>

extern unsigned int g_race_tick_offset;

/* Initializes the boot tick counter. */
void boot_init_tick_counter(void)
{
    volatile struct RCntReg *tickCounterRegs = (volatile struct RCntReg *)RCNT2_COUNT_ADDR;
    volatile struct RCntReg *unshiftedCountSource = (volatile struct RCntReg *)RCNT0_COUNT_ADDR;
    volatile struct RCntReg *shift4CountSource = (volatile struct RCntReg *)RCNT1_COUNT_ADDR;
    volatile struct RCntReg *shift12CountSource = (volatile struct RCntReg *)(RCNT_REG_BASE + 3 * sizeof(struct RCntReg));

    tickCounterRegs->mode = 0;
    tickCounterRegs->target = 0xffff;
    tickCounterRegs->mode = RCNT_MODE_DIV8_CLOCK | RCNT_MODE_REPEAT_IRQ | RCNT_MODE_RESET_TARGET;
    g_race_tick_offset = unshiftedCountSource->count ^ (shift4CountSource->count << 4) ^
                 (tickCounterRegs->count << 8) ^ (shift12CountSource->count << 12);
}

extern void gpu_set_display_disable(unsigned enable);
static volatile int s_boot_vsync_count = 0;

void boot_vsync_callback(void)
{
    gpu_set_display_disable(1);
    s_boot_vsync_count++;
}

/* Waits for the vertical synchronization count to reach four. */
void boot_wait_for_vsync_count_four(void)
{
    VSyncCallback(boot_vsync_callback);
    while (s_boot_vsync_count < 4)
        ;
    VSyncCallback(0);
}
extern void overlay_clear_edata_to_fbss(void);
extern void spu_init_hardware(void);
extern void gpu_reset(void);
struct PadPorts;
extern struct PadPorts g_pad_ports_state;

void boot_init_hardware(void)
{
    unsigned char *ports;

    overlay_clear_edata_to_fbss();
    ResetCallback();
    boot_wait_for_vsync_count_four();
    CdInit();
    spu_init_hardware();
    InitCARD(0);
    StartCARD();
    _bu_init();
    ports = (unsigned char *)&g_pad_ports_state;
    PadInitDirect(ports + 40, ports + 74);
    gpu_reset();
    DecDCTReset(0);
    InitGeom();
    boot_init_tick_counter();
}
