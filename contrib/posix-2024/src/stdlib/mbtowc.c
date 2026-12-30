/* mbtowc - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>

int px_mbtowc(wchar_t *restrict out, const char *restrict s, size_t n)
{
    if (s == NULL)
        return 0;               /* no shift states */
    if (n == 0) {
        errno = EILSEQ;
        return -1;
    }
    if (out != NULL)
        *out = (unsigned char)*s;
    return *s != '\0';
}
