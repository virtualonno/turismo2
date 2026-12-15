#include "gt2_config.h"
#include <sys/types.h>
#include <libetc.h>
#include <memory.h>
#include <strings.h>
#include "vsync_list.h"
#include "jis_to_shift_jis.h"
#include "card_manager.h"
#include "display_state.h"
#include "gpu_ports.h"
#include "resident_hooks.h"
#include "runtime_hooks.h"

struct DisplayState g_display_vsync_state;
void *DMACallback(int dma, void (*func)(void));
extern void disp_gpu_dma_complete(void);
extern void disp_vsync_callback(void);

__asm__(".text\n"
        ".align 2\n"
        ".globl disp_init\n"
        "disp_init:\n"
        "\tlui $4, %hi(g_display_vsync_state)\n"
        "\taddiu $4, $4, %lo(g_display_vsync_state)\n");
static void disp_init_body(struct DisplayState *s)
    __asm__(".L_disp_init_body_body");
static void disp_init_body(struct DisplayState *s)
{
    memset(s, 0, sizeof(*s));
    s->list.head = 0;
    DMACallback(2, disp_gpu_dma_complete);
    VSyncCallback(disp_vsync_callback);
}

__asm__(".text\n"
        ".align 2\n"
        ".globl disp_set_video_mode\n"
        "disp_set_video_mode:\n"
        "\taddu $5, $4, $0\n"
        "\tlui $4, %hi(g_display_vsync_state)\n"
        "\taddiu $4, $4, %lo(g_display_vsync_state)\n");
static void disp_set_video_mode_body(struct DisplayState *s, int mode)
    __asm__(".L_disp_set_video_mode");
static void disp_set_video_mode_body(struct DisplayState *s, int mode)
{
#if GT2_VIDEO_PAL
    mode |= 8;
#endif
    ((volatile struct GpuPorts *)0x1f801810)->status = mode | 0x08000000;
    s->mode = mode;
}

static const unsigned char disp_clocks_per_pixel[8] = { 10, 8, 5, 4, 7, 0, 0, 0 };
static const unsigned char disp_h_origin_pixels[8] = { 0x3b, 0x4a, 0x76, 0x94, 0x54, 0, 0, 0 };

__asm__(".text\n"
        ".align 2\n"
        ".globl disp_set_h_range\n"
        "disp_set_h_range:\n"
        "\taddu $6, $5, $0\n"
        "\taddu $5, $4, $0\n"
        "\tlui $4, %hi(g_display_vsync_state)\n"
        "\taddiu $4, $4, %lo(g_display_vsync_state)\n");
static void disp_set_h_range_body(struct DisplayState *s, int x, int w)
    __asm__(".L_disp_set_h_range");
static void disp_set_h_range_body(struct DisplayState *s, int x, int w)
{
    unsigned end, start;
    unsigned mode = s->mode;
    int i = mode & 0x40 ? 4 : mode & 3;
    int scale = disp_clocks_per_pixel[i];
    w = (w + 3) & ~3;
    x += disp_h_origin_pixels[i];
    x *= scale;
    w *= scale;
    w += x;
    end = (unsigned)w << 12;
    start = x | 0x06000000;
    ((volatile struct GpuPorts *)0x1f801810)->status = end | start;
}

__asm__(".text\n"
        ".align 2\n"
        ".globl disp_set_v_range\n"
        "disp_set_v_range:\n"
        "\taddu $6, $5, $0\n"
        "\taddu $5, $4, $0\n"
        "\tlui $4, %hi(g_display_vsync_state)\n"
        "\taddiu $4, $4, %lo(g_display_vsync_state)\n");
static void disp_set_v_range_body(struct DisplayState *s, int y, int height)
    __asm__(".L_disp_set_v_range");
static void disp_set_v_range_body(struct DisplayState *s, int y, int height)
{
    unsigned mode = s->mode;
    unsigned end, start;
    unsigned half = mode & 4;
    unsigned pal = mode & 8;
    if (half) {
        y >>= 1;
        height >>= 1;
    }
    y += 16;
    if (pal)
        y += 21;
    height += y;
    end = (unsigned)height << 10;
    start = y | 0x07000000;
    ((volatile struct GpuPorts *)0x1f801810)->status = end | start;
}

