/* isspace - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_isspace(int c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}
