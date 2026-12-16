#include "save_block.h"
#include "cd_stream.h"
#include "menu_draw.h"
#include "crt_string.h"
#include "resident_boot_common.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gt2_units.h"
#include <memory.h>
#include <sys/types.h>
#include <libgte.h>
#include <libcd.h>
#include "input_stream.h"
#include "volume_directory.h"
#include "key_box.h"
#include <strings.h>
#include "car_gear_ratios.h"
#include "panel_label.h"
#include "clip_gouraud_polygon.h"
#include "spu_dma_transfer.h"
#include "vsync_list.h"
#include "checksum.h"
#include "display_state.h"
#include "matrix.h"
#include "resident_hooks.h"
#include "psx_scratchpad.h"
#include "gt2_volume_ids.h"

extern MATRIX *matrix_postmultiply_transform(MATRIX *m, MATRIX *rhs);
extern void SetupModelClipParameters(unsigned int context, unsigned int scale, unsigned int precision, unsigned int shift);

struct ClipBuffer;

extern void render_vehicle_model_with_clip_parameters(void *model);

/* Compose the view and vehicle transforms in scratchpad memory and apply the model's clipping parameters before rendering. */
void render_transformed_vehicle_model(unsigned char *view, unsigned char *vehicle, void **vehicle_model_data)
{
    struct spad_copy {
        unsigned int words[26];
    };
    struct model_hdr {
        unsigned char pad_0x0[24];
        unsigned short clip_precision;
        unsigned short clip_scale;
    };
    struct spad_copy *spad = PSX_SCRATCH(struct spad_copy);
    struct model_hdr *model = (struct model_hdr *)vehicle_model_data[1];

    *spad = *(struct spad_copy *)(view + 8);
    matrix_postmultiply_transform((MATRIX *)spad, (MATRIX *)(vehicle + 112));
    SetupModelClipParameters((unsigned int)spad, model->clip_scale, model->clip_precision, 12);
    render_vehicle_model_with_clip_parameters(model);
}

extern struct InstBank *inst_bank_relocate(struct InstBank *b, unsigned int spu_addr);
extern struct EngineSampleBank *engine_bank_relocate(struct EngineSampleBank *b, unsigned int spu_addr);
extern void dma_wait_spu(void);

/* Consume one CD sector, relocating the bank header before transferring samples to the SPU. Return one when the bank is complete. */
static unsigned int process_sound_bank_sector(unsigned int stream_address)
{
    struct BankHeader {
        unsigned int pad[4];
        unsigned int sample_size;
        unsigned int header_size;
    };
    struct BankStream {
        unsigned char *buffer;
        void *start;
        unsigned char *current;
        unsigned int result;
        unsigned int header_left;
        unsigned int length;
        unsigned int spu_addr;
        unsigned int sample_left;
        unsigned short carry;
        unsigned char state;
        unsigned char active;
        unsigned char mode;
    };
    struct BankStream *stream = (struct BankStream *)stream_address;
    unsigned char *src = stream->buffer;
    unsigned int size = 2048;
    unsigned int count;
    unsigned int carry;
    unsigned char *dst;
    unsigned int spu_address;
    unsigned int sample_bytes_left;
    unsigned int header_bytes_left;
    unsigned int aligned_transfer_bytes;

    stream->active = 1;
    switch (stream->state) {
    case 0:
        stream->result = stream->header_left = ((struct BankHeader *)src)->header_size;
        stream->sample_left = ((struct BankHeader *)src)->sample_size;
        stream->carry = 0;
        stream->state = 1;
    case 1:
        dst = stream->current;
        header_bytes_left = stream->header_left;
        count = header_bytes_left;
        if (count > size) {
            count = size;
        }
        stream->current += count;
        stream->header_left = header_bytes_left - count;
        bcopy(src, dst, count);
        if (stream->header_left != 0) {
            return 0;
        }
        if (stream->mode == 0) {
            inst_bank_relocate(stream->start, stream->spu_addr);
        } else {
            engine_bank_relocate(stream->start, stream->spu_addr);
        }
        src += count;
        size -= count;
        stream->state = 2;
    case 2:
        carry = stream->carry;
        src -= carry;
        size += carry;
        spu_address = stream->spu_addr;
        sample_bytes_left = stream->sample_left;
        if (size > sample_bytes_left) {
            size = sample_bytes_left;
        }
        carry = size & 15;
        aligned_transfer_bytes = size - carry;
        stream->carry = carry;
        stream->spu_addr = spu_address + aligned_transfer_bytes;
        stream->sample_left = sample_bytes_left - aligned_transfer_bytes;
        spu_start_dma_transfer(src, spu_address, size, 0);
        dma_wait_spu();
        bcopy(src + aligned_transfer_bytes, stream->buffer - carry, carry);
        if (stream->sample_left != 0) {
            return 0;
        }
        stream->state = 3;
    case 3:
        return 1;
    default:
        return 0;
    }
}

struct VolumeStream {
    void *buffer;
    void *start;
    void *current;
    int result;
    int header_left;
    unsigned int length;
    unsigned int remaining;
    char pad1c[6];
    char state;
    char active;
    char mode;
};

static struct VolumeStream s_sound_bank_stream;

