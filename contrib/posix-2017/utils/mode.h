/* chmod-style octal and symbolic modes. */
#include "common.h"
static mode_t parse_mode(const char *s, mode_t start) {
    char *e; long v = strtol(s, &e, 8);
    if (*s && !*e && v >= 0 && v <= 07777) return (mode_t)v;
    mode_t m = start;
    while (*s) {
        mode_t who = 0;
        for (; *s && strchr("ugoa", *s); s++) who |= *s == 'u' ? 04700 : *s == 'g' ? 02070 : *s == 'o' ? 01007 : 07777;
        if (!who) who = 07777;
        if (!strchr("+-=", *s) || !*s) die(2, "invalid mode");
        while (*s && strchr("+-=", *s)) {
            char op = *s++; mode_t bits = 0;
            for (; *s && strchr("rwxXst", *s); s++)
                bits |= *s == 'r' ? 0444 : *s == 'w' ? 0222 : *s == 'x' ? 0111 : *s == 's' ? 06000 : *s == 't' ? 01000 : (m & 0111 ? 0111 : 0);
            bits &= who;
            if (op == '+') m |= bits; else if (op == '-') m &= ~bits; else m = (m & ~who) | bits;
        }
        if (*s == ',') s++; else if (*s) die(2, "invalid mode");
    }
    return m;
}
