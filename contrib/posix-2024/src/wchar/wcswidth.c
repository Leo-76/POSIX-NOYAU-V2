/* wcswidth - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

int px_wcswidth(const wchar_t *s, size_t n)
{
    int total = 0;

    for (size_t i = 0; i < n && s[i] != L'\0'; i++) {
        int w = px_wcwidth(s[i]);

        if (w < 0)
            return -1;
        total += w;
    }
    return total;
}
