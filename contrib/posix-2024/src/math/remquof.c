/* remquof - POSIX.1-2024, <math.h> */
#include "px_math.h"
#include <errno.h>
#include <math.h>
#include "core.h"

float px_remquof(float x, float y, int *quo)
{
    return (float)px_k_remquo(x, y, quo);
}
