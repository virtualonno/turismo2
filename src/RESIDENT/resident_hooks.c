#include "resident_boot_common.h"
#include "gt2_config.h"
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

extern MATRIX *matrix_postmultiply_transform(MATRIX *m, MATRIX *rhs);
extern void SetupModelClipParameters(unsigned int context, unsigned int scale, unsigned int precision, unsigned int shift);

struct ClipBuffer;

extern void render_vehicle_model_with_clip_parameters(void *model);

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
    struct spad_copy *spad = (struct spad_copy *)0x1f800000;
    struct model_hdr *model = (struct model_hdr *)vehicle_model_data[1];

    *spad = *(struct spad_copy *)(view + 8);
    matrix_postmultiply_transform((MATRIX *)spad, (MATRIX *)(vehicle + 112));
    SetupModelClipParameters((unsigned int)spad, model->clip_scale, model->clip_precision, 12);
    render_vehicle_model_with_clip_parameters(model);
}

extern struct InstBank *inst_bank_relocate(struct InstBank *b, unsigned int spu_addr);
extern struct EngineSampleBank *engine_bank_relocate(struct EngineSampleBank *b, unsigned int spu_addr);
extern void dma_wait_spu(void);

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

struct StreamDriver {
    char pad0[0x44];
    volatile unsigned int next;
    char pad48[0x18];
    unsigned int current;
    char pad64[0x103];
    unsigned char stream_active;
};
extern struct StreamDriver g_cd_stream_state;
extern unsigned int sound_bank_stream_sector_callback(unsigned int, unsigned int);
__asm__(".text\n"
        ".align 2\n"
        ".globl sound_bank_stream_sector_callback\n"
        "sound_bank_stream_sector_callback:\n"
        "\tmove $6, $5\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static unsigned int sound_bank_stream_callback_body(struct StreamDriver *, unsigned int, unsigned int)
    __asm__(".L_sound_bank_stream_callback_body_body");
static unsigned int sound_bank_stream_callback_body(struct StreamDriver *driver, unsigned int sector, unsigned int arg2)
{
    unsigned int result = 8;
    struct VolumeStream *stream = &s_sound_bank_stream;
    unsigned int next = sector + 1;
    unsigned int current = driver->next;

    driver->current = current;
    if (sector == current) {
        result = 0;
        driver->next = next;
        CdGetSector(stream->buffer, 512);
        if (process_sound_bank_sector((unsigned int)stream)) {
            driver->stream_active = 0;
            result = 2;
        }
    }
    return result;
}

static void reset_sound_bank_stream(void)
{
    struct VolumeStream *stream = &s_sound_bank_stream;

    stream->state = 0;
    stream->current = stream->start;
    stream->remaining = stream->length;
}

extern unsigned int g_volume_base_lba;
extern void cd_stream_prepare_buffer_read(int file, int sector, int size, int flags);
extern int cd_stream_wait_until_idle(void (*)());

__asm__(
    ".text\n"
    ".align 2\n"
    ".globl stream_volume_sound_bank_by_index\n"
    "stream_volume_sound_bank_by_index:\n"
    "\tsub $4, $0, $4\n"
);

int stream_volume_sound_bank(int id, void *dst, unsigned int length, int mode)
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
    *(unsigned int (**)(unsigned int, unsigned int))((unsigned char *)&g_cd_stream_state + 0x2c) = sound_bank_stream_sector_callback;
    cd_stream_wait_until_idle(reset_sound_bank_stream);
    return stream->result;
}

extern KeyRect *menu_alloc_clip(void *orderingTable, unsigned int rgb);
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

static void update_sound_and_sequences_vsync(void)
{
    sound_update();
    seq_update();
}

#include "display_state.h"
#include "gt2_volume_ids.h"
unsigned g_overlay_archive_size;
static char s_sound_vsync_hook[16];
extern void vsync_list_add(void *, void *);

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

void remove_sound_vsync_hook(void)
{
    void *hook = s_sound_vsync_hook;

    vsync_list_remove(&g_display_vsync_state.list, hook);
}

static char s_invalid_lap_time_text[12] = "--:--:---";

#if GT2_LOCALE_US
int g_replay_card_filename[5] = { 1129529666, 959271765, 892679220, 1280329042, 22849 };
#elif GT2_LOCALE_EU
int g_replay_card_filename[5] = { 1129530690, 808276805, 808989490, 1280329042, 22849 };
#else
int g_replay_card_filename[5] = { 1129531714, 825054032, 909193520, 1280329042, 22849 };
#endif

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
#if GT2_LOCALE_JP
    buf[len] = '0';
    buf[len + 1] = '0';
    buf[len + 2] = '\0';
    len += 2;
#else
    buf[len] = '\0';
#endif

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

