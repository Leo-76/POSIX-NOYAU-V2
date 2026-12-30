/* ftell - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

long px_ftell(px_FILE *f)
{
    return px_ftello(f);
}
