/* isprint - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_isprint(int c)
{
    return c >= 32 && c < 127;
}
