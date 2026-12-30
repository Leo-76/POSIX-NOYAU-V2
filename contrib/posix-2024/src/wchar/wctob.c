/* wctob - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <stdio.h>

int px_wctob(wint_t wc)
{
    return wc <= 255 ? (int)wc : EOF;
}
