unsigned next_seeded_random(unsigned *state)
{
    unsigned n = *state * 17 + 17;
    unsigned swapped = (n << 16) | (n >> 16);
    *state = n;
    return n ^ swapped;
}
