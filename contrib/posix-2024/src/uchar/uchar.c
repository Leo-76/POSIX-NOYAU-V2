/* <uchar.h> in the C locale: each byte is one character. */
#include <errno.h>
#include <uchar.h>
#include "px_uchar.h"

size_t px_mbrtoc32(char32_t *restrict out, const char *restrict s, size_t n, mbstate_t *restrict state)
{
    (void)state;
    if (s == NULL)
        return 0;
    if (n == 0)
        return (size_t)-2;
    if (out != NULL)
        *out = (unsigned char)*s;
    return *s != '\0';
}

size_t px_mbrtoc16(char16_t *restrict out, const char *restrict s, size_t n, mbstate_t *restrict state)
{
    char32_t c;
    size_t r = px_mbrtoc32(&c, s, n, state);

    if (out != NULL && s != NULL && r != (size_t)-2)
        *out = (char16_t)c;
    return r;
}

size_t px_c32rtomb(char *restrict s, char32_t c, mbstate_t *restrict state)
{
    (void)state;
    if (s == NULL)
        return 1;
    if (c > 255) {
        errno = EILSEQ;
        return (size_t)-1;
    }
    *s = (char)c;
    return 1;
}

size_t px_c16rtomb(char *restrict s, char16_t c, mbstate_t *restrict state)
{
    return px_c32rtomb(s, c, state);
}
