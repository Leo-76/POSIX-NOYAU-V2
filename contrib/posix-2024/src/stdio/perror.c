/* perror - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include "internal.h"

void px_perror(const char *s)
{
    int err = errno;
    int prefix = s != NULL && *s != '\0';

    px_fprintf(px_stderr, "%s%s%s\n", prefix ? s : "", prefix ? ": " : "", strerror(err));
}
