/* isalnum - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_isalnum(int c)
{
    return px_isalpha(c) || px_isdigit(c);
}
