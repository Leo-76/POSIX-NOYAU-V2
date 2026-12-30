/* at_quick_exit - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <stddef.h>
#include "atexit.h"

int px_at_quick_exit(void (*fn)(void))
{
    return px_handlers_add(&px_quick_handlers, fn);
}
