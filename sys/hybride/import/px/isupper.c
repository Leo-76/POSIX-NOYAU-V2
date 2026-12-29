/* isupper - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_isupper(int c)
{
    return c >= 'A' && c <= 'Z';
}
