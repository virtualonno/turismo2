#include "render/tim_upload.h"

struct TimHeaderView {
    unsigned int id;
    unsigned int flags;
};

struct TimBlockHeaderView {
    unsigned int size;
    unsigned short x;
    unsigned short y;
    unsigned short w;
    unsigned short h;
};

unsigned int GTMenuUploadTexturePage(unsigned int tim_address, unsigned int page, unsigned int mode, unsigned int flags)
{
    unsigned int image_block;
    unsigned short width_words;
    unsigned short height;
    unsigned int result;
    struct { unsigned short x; unsigned short y; unsigned short w; unsigned short h; } destination_rect;

    image_block = tim_address + 8;
    if ((((struct TimHeaderView *)tim_address)->flags >> 3 & 1) != 0) {
        image_block = image_block + ((struct TimBlockHeaderView *)image_block)->size;
    }
    destination_rect.x = (page & 15) << 6;
    destination_rect.y = (page & 16) << 4;
    width_words = ((struct TimBlockHeaderView *)image_block)->w;
    destination_rect.w = width_words;
    height = ((struct TimBlockHeaderView *)image_block)->h;
    destination_rect.h = height;
    result = gpu_upload_tim_block_to_rect(image_block, &destination_rect, mode, flags);
    return result;
}
