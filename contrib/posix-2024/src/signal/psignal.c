/* psignal - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <stdio.h>
#include <string.h>

void px_psignal(int sig, const char *message)
{
    int prefix = message != NULL && *message != '\0';

    fprintf(stderr, "%s%s%s\n", prefix ? message : "", prefix ? ": " : "", strsignal(sig));
}
