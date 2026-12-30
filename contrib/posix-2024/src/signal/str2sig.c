/* str2sig - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <stdlib.h>
#include <string.h>
#include "names.h"

int px_str2sig(const char *restrict str, int *restrict sig)
{
    char *end;
    long n;

    for (size_t i = 0; px_signames[i].name != NULL; i++)
        if (strcmp(px_signames[i].name, str) == 0) {
            *sig = px_signames[i].number;
            return 0;
        }
    if (strcmp(str, "RTMIN") == 0 || strcmp(str, "RTMAX") == 0) {
        *sig = str[3] == 'I' ? SIGRTMIN : SIGRTMAX;
        return 0;
    }
    if (strncmp(str, "RTMIN+", 6) == 0 || strncmp(str, "RTMAX-", 6) == 0) {
        n = strtol(str + 6, &end, 10);
        if (end == str + 6 || *end != '\0' || n < 1 || n >= SIGRTMAX - SIGRTMIN)
            return -1;
        *sig = str[3] == 'I' ? SIGRTMIN + (int)n : SIGRTMAX - (int)n;
        return 0;
    }
    n = strtol(str, &end, 10);
    if (end == str || *end != '\0' || n < 1 || n > SIGRTMAX)
        return -1;
    *sig = (int)n;
    return 0;
}
