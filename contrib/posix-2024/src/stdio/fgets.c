/* fgets - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

char *px_fgets(char *restrict s, int n, px_FILE *restrict f)
{
    int i = 0, c = 0, failed;

    if (n <= 0)
        return NULL;
    px_flockfile(f);
    while (i < n - 1 && (c = px_io_getc(f)) != EOF) {
        s[i++] = (char)c;
        if (c == '\n')
            break;
    }
    failed = (i == 0 && c == EOF && n > 1) || (c == EOF && (f->flags & PX_F_ERR));
    px_funlockfile(f);
    if (failed)
        return NULL;
    s[i] = '\0';
    return s;
}
