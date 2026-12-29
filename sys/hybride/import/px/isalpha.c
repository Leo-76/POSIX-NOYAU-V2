/* isalpha - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_isalpha(int c)
{
    return px_isupper(c) || px_islower(c);
}
