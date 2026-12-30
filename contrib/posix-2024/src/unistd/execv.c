/* execv - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <unistd.h>

int px_execv(const char *path, char *const argv[])
{
    return px_execve(path, argv, environ);
}
