/* toupper - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_toupper(int c)
{
    return px_islower(c) ? c - 'a' + 'A' : c;
}