extern int sound_bank_stream_sector_callback(unsigned int sector, unsigned int *header);
__asm__(".text\n"
        ".align 2\n"
        ".globl sound_bank_stream_sector_callback\n"
        "sound_bank_stream_sector_callback:\n"
        "\tmove $6, $5\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static unsigned int sound_bank_stream_callback_body(CdStreamDriverContext *, unsigned int, unsigned int)
    __asm__(".L_sound_bank_stream_callback_body_body");
/* Consume only the expected CD sector and stop streaming when the sound bank transfer completes. */
static unsigned int sound_bank_stream_callback_body(CdStreamDriverContext *driver, unsigned int sector, unsigned int sector_header_address)
{
    unsigned int result = 8;
    struct VolumeStream *stream = &s_sound_bank_stream;
    unsigned int next = sector + 1;
    unsigned int current = driver->active.start_sector;

    driver->sector = current;
    if (sector == current) {
        result = 0;
        driver->active.start_sector = next;
        CdGetSector(stream->buffer, 512);
        if (process_sound_bank_sector((unsigned int)stream)) {
            driver->streaming = 0;
            result = 2;
        }
    }
    return result;
}

/* Reset the bank stream cursor and processing state for a retry. */
static void reset_sound_bank_stream(void)
{
    struct VolumeStream *stream = &s_sound_bank_stream;

    stream->state = 0;
    stream->current = stream->start;
    stream->remaining = stream->length;
}

extern unsigned int g_volume_base_lba;

__asm__(
    ".text\n"
    ".align 2\n"
    ".globl stream_volume_sound_bank_by_index\n"
    "stream_volume_sound_bank_by_index:\n"
    "\tsub $4, $0, $4\n"
);

/* Read a volume sound bank through the sector callback and return its header size. */
int stream_volume_sound_bank(int id, unsigned char *dst, unsigned int length, int mode)
{
    struct VolumeStream *stream = &s_sound_bank_stream;
    struct {
        unsigned char pad[16];
        unsigned int data[512];
    } buffer;
    unsigned int sector;
    unsigned int size;

    if (id < 0) {
        id = g_volume_file_indices[-id];
    }
    sector = g_volume_base_lba + volume_entry_sector(id);
    size = volume_entry_size(id);
    stream->buffer = buffer.data;
    stream->start = dst;
    stream->current = dst;
    stream->length = length;
    stream->remaining = length;
    stream->state = 0;
    stream->mode = mode;
    cd_stream_prepare_buffer_read(0, sector, size, 0);
    g_cd_stream_state.queued.callback = sound_bank_stream_sector_callback;
    cd_stream_wait_until_idle(reset_sound_bank_stream);
    return stream->result;
}

extern unsigned long *gpu_alloc_flat_quad(unsigned long *ot, unsigned long rgb);
static short s_box_end_cap_points[13][2] = {
    { 0, -2048 },
    { 530, -1978 },
    { 1024, -1773 },
    { 1448, -1488 },
    { 1773, -1024 },
    { 1978, -530 },
    { 2048, 0 },
    { 1978, 530 },
    { 1773, 1024 },
    { 1448, 1488 },
    { 1024, 1773 },
    { 530, 1978 },
    { 0, 2048 },
};

/* Draw a centered rectangle with mirrored rounded ends, scaling the horizontal extent of each cap independently of its height. */
void DrawRoundedEndBox(unsigned long *ot, struct { unsigned int color; short x, y, w, h; } *box, int end_cap_scale)
{
    KeyRect *rect;
    short *quad;
    int i;
    int h = box->h;
    int radius = h * end_cap_scale;
    short w = box->w;
    short x = box->x;
    short y = box->y;
    short right = x + (w >> 1);
    short left = x - (w >> 1);

    rect = menu_alloc_clip(ot, box->color);
    rect->x = left;
    rect->y = y - (h >> 1);
    rect->w = box->w;
    rect->h = box->h;

    for (i = 0; i < 12; i += 2) {
        quad = (short *)gpu_alloc_flat_quad(ot, box->color);
        quad[2] = right + ((s_box_end_cap_points[i][0] * radius) >> 17);
        quad[3] = y + ((s_box_end_cap_points[i][1] * h) >> 12);
        quad[4] = right + ((s_box_end_cap_points[i + 1][0] * radius) >> 17);
        quad[5] = y + ((s_box_end_cap_points[i + 1][1] * h) >> 12);
        quad[8] = right + ((s_box_end_cap_points[i + 2][0] * radius) >> 17);
        quad[9] = y + ((s_box_end_cap_points[i + 2][1] * h) >> 12);
        quad[6] = right;
        quad[7] = y;

        quad = (short *)gpu_alloc_flat_quad(ot, box->color);
        quad[8] = left - ((s_box_end_cap_points[i][0] * radius) >> 17);
        quad[9] = y + ((s_box_end_cap_points[i][1] * h) >> 12);
        quad[4] = left - ((s_box_end_cap_points[i + 1][0] * radius) >> 17);
        quad[5] = y + ((s_box_end_cap_points[i + 1][1] * h) >> 12);
        quad[2] = left - ((s_box_end_cap_points[i + 2][0] * radius) >> 17);
        quad[3] = y + ((s_box_end_cap_points[i + 2][1] * h) >> 12);
        quad[6] = left;
        quad[7] = y;
    }
}

void seq_update(void);
void sound_update(void);

/* Update sound before advancing sequences on each registered VSync. */
static void update_sound_and_sequences_vsync(void)
{
    sound_update();
    seq_update();
}

unsigned g_overlay_archive_size;
static char s_sound_vsync_hook[16];
extern void vsync_list_add(struct VsyncList *list, struct VsyncHook *hook);

/* Register sound and sequence updates with the display VSync list. */
void install_sound_vsync_hook(void)
{
    struct {
        unsigned int pad_0x0[2];
        void (*callback)(void);
        unsigned int flags;
    } *hook = (void *)s_sound_vsync_hook;

    hook->callback = update_sound_and_sequences_vsync;
    hook->flags = 0x20000;
    vsync_list_add(&g_display_vsync_state.list, hook);
}

/* Unregister the sound update hook from the display VSync list. */
void remove_sound_vsync_hook(void)
{
    void *hook = s_sound_vsync_hook;

    vsync_list_remove(&g_display_vsync_state.list, hook);
}

static char s_invalid_lap_time_text[12] = "--:--:---";

static char g_replay_card_filename[20] = GT2_CARD_FILENAME_PREFIX "REPLAY";

/* Format milliseconds with three fractional digits below an hour and tenths for longer times; use the invalid marker at 100 hours or more. */
int format_lap_record_time(char *out, unsigned int time)
{
    int width = 5;
    int seconds, minutes, part, digit;

    if (time == ~0U)
        strcpy(out, s_invalid_lap_time_text);
    if (time < 3600000) {
        width = 4;
        minutes = time / 60000;
        time %= 60000;
        digit = minutes / 10;
        if (digit) {
            *out++ = '0' + digit;
            width = 5;
        }
        *out++ = '0' + minutes % 10;
        *out++ = ':';
        seconds = time / 1000;
        time %= 1000;
        part = time;
        digit = seconds / 10;
        *out++ = '0' + digit;
        *out++ = '0' + seconds % 10;
        *out++ = '.';
        digit = part / 100;
        *out++ = '0' + digit;
        part %= 100;
        digit = part / 10;
        *out++ = '0' + digit;
        *out++ = '0' + part % 10;
        *out = 0;
    } else if (time < 360000000) {
        width = 7;
        if (time >= 36000000) {
            width = 8;
            part = time / 36000000;
            time %= 36000000;
            *out++ = '0' + part;
        }
        part = time / 3600000;
        time %= 3600000;
        minutes = time / 60000;
        time %= 60000;
        *out++ = '0' + part;
        *out++ = ':';
        digit = minutes / 10;
        *out++ = '0' + digit;
        *out++ = '0' + minutes % 10;
        *out++ = ':';
        seconds = time / 1000;
        time %= 1000;
        digit = seconds / 10;
        *out++ = '0' + digit;
        *out++ = '0' + seconds % 10;
        *out++ = '.';
        part = time / 100;
        *out++ = '0' + part;
        *out = 0;
    } else {
        strcpy(out, s_invalid_lap_time_text);
    }
    return width;
}

/* Format the comparison time relative to the reference, using a distinct sign for equal times. */
void format_lap_time_difference(char *out, unsigned int reference_time, unsigned int comparison_time)
{
    unsigned int delta;
    int seconds, millis, millisecond_remainder, digit;

    if ((reference_time == ~0U) | (comparison_time == ~0U)) {
        strcpy(out, s_invalid_lap_time_text);
        return;
    }
    delta = reference_time - comparison_time;
    *out = '-';
    if (reference_time == comparison_time) {
        delta = 0;
        *out = '\xb1';
    } else if (reference_time < comparison_time) {
        delta = comparison_time - reference_time;
        *out = '+';
    }
    out++;
    if (delta >= 60000) {
        format_lap_record_time(out, delta);
        return;
    }
    seconds = delta / 1000;
    delta %= 1000;
    millis = delta;
    digit = seconds / 10;
    if (digit) {
        *out++ = '0' + digit;
    }
    *out++ = '0' + seconds % 10;
    *out++ = '.';
    digit = millis / 100;
    *out++ = '0' + digit;
    millisecond_remainder = millis % 100;
    digit = millisecond_remainder / 10;
    *out++ = '0' + digit;
    *out++ = '0' + millisecond_remainder % 10;
    *out = 0;
}

extern int crt_sprintf_gtos_alias(char *, const char *, ...);

/* Clamp the input to 99999 and print its quotient and remainder on division by 100 without zero-padding the remainder. */
void format_clamped_hundredths(char *out, unsigned int value)
{
    if (value > 99999)
        value = 99999;
    crt_sprintf_gtos_alias(out, "%d.%d", value / 100, value % 100);
}

typedef struct {
    unsigned char field_0x0;
    signed char field_0x1;
} DecimalDigitPair;

/* Write decimal digits with comma separators every three digits from the right. */
void formatUnsignedNumber(char *dst, unsigned int val)
{
    char buf[64];
    int decimal_place = 10000000;
    int started = 0;
    int len;
    int digits_until_separator;
    int next_digit;

    if (val == 0) {
        *dst++ = '0';
        *dst = '\0';
        return;
    }

    len = 0;
    while (1) {
        unsigned int digit = val / decimal_place;
        if ((digit != 0) | (started != 0)) {
            buf[len] = digit + '0';
            started = 1;
            len++;
            val -= digit * decimal_place;
        }
        if (decimal_place == 1) {
            break;
        }
        decimal_place /= 10;
    }
    GT2_FINISH_CREDIT_DIGITS(buf, len);

    digits_until_separator = len % 3;
    if (digits_until_separator == 0) {
        digits_until_separator = 3;
    }

    *dst = buf[0];
    next_digit = (unsigned char)buf[1];
    len = 0;
    goto check;
loop:
    if (--digits_until_separator == 0) {
        *dst++ = ',';
        digits_until_separator = 3;
    }
    len++;
    *dst = buf[len];
    next_digit = buf[len + 1];
check:
    dst++;
    if (next_digit != 0) {
        goto loop;
    }
    *dst = '\0';
}

/* Store the usable sector capacity and mark all 960 allocation entries free. */
static void init_replay_sector_table(unsigned short *table, int sector_capacity)
{
    int count = 960;
    int i;

    for (i = count - 1; i >= 0; --i)
        table[i + 1] = count;
    table[0] = sector_capacity;
}

/* Link the listed sectors in order and terminate the last allocation entry with -1. */
static void link_replay_sector_chain(unsigned int sector_table_address, unsigned int sector_list_address)
{
    struct {
        short count;
        short entries[960];
    } *table = (void *)sector_table_address, *blocks = (void *)sector_list_address;
    int count = blocks->count;
    int i = 0;

    while (1) {
        int current_sector;
        if (!(i < count)) {
            break;
        }
        current_sector = blocks->entries[i];
        if (i == count - 1) {
            table->entries[current_sector] = -1;
        } else {
            int previous_sector = current_sector;
            current_sector = blocks->entries[i + 1];
            table->entries[previous_sector] = current_sector;
        }
        i++;
    }
}

/* Follow the allocation chain to its terminator, marking each visited sector free. */
static void free_replay_sector_chain(short *table, int index)
{
    do {
        short *entry = table + index;
        index = entry[1];
        entry[1] = 960;
    } while (index != -1);
}

/* Collect free sectors without modifying the allocation table; clear the output count if the request cannot be met. */
static unsigned int collect_free_replay_sectors(unsigned int sector_table_address, unsigned int sectors_needed, unsigned int sector_list_address)
{
    struct {
        short count;
        short entries[960];
    } *table = (void *)sector_table_address, *blocks = (void *)sector_list_address;
    int i = 0;
    int sectors_found = 0;

    blocks->count = sectors_needed;
    while (1) {
        if (!(i < table->count)) {
            break;
        }
        if (table->entries[i] == 960) {
            sectors_found++;
            blocks->entries[sectors_found - 1] = i;
            if (--sectors_needed == 0) {
                return 1;
            }
        }
        i++;
    }
    blocks->count = 0;
    return 0;
}

/* Expand a linked allocation chain into a counted sector list, returning zero if the chain reaches a free sector. */
static int collect_replay_sector_chain(short *sector_table, int index, unsigned short *sector_list)
{
    struct {
        short count;
        short entries[960];
    } *table = sector_table, *blocks = sector_list;
    int count = 1;
    int i = 0;

    while (1) {
        i++;
        blocks->entries[i - 1] = index;
        index = table->entries[index];
        if (index == 960) {
            break;
        }
        if (index == -1) {
            blocks->count = count;
            return count;
        }
        count++;
    }
    blocks->count = 0;
    return 0;
}

/* Count free allocation entries within the replay directory's usable sector capacity. */
int countFreeSectors(unsigned int sector_table_address)
{
    short *table = (short *)sector_table_address;
    int count = 0;
    int i;

    for (i = 0; i < table[0]; i++) {
        count += (table[i + 1] == 960);
    }
    return count;
}

/* Count allocated sectors, including the final sector of each replay chain. */
unsigned int countUsedSectors(unsigned int sector_table_address)
{
    short *table = (short *)sector_table_address;
    int count = 0;
    int i;

    for (i = 0; i < table[0]; i++) {
        count += (table[i + 1] != 960);
    }
    return count;
}

/* Copy the terminated card entry name and return the destination address. */
unsigned int CopyCardEntryName(char *dst, const char *src)
{
    return (unsigned int)strcpy(dst, src);
}

extern char *crt_strncpy_no_pad(char *, const char *, int);

void FormatReplayEntryDisplayText(void *entry_info, char *display_text)
{
    char *src = (char *)entry_info;

    if (src[63] != 0) {
        crt_strncpy_no_pad(display_text, src + 32, 31);
        memcpy(display_text + 31, "..", 3);
    } else {
        strcpy(display_text, src + 32);
    }
}


void SetReplayEntryDisplayText(entry_info, text)
    void *entry_info;
    const char *text;
{
    char *dst = (char *)entry_info;

    if (crt_strlen(text) < 32) {
        strcpy(dst + 32, text);
    } else {
        crt_strncpy_no_pad(dst + 32, text, 31);
        dst[63] = '?';
    }
}

static unsigned char g_replay_card_title_eucjp[32] = {
    163, 199, 163, 212, 163, 178, 161, 161, 163, 210, 163, 229, 163, 240, 163, 236, 163, 225, 163,
    249, 161, 161, 163, 198, 163, 233, 163, 236, 163, 229, 0, 0,
};
static unsigned char s_replay_card_icon_palette[32] = {
    66, 8, 139, 57, 73, 45, 40, 102, 173, 118, 7, 37, 131, 20, 229, 32, 120, 115, 0,
    128, 189, 42, 249, 21, 14, 13, 101, 4, 150, 78, 83, 21,
};
static unsigned char s_replay_card_icon_frames[384] = {
    51, 51, 51, 67, 68, 68, 68, 132, 51, 68, 68, 68, 68, 68, 136, 136, 67, 68, 68,
    68, 136, 136, 136, 136, 67, 52, 81, 86, 142, 136, 136, 136, 67, 1, 0, 86, 238, 142,
    136, 136, 49, 30, 238, 191, 232, 238, 232, 142, 238, 238, 170, 255, 170, 170, 170, 142, 174,
    238, 186, 255, 187, 187, 187, 43, 174, 170, 170, 170, 219, 253, 255, 108, 170, 170, 170, 186,
    124, 197, 220, 125, 252, 204, 252, 255, 125, 213, 96, 133, 7, 153, 153, 153, 9, 118, 130,
    24, 0, 153, 0, 96, 87, 18, 17, 33, 118, 135, 136, 37, 34, 17, 33, 34, 118, 136,
    85, 37, 34, 34, 34, 34, 136, 118, 87, 85, 37, 34, 34, 34, 51, 51, 51, 67, 68,
    68, 68, 132, 51, 68, 68, 68, 68, 68, 136, 136, 67, 68, 68, 68, 136, 136, 136, 136,
    67, 52, 81, 86, 142, 136, 136, 136, 67, 1, 0, 86, 238, 142, 136, 136, 49, 30, 238,
    191, 232, 238, 232, 142, 238, 238, 170, 255, 170, 170, 170, 142, 174, 238, 186, 255, 187, 187,
    187, 43, 174, 170, 170, 170, 219, 253, 255, 108, 170, 170, 170, 186, 124, 197, 220, 125, 252,
    204, 252, 255, 125, 213, 96, 21, 7, 153, 153, 153, 9, 118, 136, 17, 0, 153, 0, 96,
    87, 130, 17, 33, 118, 119, 85, 37, 34, 17, 33, 34, 118, 119, 85, 37, 34, 34, 34,
    34, 136, 118, 87, 85, 37, 34, 34, 34, 51, 51, 51, 67, 68, 68, 68, 132, 51, 68,
    68, 68, 68, 68, 136, 136, 67, 68, 68, 68, 136, 136, 136, 136, 67, 52, 81, 86, 142,
    136, 136, 136, 67, 1, 0, 86, 238, 142, 136, 136, 49, 30, 238, 191, 232, 238, 232, 142,
    238, 238, 170, 255, 170, 170, 170, 142, 174, 238, 186, 255, 187, 187, 187, 43, 174, 170, 170,
    170, 219, 253, 255, 108, 170, 170, 170, 186, 124, 197, 220, 125, 252, 204, 252, 255, 125, 213,
    96, 21, 7, 153, 153, 153, 9, 118, 18, 17, 0, 153, 0, 96, 136, 24, 17, 33, 118,
    119, 85, 136, 34, 17, 33, 34, 118, 119, 85, 37, 34, 34, 34, 34, 102, 118, 87, 85,
    37, 34, 34, 34,
};
extern unsigned int crt_memcpy(void *dst, const void *src, unsigned int size);

void InitializeReplayDirectory(void *directory_buffer, int card_block_count)
{
    unsigned char *dst = (unsigned char *)directory_buffer;
    short sector_capacity;

    card_init_save_header(dst);
    dst[3] = card_block_count;
    dst[2] = 19;
    card_set_save_title((unsigned int)dst, (unsigned int)g_replay_card_title_eucjp);
    crt_memcpy(dst + 96, s_replay_card_icon_palette, 32);
    crt_memcpy(dst + 128, s_replay_card_icon_frames, 128);
    crt_memcpy(dst + 256, s_replay_card_icon_frames + 128, 128);
    crt_memcpy(dst + 384, s_replay_card_icon_frames + 256, 128);
    sector_capacity = (card_block_count << 6) - 43;
    dst[512] = 0;
    *(short *)(dst + 514) = sector_capacity;
    init_replay_sector_table((unsigned short *)(dst + 516), sector_capacity);
}

struct ReplayEntry {
    char header[80];
    short first;
    short count;
    unsigned int size;
    unsigned int checksum;
};

struct ReplayDirectory {
    unsigned char header[512];
    signed char count;
    char pad[1];
    short max_blocks;
    short table[961];
    struct ReplayEntry entries[32];
    unsigned int checksum;
};

static __inline__ short replay_entry_get_first(const struct ReplayEntry *e)
{
    return e->first;
}

static __inline__ short replay_entry_get_count(const struct ReplayEntry *e)
{
    return e->count;
}

/* Check directory bounds, sector allocation totals and the directory checksum before accepting a replay directory. */
unsigned int ValidateReplayDirectory(struct ReplayDirectory *dir)
{
    int ok;
    int allocated_sector_count;
    int i;

    ok = 1;
    ok &= (dir->header[3] <= 15);
    ok &= (dir->header[3] >= 2);
    i = dir->count;
    if (i < 0 || i > 32) {
        return 0;
    }
    ok &= (dir->max_blocks == dir->table[0]);
    allocated_sector_count = 0;
    i = 0;
    while (1) {
        if (!(i < dir->count)) {
            break;
        }
        if (replay_entry_get_first(&dir->entries[i]) >= dir->max_blocks) {
            return 0;
        }
        allocated_sector_count += replay_entry_get_count(&dir->entries[i]);
        i++;
    }
    ok &= (countUsedSectors((unsigned int)dir->table) == allocated_sector_count);
    ok &= (dir->checksum == compute_data_checksum((unsigned int)dir, 0x1508));
    return ok;
}

typedef struct {
    unsigned char pad_0x0[2524];
    unsigned int data_size;
    unsigned int data_checksum;
} ReplayDirectoryEntryDataView;

static __inline__ unsigned int replay_entry_get_size(const struct ReplayEntry *e)
{
    return e->size;
}

static __inline__ unsigned int replay_entry_get_checksum(const struct ReplayEntry *e)
{
    return e->checksum;
}

/* Verify the supplied replay data against the entry's stored byte count and checksum. */
unsigned int ReadReplayDirectoryEntryData(unsigned int directory_address, int entry_index, unsigned int data_address)
{
    struct ReplayDirectory *dir = (struct ReplayDirectory *)directory_address;

    return replay_entry_get_checksum(&dir->entries[entry_index]) ==
           compute_data_checksum(data_address, replay_entry_get_size(&dir->entries[entry_index]));
}

unsigned int ReplayEntryTypeIsNotOne(unsigned int directory_address, unsigned int entry_index)
{
    unsigned int type_is_not_one;

    type_is_not_one = *(unsigned char *)(void *)(entry_index * 92 + directory_address + 2506) != 1;
    return type_is_not_one;
}

/* Return 1 for a full directory, 2 for insufficient sectors, or 0 if the replay fits, crediting sectors reclaimed by replacement. */
unsigned int CheckReplayDirectorySpace(unsigned int directory_address, int entry_index, unsigned int data_size)
{
    struct {
        char header[512];
        signed char count;
        char pad[1];
        short max_blocks;
        short table[961];
        struct {
            char header[80];
            short first;
            short count;
            unsigned int size;
            unsigned int checksum;
        } entries[32];
        unsigned int checksum;
    } *dir = (void *)directory_address;
    int free_sectors;
    int required_sectors;

    free_sectors = countFreeSectors((unsigned int)dir->table);
    required_sectors = (data_size + 127) >> 7;
    if (entry_index < 0) {
        if (dir->count == 32) {
            return 1;
        }
    } else {
        free_sectors += (entry_index + dir->entries)->count;
    }
    return (free_sectors < required_sectors) << 1;
}

/* Recompute the directory checksum over all bytes preceding the checksum field. */
void UpdateReplayDirectoryChecksum(unsigned int directory_address)
{
    unsigned int checksum;

    checksum = compute_data_checksum(directory_address, 0x1508);
    *(unsigned int *)(void *)(directory_address + 0x1508) = checksum;
}

/* Set the starting sector of the replay entry's allocation chain. */
static __inline__ void replay_entry_set_first(struct ReplayEntry *e, int v)
{
    e->first = v;
}

static __inline__ void replay_entry_set_count(struct ReplayEntry *e, int v)
{
    e->count = v;
}

/* Record the unrounded replay payload size in bytes. */
static __inline__ void replay_entry_set_size(struct ReplayEntry *e, unsigned int v)
{
    e->size = v;
}

static __inline__ void replay_entry_set_checksum(struct ReplayEntry *e, unsigned int v)
{
    e->checksum = v;
}

/* Allocate a sector chain for a new or replacement replay and update the entry and directory checksums. */
unsigned int WriteReplayDirectoryEntry(struct ReplayDirectory *dir, int index, struct ReplayEntry *entry,
                          const unsigned char *data, unsigned int size, short *blocks)
{
    int entry_count_increment = 1;
    unsigned int sector_count = (size + 127) >> 7;

    if (CheckReplayDirectorySpace((unsigned int)dir, index, size))
        return 0;
    if (index >= 0) {
        free_replay_sector_chain(dir->table, replay_entry_get_first(&dir->entries[index]));
        entry_count_increment = 0;
    } else {
        index = dir->count;
    }
    if (!collect_free_replay_sectors((unsigned int)dir->table, sector_count, (unsigned int)blocks))
        return 0;
    link_replay_sector_chain((unsigned int)dir->table, (unsigned int)blocks);
    dir->entries[index] = *entry;
    replay_entry_set_first(&dir->entries[index], blocks[1]);
    replay_entry_set_count(&dir->entries[index], blocks[0]);
    replay_entry_set_size(&dir->entries[index], size);
    replay_entry_set_checksum(&dir->entries[index], compute_data_checksum(data, size));
    dir->count += entry_count_increment;
    dir->checksum = compute_data_checksum((unsigned char *)dir, 0x1508);
    return 1;
}

/* Release the replay's sector chain and compact the remaining directory entries without recomputing the checksum. */
void RemoveReplayDirectoryEntry(struct ReplayDirectory *dir, int index)
{
    free_replay_sector_chain(dir->table, replay_entry_get_first(&dir->entries[index]));
    while (1) {
        if (!(index < dir->count - 1)) {
            break;
        }
        dir->entries[index] = dir->entries[index + 1];
        index++;
    }
    dir->count--;
}

extern unsigned char *card_find_dir_entry(int port, const char *name);

/* Look up the replay filename on the selected memory card and return the directory entry address or zero. */
unsigned int card_has_replay_file(unsigned char *unused, int port)
{
    return card_find_dir_entry(port, &g_replay_card_filename[0]);
}

extern unsigned int card_begin_file_transfer(int command, int port, void *name, void *buffer, int offset, int size, void *arg);

/* Start creating the replay file using the card block count stored in its header. */
unsigned int card_start_replay_file_creation(unsigned char *header, int port)
{
    return card_begin_file_creation(port, &g_replay_card_filename[0], (unsigned int)header[3] << 13);
}

/* Start writing the 43-sector replay directory at the beginning of the card file. */
int card_start_replay_directory_write(unsigned char *directory_buffer, int port)
{
    return card_begin_file_transfer(7, port, &g_replay_card_filename[0], directory_buffer, 0, 0x1580, 0);
}

/* Write the sector-rounded replay payload through the supplied sector list, skipping its count word. */
unsigned int card_start_replay_entry_write(int unused, unsigned int port, unsigned int data_address, unsigned int data_size, unsigned int sector_list_address)
{
    return card_begin_file_transfer(7, port, &g_replay_card_filename[0], (void *)data_address, 0x1580, (data_size + 127) & ~127, (void *)(sector_list_address + 2));
}

/* Start reading the 43-sector replay directory from the beginning of the card file. */
unsigned int card_start_replay_directory_read(unsigned int directory_address, int port)
{
    return card_begin_file_transfer(6, port, &g_replay_card_filename[0], (void *)directory_address, 0, 0x1580, 0);
}

/* Collect the entry's sector chain and start a card read rounded up to whole 128-byte sectors. */
unsigned int card_start_replay_entry_read(unsigned char *directory_buffer, int port, int index, unsigned char *buffer, unsigned short *blocks)
{
    struct ReplayDirectory *dir = (struct ReplayDirectory *)directory_buffer;
    unsigned int size = replay_entry_get_size(&dir->entries[index]);

    collect_replay_sector_chain(dir->table, replay_entry_get_first(&dir->entries[index]), blocks);
    return card_begin_file_transfer(6, port, &g_replay_card_filename[0], buffer, 0x1580, (size + 127) & ~127, blocks + 1);
}


/* Copy the requested bytes and advance the write cursor by the byte count rounded up to four. */
static unsigned int pack_aligned_replay_data(unsigned int write_cursor, unsigned int source_address, unsigned int byte_count)
{
    crt_memcpy(write_cursor, source_address, byte_count);
    return write_cursor + (byte_count + 3 & 0xfffffffc);
}

/* Restore the requested bytes and advance the read cursor past the four-byte-aligned record. */
static void *unpack_aligned_replay_data(unsigned int read_cursor, unsigned int destination_address, unsigned int byte_count)
{
    crt_memcpy(destination_address, read_cursor, byte_count);
    return (void *)(read_cursor + (byte_count + 3 & 0xfffffffc));
}

static unsigned int pack_replay_car_count(unsigned int write_cursor, unsigned int count_address)
{
    unsigned char car_count;

    car_count = *(unsigned char *)(void *)count_address;
    *(unsigned char *)(void *)write_cursor = car_count;
    return write_cursor + 4;
}

static unsigned int unpack_replay_car_count(unsigned int read_cursor, unsigned int count_address)
{
    unsigned short car_count;

    car_count = (unsigned short)(short)*(char *)(void *)read_cursor;
    *(unsigned short *)(void *)count_address = car_count;
    return read_cursor + 4;
}

static __inline__ unsigned char *get_race_block_base(void)
{
    return g_race_block_base;
}

/* Pack the stream's recorded payload and 25 fixed bytes, returning the next aligned write position. */
static __inline__ unsigned int pack_replay_input_stream(unsigned int p, struct InputStream *stream)
{
    return pack_aligned_replay_data(p, (unsigned int)stream, stream->size + 25);
}

/* Serialize the race header and mode-specific player or car input streams, returning the packed byte count. */
unsigned int pack_race_replay(unsigned int dst)
{
    unsigned char *hdr = get_race_block_base() + 0xbf7c;
    unsigned int p;
    int mode;

    p = pack_aligned_replay_data(dst, (unsigned int)hdr, 1420);
    mode = hdr[10];
    if (mode != 6) {
        int count = (mode == 0) ? 2 : 1;
        int i = 0;

        while (1) {
            unsigned char *sub;

            if (!(i < count)) {
                break;
            }
            if (mode != 0) {
                p = pack_aligned_replay_data(p, (unsigned int)(get_race_block_base() + 0x14fda + i * 448), 448);
            }
            sub = get_race_block_base() + 0xc5a8 + i * 17688;
            p = pack_aligned_replay_data(p, (unsigned int)sub, 252);
            p = pack_replay_input_stream(p, (struct InputStream *)(sub + 252));
            i++;
        }
    } else {
        unsigned char *sub = get_race_block_base() + 0xc5a8;
        int count;
        int i;

        p = pack_aligned_replay_data(p, (unsigned int)sub, 252);
        p = pack_replay_car_count(p, (unsigned int)(sub + 252));
        count = *(short *)(sub + 252);
        i = 0;
        while (1) {
            unsigned char *car;

            if (!(i < count)) {
                break;
            }
            car = sub + 256 + i * 4348;
            p = pack_aligned_replay_data(p, (unsigned int)car, 224);
            p = pack_replay_input_stream(p, (struct InputStream *)(car + 224));
            i++;
        }
    }
    return p - dst;
}

extern void race_reset_lap_log(unsigned int);

/* Restore the replay header and mode-specific records, resetting the destination lap logs before loading input streams. */
void unpack_race_replay(unsigned int src, int player)
{
    unsigned char *replay_header = get_race_block_base() + 0xbf7c;
    unsigned char *p;
    int mode;

    p = unpack_aligned_replay_data(src, (unsigned int)replay_header, 1420);
    mode = replay_header[10];
    if (mode != 6) {
        int count = (mode == 0) ? 2 : 1;
        int i = 0;

        while (1) {
            unsigned char *sub;
            unsigned char *stream_base;
            int index;

            if (!(i < count)) {
                break;
            }
            if (mode != 0) {
                unsigned char *record = get_race_block_base() + 0x14fda + (i + player) * 448;
                p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)record, 448);
            }
            index = i;
            if (player) {
                index++;
            }
            sub = get_race_block_base() + 0xc5a8 + index * 17688;
            race_reset_lap_log((unsigned int)sub);
            p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)sub, 252);
            index = i;
            if (player) {
                index++;
            }
            stream_base = get_race_block_base() + 0xc5a8 + index * 17688;
            p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)(stream_base + 252), ((struct InputStream *)p)->size + 25);
            i++;
        }
    } else {
        unsigned char *sub = get_race_block_base() + 0xc5a8;
        int count;
        int i;

        race_reset_lap_log((unsigned int)sub);
        p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)sub, 252);
        p = (unsigned char *)unpack_replay_car_count((unsigned int)p, (unsigned int)(sub + 252));
        count = *(short *)(sub + 252);
        i = 0;
        while (1) {
            unsigned char *car;

            if (!(i < count)) {
                break;
            }
            car = sub + 256 + i * 4348;
            p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)car, 224);
            p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)(car + 224), ((struct InputStream *)p)->size + 25);
            i++;
        }
    }
}

