/* endpwent - POSIX.1-2024, <pwd.h> */
#include "px_pwd.h"
#include <pwd.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"
#include "iter.h"

void px_endpwent(void)
{
    if (px_pw_iter != NULL)
        fclose(px_pw_iter);
    px_pw_iter = NULL;
}
