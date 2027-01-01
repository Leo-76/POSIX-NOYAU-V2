static void sort(char c) { console_putc(c); msgbuf_ajoute(c); }
static void nombre(u64 v, int base)
{
    char t[24]; int i = 0;
    do t[i++] = "0123456789abcdef"[v % base]; while (v /= base);
    while (i) sort(t[--i]);
}
void kprintf(const char *f, ...)
{
    __builtin_va_list a; __builtin_va_start(a, f);
    for (; *f; f++) {
        if (*f != '%') { sort(*f); continue; }
        switch (*++f) {
        case 's': { const char *s = __builtin_va_arg(a, const char *); while (*s) sort(*s++); break; }
        case 'd': { long v = __builtin_va_arg(a, int); if (v < 0) { sort('-'); v = -v; } nombre(v, 10); break; }
        case 'u': nombre(__builtin_va_arg(a, u64), 10); break;
        case 'x': nombre(__builtin_va_arg(a, u64), 16); break;
        default: sort(*f);
        }
    }
    __builtin_va_end(a);
}
