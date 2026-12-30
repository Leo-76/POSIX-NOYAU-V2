/* wcrtomb - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <errno.h>

size_t px_wcrtomb(char *restrict s, wchar_t wc, mbstate_t *restrict state)
{
    (void)state;
    if (s == NULL)
        return 1;
    if (wc < 0 || wc > 255) {
        errno = EILSEQ;
        return (size_t)-1;
    }
    *s = (char)wc;
    return 1;
}
