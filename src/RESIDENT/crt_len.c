int crt_strlen(int text)
{
    char *p = (char *)text;
    int len = -1;
    int current_char;
    do {
        current_char = *p++;
        len++;
    } while (current_char);
    return len;
}
