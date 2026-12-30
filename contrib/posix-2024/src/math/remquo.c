/* remquo - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

double px_remquo(double x, double y, int *quo)
{
    return (double)px_k_remquo(x, y, quo);
}
