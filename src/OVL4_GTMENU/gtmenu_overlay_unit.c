int gpu_upload_tim_block_to_rect(unsigned int, void *, ...);

unsigned int GTMenuUploadTexturePage(unsigned int tim_address, unsigned int page, unsigned int mode, unsigned int flags)
{
    unsigned int image_block;
    unsigned short width_words;
    unsigned short height;
    unsigned int result;
    struct { unsigned short x; unsigned short y; unsigned short w; unsigned short h; } destination_rect;

    image_block = tim_address + 8;
    if ((*(unsigned int *)(void *)(4 + tim_address) >> 3 & 1) != 0) {
        image_block = image_block + *(unsigned int *)(void *)image_block;
    }
    destination_rect.x = (page & 15) << 6;
    destination_rect.y = (page & 16) << 4;
    width_words = *(unsigned short *)(void *)(8 + image_block);
    destination_rect.w = width_words;
    height = *(unsigned short *)(void *)(10 + image_block);
    destination_rect.h = height;
    result = gpu_upload_tim_block_to_rect(image_block, &destination_rect, mode, flags);
    return result;
}
