extern "C" int GTMenuMaxOfThree(int a, int b, int c)
{
    if (a > b) {
        if (c > a)
            return c;
    } else {
        if (c > b)
            return c;
        return b;
    }
    return a;
}

extern "C" int GTMenuMinOfThree(int a, int b, int c)
{
    if (a < b) {
        if (c < a)
            return c;
    } else {
        if (c < b)
            return c;
        return b;
    }
    return a;
}
