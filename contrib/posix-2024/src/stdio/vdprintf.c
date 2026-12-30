/* vdprintf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include "internal.h"

int px_vdprintf(int fd, const char *restrict fmt, va_list ap)
{
    char *s;
    int n = px_vasprintf(&s, fmt, ap);

    if (n < 0)
        return -1;
    for (int done = 0; done < n;) {
        ssize_t w = write(fd, s + done, (size_t)(n - done));

        if (w < 0) {
            free(s);
            return -1;
        }
        done += (int)w;
    }
    free(s);
    return n;
}
