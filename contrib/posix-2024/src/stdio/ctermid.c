/* ctermid - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include "internal.h"

char *px_ctermid(char *s)
{
    static char internal[L_ctermid];

    return strcpy(s ? s : internal, "/dev/tty");
}
