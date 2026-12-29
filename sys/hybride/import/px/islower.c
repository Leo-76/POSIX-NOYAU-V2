/* islower - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_islower(int c)
{
    return c >= 'a' && c <= 'z';
}
