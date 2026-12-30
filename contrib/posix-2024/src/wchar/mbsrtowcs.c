/* mbsrtowcs - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <stdint.h>

size_t px_mbsrtowcs(wchar_t *restrict dst, const char **restrict src, size_t len,
                    mbstate_t *restrict state)
{
    return px_mbsnrtowcs(dst, src, SIZE_MAX, len, state);
}
