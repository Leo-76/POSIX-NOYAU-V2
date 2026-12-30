/* isgraph - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_isgraph(int c)
{
    return c > 32 && c < 127;
}
