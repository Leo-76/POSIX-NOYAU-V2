/* ffsll - POSIX.1-2024, <strings.h> */
#include "px_strings.h"

int px_ffsll(long long value)
{
    unsigned long long v = (unsigned long long)value;
    int pos = 1;

    if (v == 0)
        return 0;
    for (; (v & 1) == 0; v >>= 1)
        pos++;
    return pos;
}
