/* cpow - POSIX.1-2024, <complex.h> */
#include "px_complex.h"
#include <complex.h>

double _Complex px_cpow(double _Complex x, double _Complex y)
{
    return (double _Complex)px_cpowl(x, y);
}
