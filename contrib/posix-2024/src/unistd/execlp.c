/* execlp - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <unistd.h>
#include "execargs.h"

int px_execlp(const char *file, const char *arg0, ...)
{
    va_list ap;
    PX_COLLECT(arg0, ap, argv, (void)0);

    return px_execvp(file, argv);
}
