/* btowc - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"
#include <stdio.h>

/* POSIX locale: one byte per character, no shift state. */
wint_t px_btowc(int c)
{
    return c == EOF ? WEOF : (wint_t)(unsigned char)c;
}