/* Serialize the second slot's single-car header, player record, car record and input stream. */
unsigned int pack_single_car_replay(unsigned int dst)
{
    unsigned char *sub = get_race_block_base() + 0x10ac0;
    unsigned int p;

    p = pack_aligned_replay_data(dst, (unsigned int)(get_race_block_base() + 0xc0a8), 208);
    p = pack_aligned_replay_data(p, (unsigned int)(get_race_block_base() + 0x1519a), 448);
    do {
        p = pack_aligned_replay_data(p, (unsigned int)(sub + 256), 224);
        p = pack_replay_input_stream(p, (struct InputStream *)(sub + 480));
    } while (0);
    return p - dst;
}

/* Restore the single-car records and input stream into the second slot and return the next aligned read address. */
unsigned int unpack_single_car_replay(unsigned int read_cursor)
{
    unsigned char *base = g_race_block_base;
    unsigned char *sub = base + 0x10ac0;
    unsigned char *p;

    p = unpack_aligned_replay_data(read_cursor, (unsigned int)(base + 0xc0a8), 208);
    p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)(base + 0x1519a), 448);
    p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)(sub + 256), 224);
    p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)(sub + 480), *(unsigned short *)(p + 16) + 25);
    return (unsigned int)p;
}

/* Copy the saved replay header and complete replay slot into the second player position, setting the header slot byte to two. */
void copy_replay_data_to_second_slot(unsigned char *replay_data)
{
    struct Copy208 {
        unsigned int words[52];
    };
    struct Copy17688 {
        unsigned char bytes[17688];
    };
    unsigned char *dst = get_race_block_base() + 0xc0a8;

    *(struct Copy208 *)dst = *(struct Copy208 *)(replay_data + 92);
    dst[142] = 2;
    replay_data += 1580;
    *(struct Copy17688 *)(get_race_block_base() + 0x10ac0) = *(struct Copy17688 *)replay_data;
}

