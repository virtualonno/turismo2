unsigned int crt_memcpy(void *dst, const void *src, unsigned int size)
{
    unsigned char *dst_cursor;
    const unsigned char *src_cursor = src;

    if (src_cursor == dst)
        return (unsigned int)dst;
    dst_cursor = dst;
    while (size--)
        *dst_cursor++ = *src_cursor++;
    return (unsigned int)dst;
}
