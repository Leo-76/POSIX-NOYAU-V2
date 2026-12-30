/* setpwent - POSIX.1-2024, <pwd.h> */
#include "px_pwd.h"
#include <pwd.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"
#include "iter.h"

void px_setpwent(void)
{
    if (px_pw_iter != NULL)
        rewind(px_pw_iter);
}
