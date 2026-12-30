/* getpwnam_r - POSIX.1-2024, <pwd.h> */
#include "px_pwd.h"
#include <pwd.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"

int px_getpwnam_r(const char *name, struct passwd *out, char *buf, size_t size, struct passwd **result)
{
    return px_pw_find(name, 0, out, buf, size, result);
}
