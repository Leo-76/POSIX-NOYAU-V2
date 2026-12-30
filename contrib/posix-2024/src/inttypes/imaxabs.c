/* imaxabs - POSIX.1-2024, <inttypes.h> */
#include "px_inttypes.h"

intmax_t px_imaxabs(intmax_t v)
{
    return v < 0 ? -v : v;
}
