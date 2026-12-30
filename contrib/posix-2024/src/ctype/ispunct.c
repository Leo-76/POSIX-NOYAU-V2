/* ispunct - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_ispunct(int c)
{
    return px_isgraph(c) && !px_isalnum(c);
}
