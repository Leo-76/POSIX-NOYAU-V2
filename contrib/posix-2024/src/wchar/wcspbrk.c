/* wcspbrk - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wcspbrk(const wchar_t *s, const wchar_t *accept)
{
    s += px_wcscspn(s, accept);
    return *s != 0 ? (wchar_t *)s : NULL;
}
