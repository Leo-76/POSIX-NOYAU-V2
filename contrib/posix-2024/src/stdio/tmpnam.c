/* tmpnam - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include "internal.h"

/* Obsolescent: another process can take the name before it is used. */
char *px_tmpnam(char *s)
{
    static char internal[L_tmpnam];
    static unsigned counter;

    if (s == NULL)
        s = internal;
    do
        px_snprintf(s, L_tmpnam, "/tmp/px%x.%x", (unsigned)getpid(), counter++);
    while (access(s, F_OK) == 0);
    return s;
}
