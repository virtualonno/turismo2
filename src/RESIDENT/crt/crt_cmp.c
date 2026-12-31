unsigned int crt_strcmp(const char *lhs, const char *rhs)
{
    int diff, sign_mask;

    for (;;) {
        int left_char = *lhs++;
        diff = left_char - *rhs++;
        sign_mask = diff >> 31;
        if (diff)
            return sign_mask | 1;
        if (!left_char)
            return 0;
    }
}
