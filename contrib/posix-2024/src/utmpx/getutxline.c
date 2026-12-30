/* getutxline - POSIX.1-2024, <utmpx.h> */
#include "px_utmpx.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <utmpx.h>
#include "state.h"

struct utmpx *px_getutxline(const struct utmpx *key)
{
    struct utmpx *e;

    while ((e = px_getutxent()) != NULL)
        if ((e->ut_type == LOGIN_PROCESS || e->ut_type == USER_PROCESS)
            && strncmp(e->ut_line, key->ut_line, sizeof e->ut_line) == 0)
            return e;
    errno = ESRCH;
    return NULL;
}
