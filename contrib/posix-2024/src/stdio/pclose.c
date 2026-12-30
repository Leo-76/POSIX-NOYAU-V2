/* pclose - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <sys/wait.h>
#include "internal.h"

int px_pclose(px_FILE *f)
{
    pid_t pid = f->pid;
    int status;

    px_fclose(f);
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR)
            return -1;
    return status;
}
