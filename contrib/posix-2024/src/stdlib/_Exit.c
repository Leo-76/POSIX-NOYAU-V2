/* _Exit - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <unistd.h>

_Noreturn void px__Exit(int status)
{
    _exit(status);
}
