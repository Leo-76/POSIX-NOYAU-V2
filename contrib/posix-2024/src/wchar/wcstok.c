/* wcstok - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

wchar_t *px_wcstok(wchar_t *restrict s, const wchar_t *restrict sep, wchar_t **restrict state)
{
    wchar_t *end;

    if (s == NULL)
        s = *state;
    if (s == NULL)
        return NULL;
    s += px_wcsspn(s, sep);
    if (*s == 0) {
        *state = NULL;
        return NULL;
    }
    end = s + px_wcscspn(s, sep);
    if (*end != 0)
        *end++ = 0;
    else
        end = NULL;
    *state = end;
    return s;
}
