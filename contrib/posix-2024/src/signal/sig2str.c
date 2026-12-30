/* sig2str - POSIX.1-2024, <signal.h> */
#include "px_signal.h"
#include <signal.h>
#include <errno.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <stdio.h>
#include <string.h>
#include "names.h"

/* str needs room for SIG2STR_MAX (32) bytes; names have no "SIG" prefix. */
int px_sig2str(int sig, char *str)
{
    for (size_t i = 0; px_signames[i].name != NULL; i++)
        if (px_signames[i].number == sig) {
            strcpy(str, px_signames[i].name);
            return 0;
        }
    if (sig >= SIGRTMIN && sig <= SIGRTMAX) {
        if (sig == SIGRTMIN)
            strcpy(str, "RTMIN");
        else if (sig == SIGRTMAX)
            strcpy(str, "RTMAX");
        else
            sprintf(str, "RTMIN+%d", sig - SIGRTMIN);
        return 0;
    }
    return -1;
}