__asm__(".text\n"
        ".align 2\n"
        ".globl disp_sync_interlace\n"
        "disp_sync_interlace:\n"
        "\tlui $4, %hi(g_display_vsync_state)\n"
        "\taddiu $4, $4, %lo(g_display_vsync_state)\n");
static int disp_sync_interlace_body(struct DisplayState *s)
    __asm__(".L_disp_sync_interlace");
static int disp_sync_interlace_body(struct DisplayState *s)
{
    volatile unsigned *stat = (volatile unsigned *)0x1f801814;
    unsigned field = s->field_frame;
    unsigned mask = 0x80000000;

    for (;;) {
        if ((field ^ *stat) & mask) {
            int r = !(field & mask);
            s->count = 0;
            return r;
        }
    }
}

__asm__(".text\n"
        ".align 2\n"
        ".globl disp_wait_vsync\n"
        "disp_wait_vsync:\n"
        "\taddu $5, $4, $0\n"
        "\tlui $4, %hi(g_display_vsync_state)\n"
        "\taddiu $4, $4, %lo(g_display_vsync_state)\n");
static int disp_wait_vsync_body(volatile struct DisplayState *s, int frames)
    __asm__(".L_disp_wait_vsync");
static int disp_wait_vsync_body(volatile struct DisplayState *s, int frames)
{
    if (frames < 0) {
        s->count = 0;
        frames = 1;
    }
    if (frames > 0) {
        s->field_frame = ((volatile struct GpuPorts *)0x1f801810)->status;
        while (s->count < frames)
            ;
        s->count = 0;
    }
    return s->total;
}

__asm__(".text\n"
        ".align 2\n"
        ".globl disp_vsync_callback\n"
        "disp_vsync_callback:\n"
        "\tlui $4, %hi(g_display_vsync_state)\n"
        "\taddiu $4, $4, %lo(g_display_vsync_state)\n");
static void disp_vsync_callback_body(struct DisplayState *s)
    __asm__(".L_disp_vsync_callback_body");
static void disp_vsync_callback_body(struct DisplayState *s)
{
    s->total++;
    s->count++;
    vsync_list_dispatch(&s->list);
}

__asm__(".text\n"
        ".align 2\n"
        ".globl disp_gpu_dma_complete\n"
        "disp_gpu_dma_complete:\n"
        "\tlui $4, %hi(g_display_vsync_state)\n"
        "\taddiu $4, $4, %lo(g_display_vsync_state)\n");
static void disp_gpu_dma_complete_body(struct DisplayState *s)
    __asm__(".L_disp_gpu_dma_complete_body");
static void disp_gpu_dma_complete_body(struct DisplayState *s)
{
    s->time = frame_timer_read();
    s->ticks = GetRuntimeTicks();
    s->dma_count++;
    s->busy = 0;
    if (s->callback)
        s->callback();
}

void card_init_save_header(CardSaveHeader *header)
{
    memset(header, 0, 128);
    header->magic = 0x4353;
    header->blockCount = 1;
    header->iconFlag = 17;
}

void card_set_save_title(unsigned int buffer, unsigned int text)
{
    char *src = (char *)text;
    char *dst = (char *)buffer + 4;
    memset(dst, 0, 64);
    for (;;) {
        char hi = src[0];
        char lo = src[1];
        int code;
        if (!*src)
            break;
        code = jis_to_shift_jis(((hi & 127) << 8) | (lo & 127));
        src += 2;
        dst[0] = code >> 8;
        dst[1] = code;
        dst += 2;
    }
}

unsigned char *card_find_dir_entry(int port, const char *name)
{
    struct InputState *mc = &g_card_manager_state;
    return card_find_directory_entry(&mc->slots[port], name);
}

struct CardDirEntry {
    unsigned int size;
    unsigned char block;
    unsigned char sectorFlag;
    unsigned char type;
    signed char nextBlockIndex;
    char name[24];
};

