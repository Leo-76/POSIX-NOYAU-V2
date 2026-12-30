/* wctomb - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <errno.h>

int px_wctomb(char *s, wchar_t wc)
{
    if (s == NULL)
        return 0;
    if (wc < 0 || wc > 255) {
        errno = EILSEQ;
        return -1;
    }
    *s = (char)wc;
    return 1;
}
