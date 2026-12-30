#include <format.h>
#include <stdint.h>
#include <string.h>
void formate(void (*met)(void *, char), void *ctx, const char *f, va_list ap)
{
    for (; *f; f++) {
        if (*f != '%') { met(ctx, *f); continue; }
        int gauche = 0, zero = 0, large = 0, lng = 0;
        for (f++; *f == '-' || *f == '0'; f++) { if (*f == '-') gauche = 1; else zero = 1; }
        while (*f >= '0' && *f <= '9') large = large * 10 + *f++ - '0';
        while (*f == 'l' || *f == 'z') { lng = 1; f++; }
        char num[24], un[2] = {0}; const char *s = num; int n = 0;
        uint64_t v; unsigned base = 10; int neg = 0;
        switch (*f) {
        case 's': s = va_arg(ap, const char *); if (!s) s = "(nul)"; n = (int)strlen(s); break;
        case 'c': un[0] = (char)va_arg(ap, int); s = un; n = 1; break;
        case 'd': { long x = lng ? va_arg(ap, long) : va_arg(ap, int); neg = x < 0; v = neg ? 0 - (uint64_t)x : (uint64_t)x; goto nombre; }
        case 'p': lng = 1; /* fallthrough */
        case 'x': base = 16; /* fallthrough */
        case 'u': v = lng ? va_arg(ap, unsigned long) : va_arg(ap, unsigned);
        nombre: {
                int i = sizeof num;
                do num[--i] = "0123456789abcdef"[v % base]; while (v /= base);
                if (neg) num[--i] = '-';
                s = num + i; n = (int)sizeof num - i;
                break;
            }
        case '%': un[0] = '%'; s = un; n = 1; break;
        default: return;
        }
        for (int k = n; !gauche && k < large; k++) met(ctx, zero ? '0' : ' ');
        for (int k = 0; k < n; k++) met(ctx, s[k]);
        for (int k = n; gauche && k < large; k++) met(ctx, ' ');
    }
}