static int g_license_class_volume_order[2] = { 33619971, 1284 };

/* Map the license class through the volume ordering table and select a test within its ten-entry group. */
unsigned int get_license_test_volume_index(unsigned int license_class, unsigned int test_index)
{
    
    unsigned int volume_index;

    volume_index = (unsigned int)g_volume_file_indices[GT2_VOL_LICENSE_A] + ((int)*(char *)(void *)(license_class + (unsigned int)&g_license_class_volume_order[0]) * 10) + test_index;
    return volume_index;
}

/* Populate the first player record from the second replay slot and optionally mark the replay as copied. */
void copy_second_replay_slot_to_first_player_record(void)
{
    struct Copy448 {
        unsigned char bytes[448];
    };
    unsigned char *dst = get_race_block_base() + 0x14fda;
    unsigned char *second_replay_slot = get_race_block_base() + 0x10ac0;
#if GT2_MARK_COPIED_REPLAY
    unsigned char *replay_header;
#endif

    *(struct Copy448 *)dst = *(struct Copy448 *)(second_replay_slot + 252);
#if GT2_MARK_COPIED_REPLAY
    replay_header = get_race_block_base() + 0xbf7c;
    replay_header[9] = 1;
#endif
}

/* Return the game save byte count including the card header and trailing checksum. */
unsigned int GetGameSaveByteSize(void)
{
    return 0x7ea0;
}

