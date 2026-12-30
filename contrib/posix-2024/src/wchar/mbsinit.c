/* mbsinit - POSIX.1-2024, <wchar.h> */
#include "px_wchar.h"

int px_mbsinit(const mbstate_t *state)
{
    (void)state;
    return 1;
}
