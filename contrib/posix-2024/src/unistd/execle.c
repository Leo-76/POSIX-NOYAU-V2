/* execle - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <unistd.h>
#include "execargs.h"

int px_execle(const char *path, const char *arg0, ...)
{
    va_list ap;
    char **envp;
    PX_COLLECT(arg0, ap, argv, envp = va_arg(ap, char **));

    return px_execve(path, argv, envp);
}