static void init_replay_sector_table(unsigned short *table, int sector_capacity)
{
    int count = 960;
    int i;

    for (i = count - 1; i >= 0; --i)
        table[i + 1] = count;
    table[0] = sector_capacity;
}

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

static void free_replay_sector_chain(short *table, int index)
{
    do {
        short *entry = table + index;
        index = entry[1];
        entry[1] = 960;
    } while (index != -1);
}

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

static int collect_replay_sector_chain(void *sector_table, int index, void *sector_list)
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

unsigned int CopyCardEntryName(dst, src)
    char *dst;
    const char *src;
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

extern int crt_strlen(int text);

void SetReplayEntryDisplayText(entry_info, text)
    void *entry_info;
    const char *text;
{
    char *dst = (char *)entry_info;

    if (crt_strlen((int)text) < 32) {
        strcpy(dst + 32, text);
    } else {
        crt_strncpy_no_pad(dst + 32, text, 31);
        dst[63] = '?';
    }
}

unsigned char g_replay_card_title_eucjp[32] = {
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

struct ReplayEntry_91dc {
    char header[80];
    short first;
    short count;
    unsigned int size;
    unsigned int checksum;
};

struct ReplayDirectory_91dc {
    unsigned char header[512];
    signed char count;
    char pad[1];
    short max_blocks;
    short table[961];
    struct ReplayEntry_91dc entries[32];
    unsigned int checksum;
};

static __inline__ short replay_entry_get_first(const struct ReplayEntry_91dc *e)
{
    return e->first;
}

static __inline__ short replay_entry_get_count(const struct ReplayEntry_91dc *e)
{
    return e->count;
}

unsigned int ValidateReplayDirectory(struct ReplayDirectory_91dc *dir)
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

struct ReplayEntry_92dc {
    char header[80];
    short first;
    short count;
    unsigned int size;
    unsigned int checksum;
};

struct ReplayDirectory_92dc {
    unsigned char header[512];
    signed char count;
    char pad[1];
    short max_blocks;
    short table[961];
    struct ReplayEntry_92dc entries[32];
    unsigned int checksum;
};

static __inline__ unsigned int replay_entry_get_size(const struct ReplayEntry_92dc *e)
{
    return e->size;
}

static __inline__ unsigned int replay_entry_get_checksum(const struct ReplayEntry_92dc *e)
{
    return e->checksum;
}

unsigned int ReadReplayDirectoryEntryData(unsigned int directory_address, int entry_index, unsigned int data_address)
{
    struct ReplayDirectory_92dc *dir = (struct ReplayDirectory_92dc *)directory_address;

    return replay_entry_get_checksum(&dir->entries[entry_index]) ==
           compute_data_checksum(data_address, replay_entry_get_size(&dir->entries[entry_index]));
}

unsigned int ReplayEntryTypeIsNotOne(unsigned int directory_address, unsigned int entry_index)
{
    unsigned int type_is_not_one;

    type_is_not_one = *(unsigned char *)(void *)(entry_index * 92 + directory_address + 2506) != 1;
    return type_is_not_one;
}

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

void UpdateReplayDirectoryChecksum(unsigned int directory_address)
{
    unsigned int checksum;

    checksum = compute_data_checksum(directory_address, 0x1508);
    *(unsigned int *)(void *)(directory_address + 0x1508) = checksum;
}

struct ReplayEntry {
    char header[80];
    short first;
    short count;
    unsigned int size;
    unsigned int checksum;
};

struct ReplayDirectory {
    char header[512];
    signed char count;
    char pad[3];
    short table[961];
    struct ReplayEntry entries[32];
    unsigned int checksum;
};

static __inline__ short replay_entry_get_first_entry(const struct ReplayEntry *e)
{
    return e->first;
}

static __inline__ void replay_entry_set_first(struct ReplayEntry *e, int v)
{
    e->first = v;
}

static __inline__ void replay_entry_set_count(struct ReplayEntry *e, int v)
{
    e->count = v;
}

static __inline__ void replay_entry_set_size(struct ReplayEntry *e, unsigned int v)
{
    e->size = v;
}

static __inline__ void replay_entry_set_checksum(struct ReplayEntry *e, unsigned int v)
{
    e->checksum = v;
}

unsigned int WriteReplayDirectoryEntry(struct ReplayDirectory *dir, int index, struct ReplayEntry *entry,
                          const unsigned char *data, unsigned int size, short *blocks)
{
    int entry_count_increment = 1;
    unsigned int sector_count = (size + 127) >> 7;

    if (CheckReplayDirectorySpace((unsigned int)dir, index, size))
        return 0;
    if (index >= 0) {
        free_replay_sector_chain(dir->table, replay_entry_get_first_entry(&dir->entries[index]));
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

static __inline__ short replay_entry_get_first_95dc(const struct ReplayEntry *e)
{
    return e->first;
}

void RemoveReplayDirectoryEntry(struct ReplayDirectory *dir, int index)
{
    free_replay_sector_chain(dir->table, replay_entry_get_first_95dc(&dir->entries[index]));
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

unsigned int card_has_replay_file(void *unused, int port)
{
    return card_find_dir_entry(port, &g_replay_card_filename[0]);
}

extern unsigned int card_begin_file_transfer(int command, int port, void *name, void *buffer, int offset, int size, void *arg);

unsigned int card_start_replay_file_creation(unsigned char *header, int port)
{
    return card_begin_file_creation(port, &g_replay_card_filename[0], (unsigned int)header[3] << 13);
}

int card_start_replay_directory_write(void *directory_buffer, int port)
{
    return card_begin_file_transfer(7, port, &g_replay_card_filename[0], directory_buffer, 0, 0x1580, 0);
}

unsigned int card_start_replay_entry_write(int unused, unsigned int port, unsigned int data_address, unsigned int data_size, unsigned int sector_list_address)
{
    return card_begin_file_transfer(7, port, &g_replay_card_filename[0], (void *)data_address, 0x1580, (data_size + 127) & ~127, (void *)(sector_list_address + 2));
}

unsigned int card_start_replay_directory_read(unsigned int directory_address, int port)
{
    return card_begin_file_transfer(6, port, &g_replay_card_filename[0], (void *)directory_address, 0, 0x1580, 0);
}

static __inline__ short replay_entry_get_first_97e8(const struct ReplayEntry *e)
{
    return e->first;
}

static __inline__ unsigned int replay_entry_get_size_97e8(const struct ReplayEntry *e)
{
    return e->size;
}

unsigned int card_start_replay_entry_read(unsigned char *directory_buffer, int port, int index, void *buffer, unsigned short *blocks)
{
    struct ReplayDirectory *dir = (struct ReplayDirectory *)directory_buffer;
    unsigned int size = replay_entry_get_size_97e8(&dir->entries[index]);

    collect_replay_sector_chain(dir->table, replay_entry_get_first_97e8(&dir->entries[index]), blocks);
    return card_begin_file_transfer(6, port, &g_replay_card_filename[0], buffer, 0x1580, (size + 127) & ~127, blocks + 1);
}

extern unsigned int crt_memcpy(void *dst, const void *src, unsigned int size);

static unsigned int pack_aligned_replay_data(unsigned int write_cursor, unsigned int source_address, unsigned int byte_count)
{
    crt_memcpy(write_cursor, source_address, byte_count);
    return write_cursor + (byte_count + 3 & 0xfffffffc);
}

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

static __inline__ unsigned char *get_state_9948(void)
{
    return g_race_block_base;
}

static __inline__ unsigned int pack_input_stream_9948(unsigned int p, struct InputStream *stream)
{
    return pack_aligned_replay_data(p, (unsigned int)stream, stream->size + 25);
}

unsigned int pack_race_replay(dst)
    unsigned int dst;
{
    unsigned char *hdr = get_state_9948() + 0xbf7c;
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
                p = pack_aligned_replay_data(p, (unsigned int)(get_state_9948() + 0x14fda + i * 448), 448);
            }
            sub = get_state_9948() + 0xc5a8 + i * 17688;
            p = pack_aligned_replay_data(p, (unsigned int)sub, 252);
            p = pack_input_stream_9948(p, (struct InputStream *)(sub + 252));
            i++;
        }
    } else {
        unsigned char *sub = get_state_9948() + 0xc5a8;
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
            p = pack_input_stream_9948(p, (struct InputStream *)(car + 224));
            i++;
        }
    }
    return p - dst;
}

