/* iconv - POSIX.1-2024, <iconv.h>.
 * Codesets: ASCII, ISO-8859-1, UTF-8, UTF-16 and UTF-32 (with LE/BE forms). */
#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "px_iconv.h"

enum kind { ASCII, LATIN1, UTF8, UTF16, UTF32 };

struct codec {
    enum kind kind;
    int big;                        /* byte order */
    int bom;                        /* detect on input, write on output */
};

struct conversion {
    struct codec from, to;
    struct codec from_start, to_start;
};

static int lookup(const char *name, struct codec *c)
{
    static const struct {
        const char *name;
        struct codec codec;
    } table[] = {
        {"ASCII", {ASCII, 0, 0}}, {"USASCII", {ASCII, 0, 0}}, {"ANSIX341968", {ASCII, 0, 0}},
        {"ISO88591", {LATIN1, 0, 0}}, {"LATIN1", {LATIN1, 0, 0}}, {"UTF8", {UTF8, 0, 0}},
        {"UTF16", {UTF16, 1, 1}}, {"UTF16LE", {UTF16, 0, 0}}, {"UTF16BE", {UTF16, 1, 0}},
        {"UTF32", {UTF32, 1, 1}}, {"UTF32LE", {UTF32, 0, 0}}, {"UTF32BE", {UTF32, 1, 0}},
    };
    char key[32];
    size_t n = 0;

    /* case and punctuation are not significant */
    for (; *name != '\0' && *name != '/' && n < sizeof key - 1; name++)
        if (isalnum((unsigned char)*name))
            key[n++] = (char)toupper((unsigned char)*name);
    key[n] = '\0';
    for (size_t i = 0; i < sizeof table / sizeof *table; i++)
        if (strcmp(key, table[i].name) == 0) {
            *c = table[i].codec;
            return 0;
        }
    return -1;
}

px_iconv_t px_iconv_open(const char *to, const char *from)
{
    struct conversion *c = calloc(1, sizeof *c);

    if (c == NULL)
        return (px_iconv_t)-1;
    if (lookup(to, &c->to) != 0 || lookup(from, &c->from) != 0) {
        free(c);
        errno = EINVAL;
        return (px_iconv_t)-1;
    }
    if (c->to.bom)
        c->to.big = 0;          /* written little-endian, after its mark */
    c->from_start = c->from;
    c->to_start = c->to;
    return (px_iconv_t)c;
}

int px_iconv_close(px_iconv_t cd)
{
    free(cd);
    return 0;
}

static uint32_t read_unit(const unsigned char *p, int n, int big)
{
    uint32_t v = 0;

    for (int i = 0; i < n; i++)
        v |= (uint32_t)p[i] << (8 * (big ? n - 1 - i : i));
    return v;
}

static void write_unit(unsigned char *p, int n, int big, uint32_t v)
{
    for (int i = 0; i < n; i++)
        p[i] = (unsigned char)(v >> (8 * (big ? n - 1 - i : i)));
}

/* Returns the bytes consumed, 0 if more input is needed, -1 if invalid. */
static int decode(struct codec *c, const unsigned char *p, size_t n, uint32_t *out)
{
    uint32_t v, low;
    int len;

    switch (c->kind) {
    case ASCII:
        *out = *p;
        return *p < 0x80 ? 1 : -1;
    case LATIN1:
        *out = *p;
        return 1;
    case UTF8:
        if (*p < 0x80) {
            *out = *p;
            return 1;
        }
        len = *p >= 0xc2 && *p <= 0xdf ? 2 : (*p & 0xf0) == 0xe0 ? 3 : *p >= 0xf0 && *p <= 0xf4 ? 4 : -1;
        if (len < 0)
            return -1;
        v = *p & (0x7f >> len);
        for (int i = 1; i < len; i++) {
            if ((size_t)i >= n)
                return 0;
            if ((p[i] & 0xc0) != 0x80)
                return -1;
            v = v << 6 | (p[i] & 0x3f);
            /* reject overlong forms, surrogates and values past U+10FFFF early */
            if (i == 1 && ((len == 3 && (v < 0x20 || (v >= 0x360 && v < 0x380)))
                           || (len == 4 && (v < 0x10 || v > 0x10f))))
                return -1;
        }
        *out = v;
        return len;
    case UTF16:
        if (n < 2)
            return 0;
        v = read_unit(p, 2, c->big);
        if (v >= 0xdc00 && v < 0xe000)
            return -1;
        if (v < 0xd800 || v >= 0xdc00) {
            *out = v;
            return 2;
        }
        if (n < 4)
            return 0;
        low = read_unit(p + 2, 2, c->big);
        if (low < 0xdc00 || low >= 0xe000)
            return -1;
        *out = 0x10000 + ((v - 0xd800) << 10) + (low - 0xdc00);
        return 4;
    case UTF32:
        if (n < 4)
            return 0;
        v = read_unit(p, 4, c->big);
        if (v > 0x10ffff || (v >= 0xd800 && v < 0xe000))
            return -1;
        *out = v;
        return 4;
    }
    return -1;
}

