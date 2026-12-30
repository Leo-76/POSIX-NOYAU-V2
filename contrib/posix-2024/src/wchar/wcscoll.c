/* wcscoll - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

/* C/POSIX locale only. */
int px_wcscoll(const wchar_t *a, const wchar_t *b)
{
    return px_wcscmp(a, b);
}