extern void race_reset_lap_log(unsigned int);

void unpack_race_replay(unsigned int src, int player)
{
    unsigned char *replay_header = get_state_9948() + 0xbf7c;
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
                unsigned char *record = get_state_9948() + 0x14fda + (i + player) * 448;
                p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)record, 448);
            }
            index = i;
            if (player) {
                index++;
            }
            sub = get_state_9948() + 0xc5a8 + index * 17688;
            race_reset_lap_log((unsigned int)sub);
            p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)sub, 252);
            index = i;
            if (player) {
                index++;
            }
            stream_base = get_state_9948() + 0xc5a8 + index * 17688;
            p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)(stream_base + 252), ((struct InputStream *)p)->size + 25);
            i++;
        }
    } else {
        unsigned char *sub = get_state_9948() + 0xc5a8;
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

unsigned int pack_single_car_replay(dst)
    unsigned int dst;
{
    unsigned char *sub = get_state_9948() + 0x10ac0;
    unsigned int p;

    p = pack_aligned_replay_data(dst, (unsigned int)(get_state_9948() + 0xc0a8), 208);
    p = pack_aligned_replay_data(p, (unsigned int)(get_state_9948() + 0x1519a), 448);
    do {
        p = pack_aligned_replay_data(p, (unsigned int)(sub + 256), 224);
        p = pack_input_stream_9948(p, (struct InputStream *)(sub + 480));
    } while (0);
    return p - dst;
}

unsigned int unpack_single_car_replay(unsigned int arg1)
{
    unsigned char *base = g_race_block_base;
    unsigned char *sub = base + 0x10ac0;
    unsigned char *p;

    p = unpack_aligned_replay_data(arg1, (unsigned int)(base + 0xc0a8), 208);
    p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)(base + 0x1519a), 448);
    p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)(sub + 256), 224);
    p = unpack_aligned_replay_data((unsigned int)p, (unsigned int)(sub + 480), *(unsigned short *)(p + 16) + 25);
    return (unsigned int)p;
}

