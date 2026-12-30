/* isxdigit - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_isxdigit(int c)
{
    return px_isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}
