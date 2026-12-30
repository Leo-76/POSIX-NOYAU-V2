/* isblank - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_isblank(int c)
{
    return c == ' ' || c == '\t';
}
