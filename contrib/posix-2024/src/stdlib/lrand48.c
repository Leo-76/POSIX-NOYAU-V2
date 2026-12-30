/* lrand48 - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand48.h"

long px_lrand48(void)
{
    return (long)(px_next48() >> 17);
}
