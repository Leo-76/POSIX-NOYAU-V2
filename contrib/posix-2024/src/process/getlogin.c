/* getlogin - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <limits.h>

char *px_getlogin(void)
{
    static char name[LOGIN_NAME_MAX];
    int error = px_getlogin_r(name, sizeof name);

    if (error != 0) {
        errno = error;
        return NULL;
    }
    return name;
}
