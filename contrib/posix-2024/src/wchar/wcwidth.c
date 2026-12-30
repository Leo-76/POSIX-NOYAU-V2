/* wcwidth - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

/* Only the portable printable characters have a width in the C locale. */
int px_wcwidth(wchar_t wc)
{
    if (wc == L'\0')
        return 0;
    return wc >= 0x20 && wc < 0x7f ? 1 : -1;
}
