/* getutxid - POSIX.1-2024, <utmpx.h> */
#include "px_utmpx.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <utmpx.h>
#include "state.h"

static int is_process(int type)
{
    return type == INIT_PROCESS || type == LOGIN_PROCESS || type == USER_PROCESS || type == DEAD_PROCESS;
}

int px_utmpx_matches(const struct utmpx *e, const struct utmpx *key)
{
    switch (key->ut_type) {
    case RUN_LVL:
    case BOOT_TIME:
    case NEW_TIME:
    case OLD_TIME:
        return e->ut_type == key->ut_type;
    default:
        return is_process(key->ut_type) && is_process(e->ut_type)
            && memcmp(e->ut_id, key->ut_id, sizeof e->ut_id) == 0;
    }
}

struct utmpx *px_getutxid(const struct utmpx *key)
{
    struct utmpx *e;

    while ((e = px_getutxent()) != NULL)
        if (px_utmpx_matches(e, key))
            return e;
    errno = ESRCH;
    return NULL;
}
