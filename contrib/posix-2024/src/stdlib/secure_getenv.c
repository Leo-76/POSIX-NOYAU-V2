/* secure_getenv - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include <stddef.h>
#include <sys/auxv.h>

char *px_secure_getenv(const char *name)
{
    return getauxval(AT_SECURE) ? NULL : px_getenv(name);
}
