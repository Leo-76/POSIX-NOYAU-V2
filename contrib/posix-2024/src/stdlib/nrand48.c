/* nrand48 - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand48.h"

long px_nrand48(unsigned short x[3])
{
    return (long)(px_step48(x) >> 17);
}
