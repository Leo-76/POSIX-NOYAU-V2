/* getpwuid_r - POSIX.1-2024, <pwd.h> */
#include "px_pwd.h"
#include <pwd.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"

int px_getpwuid_r(uid_t id, struct passwd *out, char *buf, size_t size, struct passwd **result)
{
    return px_pw_find(NULL, id, out, buf, size, result);
}
