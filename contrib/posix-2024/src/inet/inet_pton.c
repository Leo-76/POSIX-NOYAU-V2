/* inet_pton - POSIX.1-2024, <arpa/inet.h> */
#include "px_inet.h"
#include <errno.h>
#include <string.h>

static int parse4(const char *s, unsigned char out[4])
{
    for (int i = 0; i < 4; i++) {
        int v = 0, digits = 0;

        for (; *s >= '0' && *s <= '9'; s++, digits++) {
            if (digits > 0 && v == 0)          /* no leading zeros */
                return 0;
            v = v * 10 + (*s - '0');
            if (v > 255)
                return 0;
        }
        if (digits == 0 || *s != (i < 3 ? '.' : '\0'))
            return 0;
        out[i] = (unsigned char)v;
        s += i < 3;
    }
    return 1;
}

static int hex(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static int parse6(const char *s, unsigned char out[16])
{
    unsigned char b[16] = {0};
    int n = 0, gap = -1;

    if (s[0] == ':') {
        if (s[1] != ':')
            return 0;
        s += 2;
        gap = 0;
    }
    while (*s != '\0') {
        const char *start = s;
        unsigned v = 0;
        int digits = 0;

        for (; hex(*s) >= 0; s++) {
            v = v << 4 | (unsigned)hex(*s);
            if (++digits > 4)
                return 0;
        }
        if (*s == '.') {                       /* trailing IPv4 form */
            if (n > 12 || !parse4(start, b + n))
                return 0;
            n += 4;
            break;
        }
        if (digits == 0 || n > 14)
            return 0;
        b[n++] = (unsigned char)(v >> 8);
        b[n++] = (unsigned char)v;
        if (*s == '\0')
            break;
        if (*s++ != ':')
            return 0;
        if (*s == ':') {
            if (gap >= 0)
                return 0;
            gap = n;
            s++;
        } else if (*s == '\0') {
            return 0;
        }
    }
    if (gap < 0) {
        if (n != 16)
            return 0;
    } else {
        if (n == 16)
            return 0;
        memmove(b + 16 - (n - gap), b + gap, (size_t)(n - gap));
        memset(b + gap, 0, (size_t)(16 - n));
    }
    memcpy(out, b, 16);
    return 1;
}

int px_inet_pton(int af, const char *restrict src, void *restrict dst)
{
    unsigned char four[4];

    if (af == AF_INET6)
        return parse6(src, dst);
    if (af != AF_INET) {
        errno = EAFNOSUPPORT;
        return -1;
    }
    if (!parse4(src, four))
        return 0;
    memcpy(dst, four, 4);
    return 1;
}
