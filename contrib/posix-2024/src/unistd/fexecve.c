/* fexecve - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <fcntl.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_fexecve(int fd, char *const argv[], char *const envp[])
{
    return (int)syscall(SYS_execveat, fd, "", argv, envp, AT_EMPTY_PATH);
}
