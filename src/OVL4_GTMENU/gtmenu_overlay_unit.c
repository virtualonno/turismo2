int gpu_upload_tim_block_to_rect(unsigned int, void *, ...);

unsigned int GTMenuUploadTexturePage(unsigned int tim_address, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int image_block;
    unsigned short width_words;
    unsigned short height;
    unsigned int var4;
    struct { unsigned short f0; unsigned short f2; unsigned short f4; unsigned short f6; } destination_rect;

    image_block = tim_address + 8;
    if ((*(unsigned int *)(void *)(4 + tim_address) >> 3 & 1) != 0) {
        image_block = image_block + *(unsigned int *)(void *)image_block;
    }
    destination_rect.f0 = (arg2 & 15) << 6;
    destination_rect.f2 = (arg2 & 16) << 4;
    width_words = *(unsigned short *)(void *)(8 + image_block);
    destination_rect.f4 = width_words;
    height = *(unsigned short *)(void *)(10 + image_block);
    destination_rect.f6 = height;
    var4 = gpu_upload_tim_block_to_rect(image_block, &destination_rect, arg3, arg4);
    return var4;
}
