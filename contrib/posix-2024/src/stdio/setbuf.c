/* setbuf - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

void px_setbuf(px_FILE *restrict f, char *restrict buf)
{
    px_setvbuf(f, buf, buf ? _IOFBF : _IONBF, BUFSIZ);
}