static __inline__ unsigned char *get_state_9ddc(void)
{
    return g_race_block_base;
}

void copy_replay_data_to_second_slot(unsigned char *arg1)
{
    struct Copy208 {
        unsigned int words[52];
    };
    struct Copy17688 {
        unsigned char bytes[17688];
    };
    unsigned char *dst = get_state_9ddc() + 0xc0a8;

    *(struct Copy208 *)dst = *(struct Copy208 *)(arg1 + 92);
    dst[142] = 2;
    arg1 += 1580;
    *(struct Copy17688 *)(get_state_9ddc() + 0x10ac0) = *(struct Copy17688 *)arg1;
}

int g_license_class_volume_order[2] = { 33619971, 1284 };

unsigned int get_license_test_volume_index(unsigned int license_class, unsigned int test_index)
{
    
    unsigned int volume_index;

    volume_index = (unsigned int)g_volume_file_indices[GT2_VOL_LICENSE_A] + ((int)*(char *)(void *)(license_class + (unsigned int)&g_license_class_volume_order[0]) * 10) + test_index;
    return volume_index;
}

void copy_second_replay_slot_to_first_player_record(void)
{
    struct Copy448 {
        unsigned char bytes[448];
    };
    unsigned char *dst = get_state_9ddc() + 0x14fda;
    unsigned char *second_replay_slot = get_state_9ddc() + 0x10ac0;
#if GT2_STANDARD_LAYOUT
    unsigned char *replay_header;
#endif

    *(struct Copy448 *)dst = *(struct Copy448 *)(second_replay_slot + 252);
#if GT2_STANDARD_LAYOUT
    replay_header = get_state_9ddc() + 0xbf7c;
    replay_header[9] = 1;
#endif
}

unsigned int GetGameSaveByteSize(void)
{
    return 0x7ea0;
}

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

#if GT2_LOCALE_US
int g_game_save_card_filename[5] = { 1129529666, 959271765, 892679220, 1162690887, 0 };
#elif GT2_LOCALE_EU
int g_game_save_card_filename[5] = { 1129530690, 808276805, 808989490, 1162690887, 0 };
#else
int g_game_save_card_filename[5] = { 1129531714, 825054032, 909193520, 1162690887, 0 };
#endif

int g_game_save_card_title[7] = {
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

void card_init_game_save_header(void *buffer)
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

int card_start_game_save_creation(void *save_header, int port)
{
    return card_begin_file_creation(port, &g_game_save_card_filename[0], (unsigned int)((unsigned char *)save_header)[3] << 13);
}

unsigned int GetCardTransferTotal(void)
{
    return (GetGameSaveByteSize() + 127) & ~127;
}

unsigned int card_start_block_write(void *unused, int port, void *buffer)
{
    int size = (GetGameSaveByteSize() + 127) & ~127;

    return card_begin_file_transfer(7, port, &g_game_save_card_filename[0], buffer, 0, size, 0);
}

unsigned int card_start_block_read(void *unused, int port, void *buffer)
{
    int size = (GetGameSaveByteSize() + 127) & ~127;

    return card_begin_file_transfer(6, port, &g_game_save_card_filename[0], buffer, 0, size, 0);
}

void card_pack_game_save(void *header, void *buffer, int size)
{
    unsigned char *data = buffer;
    unsigned char *src = g_race_block_base;

    crt_memcpy(data, header, 512);
    crt_memcpy(data + 512, src, 31900);
    *(unsigned int *)(data + 32412) = compute_data_checksum(data, 32412);
}

void card_restore_game_save(void *unused, unsigned char *data)
{
    unsigned char *dst = g_race_block_base;

    crt_memcpy(dst, data + 512, 31900);
    loadPadLevelCalibrations(dst);
}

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

int card_validate_read_block(int unused, unsigned char *data)
{
    unsigned int stored = *(unsigned int *)(data + 32412);

    return stored == compute_data_checksum(data, 32412);
}
