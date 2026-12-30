/* iscntrl - POSIX.1-2024, <ctype.h> */
#include "px_ctype.h"

int px_iscntrl(int c)
{
    return (c >= 0 && c < 32) || c == 127;
}
