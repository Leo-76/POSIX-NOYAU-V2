/* isdigit - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_isdigit(int c)
{
    return c >= '0' && c <= '9';
}
