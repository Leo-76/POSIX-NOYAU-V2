/* <arpa/inet.h> address text conversion. */
#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

/* 1 to 4 numbers, each decimal, octal or hex, as inet_addr requires */
static int parse4(const char *s, uint32_t *out) {
    unsigned long v[4];
    int n = 0;
    for (;;) {
        char *e;
        if (*s < '0' || *s > '9') return 0;
        v[n++] = strtoul(s, &e, 0);
        s = e;
        if (*s != '.' || n == 4) break;
        s++;
    }
    if (*s) return 0;
    uint32_t r = 0;
    for (int i = 0; i < n - 1; i++) { if (v[i] > 255) return 0; r |= (uint32_t)v[i] << (24 - 8 * i); }
    if (v[n - 1] > (n == 1 ? 0xffffffffUL : (1UL << (8 * (5 - n))) - 1)) return 0;
    *out = htonl(r | (uint32_t)v[n - 1]);
    return 1;
}
in_addr_t inet_addr(const char *s) { uint32_t a; return parse4(s, &a) ? a : (in_addr_t)-1; }
char *inet_ntoa(struct in_addr in) {
    static char b[16];
    const unsigned char *p = (const void *)&in;
    snprintf(b, sizeof b, "%u.%u.%u.%u", p[0], p[1], p[2], p[3]);
    return b;
}
/* strict dotted quad for inet_pton */
static int quad(const char *s, unsigned char *out) {
    for (int i = 0; i < 4; i++) {
        unsigned v = 0; int n = 0;
        for (; *s >= '0' && *s <= '9'; s++, n++) { if (n && !v) return 0; v = v * 10 + (unsigned)(*s - '0'); if (v > 255) return 0; }
        if (!n || (i < 3 && *s++ != '.')) return 0;
        out[i] = (unsigned char)v;
    }
    return !*s;
}
int inet_pton(int af, const char *restrict s, void *restrict dst) {
    if (af == AF_INET) { unsigned char q[4]; if (!quad(s, q)) return 0; memcpy(dst, q, 4); return 1; }
    if (af != AF_INET6) { errno = EAFNOSUPPORT; return -1; }
    unsigned char a[16] = {0};
    int n = 0, gap = -1;
    if (*s == ':') { if (s[1] != ':') return 0; s++; }
    while (*s) {
        if (*s == ':') { if (gap >= 0) return 0; gap = n; s++; continue; }
        const char *start = s;
        unsigned v = 0; int d = 0;
        for (;; s++, d++) {
            int c = *s, x = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1;
            if (x < 0) break;
            v = v * 16 + (unsigned)x;
            if (d >= 4) return 0;
        }
        if (*s == '.') { if (n > 12 || !quad(start, a + n)) return 0; n += 4; break; }
        if (!d || n > 14) return 0;
        a[n++] = (unsigned char)(v >> 8); a[n++] = (unsigned char)v;
        if (*s == ':') { s++; if (!*s) return 0; }
        else if (*s) return 0;
    }
    if (gap >= 0) {
        if (n == 16) return 0;
        memmove(a + 16 - (n - gap), a + gap, (size_t)(n - gap));
        memset(a + gap, 0, (size_t)(16 - n));
    } else if (n != 16) return 0;
    memcpy(dst, a, 16);
    return 1;
}
const char *inet_ntop(int af, const void *restrict src, char *restrict dst, socklen_t size) {
    const unsigned char *p = src;
    char b[64];
    if (af == AF_INET) snprintf(b, sizeof b, "%u.%u.%u.%u", p[0], p[1], p[2], p[3]);
    else if (af == AF_INET6) {
        unsigned w[8];
        for (int i = 0; i < 8; i++) w[i] = (unsigned)p[2 * i] << 8 | p[2 * i + 1];
        int best = -1, blen = 1;
        for (int i = 0; i < 8;) {
            int j = i; while (j < 8 && !w[j]) j++;
            if (j - i > blen) best = i, blen = j - i;
            i = j > i ? j : i + 1;
        }
        int v4 = best == 0 && ((blen == 5 && w[5] == 0xffff) || blen == 6);
        int n = 0;
        for (int i = 0; i < (v4 ? 6 : 8); i++) {
            if (i == best) { n += snprintf(b + n, sizeof b - (size_t)n, "::"); i += blen - 1; continue; }
            n += snprintf(b + n, sizeof b - (size_t)n, "%s%x", i && i != best + blen ? ":" : "", w[i]);
        }
        if (v4) snprintf(b + n, sizeof b - (size_t)n, "%s%u.%u.%u.%u", b[n - 1] == ':' ? "" : ":", p[12], p[13], p[14], p[15]);
    } else { errno = EAFNOSUPPORT; return NULL; }
    if (strlen(b) >= size) { errno = ENOSPC; return NULL; }
    return strcpy(dst, b);
}
