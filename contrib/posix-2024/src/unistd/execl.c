/* execl - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <unistd.h>
#include "execargs.h"

int px_execl(const char *path, const char *arg0, ...)
{
    va_list ap;
    PX_COLLECT(arg0, ap, argv, (void)0);

    return px_execv(path, argv);
}
