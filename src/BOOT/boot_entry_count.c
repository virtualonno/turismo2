/* Counts entries with bit 0 clear. */
int boot_count_entries_with_bit0_clear(unsigned char *entry)
{
    int count = 0;
    unsigned char flags;

    do {
        flags = entry[6];
        if (!(flags & 1))
            ++count;
        entry += 32;
    } while (!(flags & 0x80));
    return count;
}
