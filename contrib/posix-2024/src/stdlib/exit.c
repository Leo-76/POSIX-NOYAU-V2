/* exit - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <stddef.h>
#include <stdio.h>
#include "atexit.h"
#include "../../include/px_stdio.h"

_Noreturn void px_exit(int status)
{
    px_handlers_run(&px_exit_handlers);
    fflush(NULL);
    px_fflush(NULL);
    px__Exit(status);
}
