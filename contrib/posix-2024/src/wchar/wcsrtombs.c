/* wcsrtombs - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <stdint.h>

size_t px_wcsrtombs(char *restrict dst, const wchar_t **restrict src, size_t len,
                    mbstate_t *restrict state)
{
    return px_wcsnrtombs(dst, src, SIZE_MAX, len, state);
}
