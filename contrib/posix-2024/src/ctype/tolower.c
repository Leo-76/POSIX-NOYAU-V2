/* tolower - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_tolower(int c)
{
    return px_isupper(c) ? c - 'A' + 'a' : c;
}
