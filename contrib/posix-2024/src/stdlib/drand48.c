/* drand48 - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand48.h"

double px_drand48(void)
{
    return (double)px_next48() * 0x1p-48;
}
