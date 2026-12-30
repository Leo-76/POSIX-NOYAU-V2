/* mbsnrtowcs - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

size_t px_mbsnrtowcs(wchar_t *restrict dst, const char **restrict src, size_t nms,
                     size_t len, mbstate_t *restrict state)
{
    const char *s = *src;
    size_t i = 0;

    (void)state;
    for (; i < nms && (dst == NULL || i < len); i++) {
        if (dst != NULL)
            dst[i] = (unsigned char)s[i];
        if (s[i] == '\0') {
            if (dst != NULL)
                *src = NULL;
            return i;
        }
    }
    if (dst != NULL)
        *src = s + i;
    return i;
}
