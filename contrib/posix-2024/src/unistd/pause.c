/* pause - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <stddef.h>
#include <sys/syscall.h>
#include <unistd.h>

int px_pause(void)
{
    return (int)syscall(SYS_ppoll, NULL, 0, NULL, NULL, 8);
}