extern int irq_critical_lock(int);
static char card_pending_file_name[24];
extern int card_create_file_step(int, int *, int *);
int cardHandleSectorTransferResult(int result, int *sector, int *buffer);

unsigned int card_begin_file_creation(int port, void *name, unsigned int size)
{
    struct CardOpState *op;
    struct InputState *mc;
    struct InputSlot *slot;
    int saved = irq_critical_lock(0);
    int result = 5;
    int blocks;

    mc = &g_card_manager_state;
    slot = &mc->slots[port];
    if (!(slot->type)) {
        result = 1;
        if (slot->handler) goto done;
        result = 6;
        if (slot->unk608) goto done;
        result = 7;
        if (card_find_directory_entry(slot, name)) goto done;
        blocks = (size + 8191) >> 13;
        result = 9;
        if (slot->pad572[30] < blocks) goto done;
        strcpy(card_pending_file_name, name);
        op = &g_card_op_state;
        op->slot = slot;
        op->step = 0;
        op->size = size;
        op->count = blocks;
        op->busy = 5;
        slot->handler = card_create_file_step;
        result = 0;
    }
    done:
    irq_critical_lock(saved);
    return result;
}

__asm__(".text\n"
        ".align 2\n"
        ".globl card_create_file_step\n"
        "card_create_file_step:\n"
        "\tmove $7, $6\n"
        "\tmove $6, $5\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_card_op_state)\n"
        "\taddiu $4, $4, %lo(g_card_op_state)\n");
static int card_create_file_step_body(struct CardOpState *op, int error, int *sector, int *data)
    __asm__(".L_card_create_file_step_body_body");
static int card_create_file_step_body(struct CardOpState *op, int error, int *sector, int *data)
{
    struct InputSlot *slot = op->slot;
    struct CardDirEntry *entry;
    int step, limit;
    signed char *flags;

    if (!error) {
        step = op->step;
        *data = (int)g_card_manager_state.buf;
        if (!step) {
            slot->unk607 = 0;
            entry = card_allocate_file_chain(slot, op->count);
            entry->size = op->size;
            strcpy(entry->name, card_pending_file_name);
            step = op->step;
        }
        limit = 15;
        flags = (signed char *)&slot->pad572[step];
        while (step != limit) {
            unsigned char *dir = slot->entries[step];
            int flag = *flags;
            *sector = ++step;
            op->step = step;
            if (!flag) {
                card_encode_directory_sector(dir, (char *)g_card_manager_state.buf);
                return 7;
            }
            flags++;
        }
        card_validate_directory_and_rebuild_free_list(slot);
        slot->unk607 = 1;
        op->busy = 0;
    } else {
        slot->unk607 = 0;
    }
    slot->handler = 0;
    return 0;
}

unsigned int card_begin_file_transfer(int command, int port, void *name, void *buffer, int offset, int size, void *transferMap)
{
    struct CardOpState *op;
    struct InputState *mc;
    struct InputSlot *slot;
    struct CardDirEntry *entry;
    int saved = irq_critical_lock(0);
    int result = 5;
    int fileSize;

    mc = &g_card_manager_state;
    slot = &mc->slots[port];
    if (!(slot->type)) {
        result = 1;
        if (slot->handler) goto done;
        op = &g_card_op_state;
        op->slot = slot;
        op->command = command;
        op->map = transferMap;
        op->data = (unsigned char *)buffer - 128;
        op->offset = offset;
        entry = card_get_file_block_chain(slot, name, op->chain);
        result = 8;
        if (!entry) goto done;
        fileSize = entry->size;
        op->step = -1;
        op->phase = 0;
        op->busy = 5;
        if (!size)
            size = fileSize - offset;
        op->count = size + 128;
        op->size = size;
        slot->handler = cardHandleSectorTransferResult;
        result = 0;
    }
    done:
    irq_critical_lock(saved);
    return result;
}

void card_clear_active_slot_word(void)
{
    *(int *)g_card_op_state.slot = 0;
}

int card_file_sector_to_physical(const signed char *opBytes, int fileSector)
{
    return ((opBytes + (fileSector >> 6))[5] * 64) | (fileSector & 63);
}