/* Returns the length, or -1 if the character has no representation. */
static int encode(const struct codec *c, uint32_t v, unsigned char out[4])
{
    switch (c->kind) {
    case ASCII:
    case LATIN1:
        if (v >= (c->kind == ASCII ? 0x80u : 0x100u))
            return -1;
        out[0] = (unsigned char)v;
        return 1;
    case UTF8:
        if (v < 0x80) {
            out[0] = (unsigned char)v;
            return 1;
        }
        int len = v < 0x800 ? 2 : v < 0x10000 ? 3 : 4;

        for (int i = len - 1; i > 0; i--, v >>= 6)
            out[i] = (unsigned char)(0x80 | (v & 0x3f));
        out[0] = (unsigned char)((0xf00 >> len) | v);
        return len;
    case UTF16:
        if (v < 0x10000) {
            write_unit(out, 2, c->big, v);
            return 2;
        }
        v -= 0x10000;
        write_unit(out, 2, c->big, 0xd800 + (v >> 10));
        write_unit(out + 2, 2, c->big, 0xdc00 + (v & 0x3ff));
        return 4;
    case UTF32:
        write_unit(out, 4, c->big, v);
        return 4;
    }
    return -1;
}

size_t px_iconv(px_iconv_t cd, char **restrict in, size_t *restrict inleft,
                char **restrict out, size_t *restrict outleft)
{
    struct conversion *c = (struct conversion *)cd;

    if (in == NULL || *in == NULL) {        /* reset to the initial state */
        c->from = c->from_start;
        c->to = c->to_start;
        return 0;
    }
    while (*inleft > 0) {
        const unsigned char *p = (const unsigned char *)*in;
        unsigned char bytes[8];
        uint32_t v;
        int used, len = 0;

        if (c->from.bom) {
            int unit = c->from.kind == UTF16 ? 2 : 4;

            if (*inleft < (size_t)unit) {
                errno = EINVAL;
                return (size_t)-1;
            }
            uint32_t mark = read_unit(p, unit, 1);
            uint32_t swapped = read_unit(p, unit, 0);

            c->from.bom = 0;
            if (mark == 0xfeff || swapped == 0xfeff) {
                c->from.big = mark == 0xfeff;
                *in += unit;
                *inleft -= (size_t)unit;
                continue;
            }
        }
        used = decode(&c->from, p, *inleft, &v);
        if (used <= 0) {
            errno = used == 0 ? EINVAL : EILSEQ;
            return (size_t)-1;
        }
        if (*outleft == 0) {
            errno = E2BIG;
            return (size_t)-1;
        }
        if (c->to.bom)
            len = encode(&c->to, 0xfeff, bytes);
        int body = encode(&c->to, v, bytes + len);

        if (body < 0) {
            errno = EILSEQ;
            return (size_t)-1;
        }
        len += body;
        if ((size_t)len > *outleft) {
            errno = E2BIG;
            return (size_t)-1;
        }
        memcpy(*out, bytes, (size_t)len);
        c->to.bom = 0;
        *out += len;
        *outleft -= (size_t)len;
        *in += used;
        *inleft -= (size_t)used;
    }
    return 0;
}