/* Round the game save size up to whole 8192-byte memory card blocks. */
unsigned int GetGameSaveBlockCount(void)
{
    unsigned int save_bytes;
    int block_aligned_bytes;

    save_bytes = GetGameSaveByteSize();
    block_aligned_bytes = save_bytes + 0x1fff & 0xffffe000;
    if (block_aligned_bytes < 0) {
        block_aligned_bytes = block_aligned_bytes + 8191;
    }
    return block_aligned_bytes >> 13;
}

static char g_game_save_card_filename[20] = GT2_CARD_FILENAME_PREFIX "GAME";

static int g_game_save_card_title[7] = {
    -727464029, -1583238493, -509360221, -442241629, -962354783, -324802141, 58787,
};
static int s_game_save_card_icon_palette[8] = {
    -2078243807, -2146992125, -2146724768, -1398764445, -2146074608, -1662544726, -1246910134,
    -692731376,
};
static char s_game_save_card_icon_frames[384] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x77, 0x17, 0x00, 0x23, 0x00, 0x00,
    0x10, 0x77, 0x77, 0x07, 0x20, 0x23, 0x00, 0x00, 0x70, 0x77, 0x44, 0x31, 0x25, 0x02, 0x00, 0x00,
    0x74, 0x07, 0x11, 0x50, 0x05, 0x00, 0x00, 0x00, 0x77, 0x00, 0x74, 0x86, 0x03, 0x00, 0x00, 0x00,
    0x47, 0x10, 0x77, 0x83, 0xba, 0x66, 0x11, 0x00, 0x47, 0x10, 0x44, 0xda, 0xbc, 0x6b, 0x26, 0x01,
    0x74, 0x01, 0x00, 0xdc, 0xbc, 0x01, 0x12, 0x01, 0x40, 0x04, 0x00, 0xb6, 0x66, 0x10, 0x16, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x10, 0x66, 0x16, 0x00, 0x00, 0x00, 0x00, 0x20, 0xbb, 0x66, 0x01, 0x00,
    0x00, 0x00, 0x00, 0xc6, 0xbb, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0xcb, 0xbb, 0x16, 0x11, 0x00,
    0x00, 0x00, 0x00, 0xbb, 0x6b, 0x26, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x74, 0x47, 0x20, 0x89, 0x05, 0x00,
    0x00, 0x44, 0x77, 0x17, 0x50, 0x99, 0x03, 0x00, 0x10, 0x44, 0x44, 0x51, 0x59, 0x33, 0x00, 0x00,
    0x41, 0x04, 0x10, 0x92, 0x29, 0x00, 0x00, 0x00, 0x41, 0x00, 0x74, 0x96, 0x08, 0x00, 0x00, 0x00,
    0x14, 0x00, 0x77, 0x95, 0xdd, 0xee, 0xcd, 0x06, 0x11, 0x00, 0x14, 0xfa, 0xff, 0xef, 0xee, 0xbd,
    0x11, 0x01, 0x00, 0xfd, 0xff, 0x16, 0xee, 0xcd, 0x10, 0x01, 0x00, 0xc6, 0xbc, 0xb0, 0xee, 0xbd,
    0x00, 0x00, 0x00, 0x00, 0x60, 0xed, 0xde, 0x0b, 0x00, 0x00, 0x00, 0x60, 0xed, 0xee, 0x6c, 0x00,
    0x00, 0x00, 0x00, 0xd6, 0xee, 0x6d, 0x00, 0x00, 0x00, 0x00, 0x00, 0xdc, 0xee, 0xcc, 0xbb, 0x6b,
    0x00, 0x00, 0x00, 0xdc, 0xdd, 0xdd, 0xcc, 0x6b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x11, 0x20, 0x85, 0x05, 0x00,
    0x00, 0x00, 0x11, 0x11, 0x30, 0x88, 0x03, 0x00, 0x00, 0x00, 0x10, 0x20, 0x35, 0x33, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x30, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x31, 0x03, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x11, 0x32, 0xba, 0xdd, 0xdd, 0x0b, 0x01, 0x00, 0x00, 0xb2, 0xdc, 0xed, 0xff, 0xdf,
    0x00, 0x00, 0x00, 0xb6, 0xdc, 0x12, 0xff, 0xff, 0x00, 0x00, 0x00, 0x61, 0x66, 0xb0, 0xfe, 0xdf,
    0x00, 0x00, 0x00, 0x00, 0x20, 0xec, 0xee, 0x1c, 0x00, 0x00, 0x00, 0x10, 0xcb, 0xdd, 0x6c, 0x00,
    0x00, 0x00, 0x00, 0x60, 0xcb, 0x6c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x66, 0xbb, 0xbb, 0xcc, 0xbc,
    0x00, 0x00, 0x00, 0x66, 0xb6, 0xcc, 0xdd, 0xcd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

