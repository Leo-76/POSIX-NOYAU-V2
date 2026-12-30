/* mbrlen - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

size_t px_mbrlen(const char *restrict s, size_t n, mbstate_t *restrict state)
{
    return px_mbrtowc(NULL, s, n, state);
}
