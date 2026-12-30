/* quick_exit - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <stddef.h>
#include "atexit.h"

_Noreturn void px_quick_exit(int status)
{
    px_handlers_run(&px_quick_handlers);
    px__Exit(status);
}