/* Initialize the game save block count, title, icon palette and three animation frames. */
void card_init_game_save_header(unsigned char *buffer)
{
    unsigned int card_block_count;

    card_init_save_header(buffer);
    card_block_count = ((unsigned int (*)(void *))GetGameSaveBlockCount)(buffer);
    *(unsigned char *)((char *)buffer + 3) = card_block_count;
    *(unsigned char *)((char *)buffer + 2) = 19;
    card_set_save_title((unsigned int)buffer, (unsigned int)&g_game_save_card_title[0]);
    crt_memcpy((char *)buffer + 96, &s_game_save_card_icon_palette[0], 32);
    crt_memcpy((char *)buffer + 128, s_game_save_card_icon_frames, 128);
    crt_memcpy((char *)buffer + 256, s_game_save_card_icon_frames + 128, 128);
    crt_memcpy((char *)buffer + 384, s_game_save_card_icon_frames + 256, 128);
}

unsigned int card_has_save_block(void *unused, int port)
{
    return card_find_dir_entry(port, &g_game_save_card_filename[0]);
}

/* Create the game save file using the header's count of 8192-byte blocks. */
int card_start_game_save_creation(const unsigned char *save_header, int port)
{
    return card_begin_file_creation(port, &g_game_save_card_filename[0], (unsigned int)((unsigned char *)save_header)[3] << 13);
}

