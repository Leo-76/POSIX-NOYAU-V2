/* wcsnrtombs - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <errno.h>

size_t px_wcsnrtombs(char *restrict dst, const wchar_t **restrict src, size_t nwc,
                     size_t len, mbstate_t *restrict state)
{
    const wchar_t *s = *src;
    size_t i = 0;

    (void)state;
    for (; i < nwc && (dst == NULL || i < len); i++) {
        if (s[i] < 0 || s[i] > 255) {
            if (dst != NULL)
                *src = s + i;
            errno = EILSEQ;
            return (size_t)-1;
        }
        if (dst != NULL)
            dst[i] = (char)s[i];
        if (s[i] == 0) {
            if (dst != NULL)
                *src = NULL;
            return i;
        }
    }
    if (dst != NULL)
        *src = s + i;
    return i;
}
