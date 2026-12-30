/* erand48 - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"
#include "rand48.h"

double px_erand48(unsigned short x[3])
{
    return (double)px_step48(x) * 0x1p-48;
}