/* Return the game save transfer length rounded up to a whole 128-byte card sector. */
unsigned int GetCardTransferTotal(unsigned char *unused)
{
    return (GetGameSaveByteSize() + 127) & ~127;
}

/* Start writing the sector-rounded game save from the beginning of the card file. */
unsigned int card_start_block_write(unsigned char *unused, int port, unsigned char *buffer)
{
    int size = (GetGameSaveByteSize() + 127) & ~127;

    return card_begin_file_transfer(7, port, &g_game_save_card_filename[0], buffer, 0, size, 0);
}

/* Start reading the sector-rounded game save from the beginning of the card file. */
unsigned int card_start_block_read(unsigned char *unused, int port, unsigned char *buffer)
{
    int size = (GetGameSaveByteSize() + 127) & ~127;

    return card_begin_file_transfer(6, port, &g_game_save_card_filename[0], buffer, 0, size, 0);
}

/* Combine the card header and game state, then append a checksum over both. */
void card_pack_game_save(const unsigned char *header, unsigned char *buffer, int size)
{
    unsigned char *data = buffer;
    unsigned char *src = g_race_block_base;

    crt_memcpy(data, header, 512);
    crt_memcpy(data + 512, src, 31900);
    *(unsigned int *)(data + 32412) = compute_data_checksum(data, 32412);
}

