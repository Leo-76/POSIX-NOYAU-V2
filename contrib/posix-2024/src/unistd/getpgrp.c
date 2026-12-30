/* getpgrp - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"

pid_t px_getpgrp(void)
{
    return px_getpgid(0);
}
