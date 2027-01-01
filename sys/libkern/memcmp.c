int memcmp(const void *x, const void *y, u64 n)
{
    const u8 *a = x, *b = y;
    for (; n; n--, a++, b++) if (*a != *b) return *a - *b;
    return 0;
}