/* Restore game state after the card header and reload controller level calibrations. */
void card_restore_game_save(unsigned char *unused, unsigned char *data)
{
    unsigned char *dst = g_race_block_base;

    crt_memcpy(dst, data + 512, 31900);
    loadPadLevelCalibrations(dst);
}

/* Restore the saved best-record block into the race state. */
void card_copy_saved_best_records(int unused, unsigned char *src)
{
    unsigned char *dst = g_race_block_base;

    bcopy(src + 15988, dst + 31900, 16424);
}

unsigned int card_get_saved_best_records(unsigned int unused, unsigned int base)
{
    return base + 0x3e74;
}

unsigned int card_get_saved_records(unsigned int unused, unsigned int base)
{
    return base + 0x418;
}

unsigned int card_get_saved_record_table(unsigned int unused, unsigned int base)
{
    return base + 0x1618;
}

unsigned int card_get_saved_record_list_a(unsigned int unused, unsigned int save_base)
{
    return save_base + 0x3c88;
}

unsigned int card_get_saved_record_list_b(unsigned int unused, unsigned int save_base)
{
    return save_base + 0x3d2c;
}

unsigned int card_get_saved_record_list_c(unsigned int unused, unsigned int save_base)
{
    return save_base + 0x3dd0;
}

/* Compare the stored game save checksum with the checksum of the header and saved state. */
int card_validate_read_block(unsigned char *unused, unsigned char *data)
{
    unsigned int stored = *(unsigned int *)(data + 32412);

    return stored == compute_data_checksum(data, 32412);
}
