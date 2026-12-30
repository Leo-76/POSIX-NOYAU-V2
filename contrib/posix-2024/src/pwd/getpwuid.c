/* getpwuid - POSIX.1-2024, <pwd.h> */
#include "px_pwd.h"
#include <pwd.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"

struct passwd *px_getpwuid(uid_t id)
{
    return px_pw_static(NULL, id);
}
