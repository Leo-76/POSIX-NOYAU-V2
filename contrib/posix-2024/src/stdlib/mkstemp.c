/* mkstemp - POSIX.1-2024, <stdlib.h> */
#include "px_stdlib.h"

int px_mkstemp(char *tmpl)
{
    return px_mkostemp(tmpl, 0);
}
